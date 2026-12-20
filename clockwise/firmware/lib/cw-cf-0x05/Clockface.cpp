#include "Clockface.h"
#include "PacmanFlee.h"
#include "PacmanHunt.h"
#include "MazeTunnel.h"
#include "ClockArtwork.h"

const int Clockface::MAP_SIZE; // Definition for static member
unsigned long lastMillis = 0;
unsigned long lastMillisSec = 0;


Pacman *pacman;

Clockface::Clockface(Adafruit_GFX* display) {
  _display = display;
  Locator::provide(display);
}

void Clockface::setup(CWDateTime *dateTime) {
  this->_dateTime = dateTime;
  Locator::getDisplay()->setFont(&hourFont);
  randomSeed(dateTime->getMilliseconds() + millis());
  drawMap();
  drawGhostHouse();
  ghosts[0] = new Ghost(22, 37, 0xF800, 0, ghost_personality::Kind::Blinky);
  ghosts[1] = new Ghost(27, 37, 0xFB56, 1600, ghost_personality::Kind::Pinky);
  ghosts[2] = new Ghost(32, 37, 0x07FF, 3200, ghost_personality::Kind::Inky);
  ghosts[3] = new Ghost(37, 37, 0xFD20, 4800, ghost_personality::Kind::Clyde);
  updateClock(true);
}

void Clockface::update()
{

  if ((millis() - lastMillisSec) >= 1000) {
    show_seconds = !show_seconds;
    updateClock();
    lastMillisSec = millis();
  }

  // Pacman
  if (millis() - lastMillis >= 75) { // Pacman update interval
    if (deathFrame) {
      if (deathFrame < 9) drawPacmanDeath(deathFrame++);
      else { deathFrame=0; resetActors(true); }
      Locator::getDisplay()->drawFastHLine(27,32,10,0xF81F);
      lastMillis=millis();
      return;
    }

    bool fullBlock = // Check if Pacman is aligned with the grid center
                     // X axis
                     ((pacman->_direction == Direction::LEFT || pacman->_direction == Direction::RIGHT) && (pacman->getX()-2) % 5 == 0) ||
                     // Y axis
                     ((pacman->_direction == Direction::UP || pacman->_direction == Direction::DOWN) && (pacman->getY()-2) % 5 == 0);


    if (fullBlock && maze_tunnel::centeredX(pacman->getX())) { // Actions to take when Pacman reaches the center of a map block
      // Get coordinates of the block Pacman just fully entered
      int currentMapR = (pacman->getY() - 2) / 5;
      int currentMapC = (pacman->getX() - 2) / 5;

      // Check the content of the block *before* clearing it
      MapBlock currentBlockContent = static_cast<MapBlock>(_MAP[currentMapR][currentMapC]);

      // Now, change the block to empty (eat the food/superfood)
      _MAP[currentMapR][currentMapC] = MapBlock::EMPTY;

      // Check if Pacman just ate superfood
      if (currentBlockContent == MapBlock::SUPER_FOOD) {
        pacman->setState(Pacman::State::INVENCIBLE);
      }

      // Decide the next direction using BFS
      // The nextBlk parameter isn't strictly used by the BFS logic itself but kept for compatibility.
      MapBlock nextBlk = nextBlock(); // Determine block in current direction (used in fallback logic)
      directionDecision(nextBlk, (pacman->_direction == Direction::LEFT || pacman->_direction == Direction::RIGHT));


      // Check if all food (regular and super) is gone to reset map
      if (countBlocks(MapBlock::FOOD) == 0 && countBlocks(MapBlock::SUPER_FOOD) == 0) {
         resetMap();
      }
    } // end if(fullBlock)

    // Update Pacman's position/animation regardless of being on a full block
    pacman->update();

    const bool frightened = pacman->_state == Pacman::State::INVENCIBLE;
    const int blinkyX = ghosts[0]->getX(), blinkyY = ghosts[0]->getY();
    for (byte i = 0; i < GHOST_COUNT; i++) {
      ghosts[i]->update(pacman->getX(), pacman->getY(), pacman->_direction,
                         blinkyX, blinkyY, frightened, _MAP);
      if (ghosts[i]->isReleased() && ghosts[i]->touches(pacman->getX(), pacman->getY())) {
        if (ghosts[i]->isEdible(frightened)) {
          ghosts[i]->eaten();
        } else if (!frightened) {
          deathFrame=1;
          drawPacmanDeath(0);
          break;
        }
      }
    }

    // Reset the timer for the next Pacman update cycle
    Locator::getDisplay()->drawFastHLine(27, 32, 10, 0xF81F);
    lastMillis = millis();

  } // end if (millis() - lastMillis >= 75)

  
  
}


const char* Clockface::weekDayName(int weekday) {
  strncpy(weekDayTemp, _weekDayWords + (weekday*4), 4);
  return weekDayTemp;
}

const char* Clockface::monthName(int month) {
  strncpy(monthTemp, _monthWords + ((month-1)*4), 4);
  return monthTemp;
}



void Clockface::updateClock(bool force) {
  Adafruit_GFX* d = Locator::getDisplay();
  int fields[5] = {-1, -1, -1, -1, -1};
  const bool monthFirst = _dateTime->pacmanMonthFirst();
  const bool valid = _dateTime->getClockFields(fields);
  if (!valid && lastClockFields[0] >= 0) memcpy(fields,lastClockFields,sizeof(fields));
  if (fields[0] >= 0) {
    const bool h24 = _dateTime->pacmanUses24Hour();
    const int period = h24 ? -1 : (fields[0] >= 12 ? 1 : 0);
    if (force || monthFirst != lastMonthFirst || period != lastPeriod ||
        memcmp(lastClockFields, fields, sizeof(fields)) != 0) {
      int shown[5];
      memcpy(shown, fields, sizeof(shown));
      if (!h24) shown[0] = ((fields[0]+11)%12)+1;
      clock_art::draw(*d, shown, monthFirst, period);
      lastMonthFirst = monthFirst;
      lastPeriod = period;
      memcpy(lastClockFields, fields, sizeof(fields));
    }
  }
  clock_art::colon(*d, show_seconds);
}

void Clockface::drawGhostHouse() {
  Adafruit_GFX* d = Locator::getDisplay();
  const uint16_t wall = 0x0016;
  // House stays entirely inside the blocked cells, clear of both side lanes.
  d->fillRect(22, 34, 20, 9, 0x0000);
  d->drawFastHLine(27, 32, 10, 0xF81F);
  d->fillRect(27, 33, 10, 4, 0x0000);
}

void Clockface::drawPacmanDeath(byte frame) {
  // 5x5: mouth opens, body collapses, a brief four-pixel burst, then black.
  static const byte shapes[9][5] = {
    {14,31,31,31,14}, {10,27,31,31,14}, {0,17,27,31,14},
    {0,0,17,31,14}, {0,0,0,21,14}, {0,0,0,4,14},
    {0,0,4,0,0}, {4,0,17,0,4}, {0,0,0,0,0}
  };
  uint16_t bitmap[25];
  for(int y=0;y<5;++y) for(int x=0;x<5;++x)
    bitmap[y*5+x]=(shapes[frame][y]&(16>>x))?0xFE40:0;
  maze_tunnel::paintSprite(Locator::getDisplay(),pacman->getX(),pacman->getY(),bitmap);
}

void Clockface::resetActors(bool afterCapture) {
  const int deathX=pacman->getX(), deathY=pacman->getY();
  maze_tunnel::clearSprite(Locator::getDisplay(),deathX,deathY);
  int x=32, y=2;
  Direction direction=Direction::RIGHT;
  if (afterCapture) {
    // All four sites are junctions. Rotate sectors, skipping starts near the capture.
    struct Spawn { int x,y; Direction direction; };
    static const Spawn sites[]={{17,57,Direction::LEFT},{42,2,Direction::RIGHT},
                                {42,57,Direction::RIGHT},{17,2,Direction::LEFT}};
    for (byte attempt=0; attempt<4; ++attempt) {
      const auto& site=sites[respawnCursor];
      respawnCursor=(respawnCursor+1)%4;
      if (abs(deathX-site.x)+abs(deathY-site.y)<25) continue;
      x=site.x; y=site.y; direction=site.direction;
      break;
    }
  }
  delete pacman;
  pacman = new Pacman(x, y);
  pacman->turn(direction);
  for (byte i = 0; i < GHOST_COUNT; i++) ghosts[i]->reset();
  drawGhostHouse();
  updateClock(true);
}

// Helper function to check if a cell is within bounds and movable
bool Clockface::isValid(int r, int c) {
    // Check bounds
    if (r < 0 || r >= MAP_SIZE || c < 0 || c >= MAP_SIZE) {
        return false;
    }
    // Check if the block type is movable
    MapBlock block = static_cast<MapBlock>(_MAP[r][c]);
    // Allow moving onto EMPTY, FOOD, GATE (via contains) OR SUPER_FOOD
    return contains(block, PACMAN_MOVING_BLOCKS) || block == MapBlock::SUPER_FOOD;
}

// Helper function to check if a cell contains a target (food or superfood)
bool Clockface::isTarget(int r, int c) {
    // Check bounds (although isValid should handle this)
    if (r < 0 || r >= MAP_SIZE || c < 0 || c >= MAP_SIZE) {
        return false;
    }
    MapBlock block = static_cast<MapBlock>(_MAP[r][c]);
    return block == MapBlock::FOOD || block == MapBlock::SUPER_FOOD;
}


// Reconstructs the path to find the immediate next move
void Clockface::reconstructPath(Point start, Point end, Direction& nextMove) {
    if(start.x == end.x && start.y == end.y) return;
    Point current = end;
    while (true) {
        const Point prev = parent[current.x][current.y];
        if (prev.x == start.x && prev.y == start.y) break;
        if (prev.x < 0 || prev.y < 0) return;
        current = prev;
    }

    if (current.x > start.x) nextMove = Direction::DOWN;
    else if (current.x < start.x) nextMove = Direction::UP;
    else if (maze_tunnel::connectColumn(start.x,start.y,start.y-1) == current.y)
        nextMove = Direction::LEFT;
    else if (maze_tunnel::connectColumn(start.x,start.y,start.y+1) == current.y)
        nextMove = Direction::RIGHT;
}


// Finds the shortest path using BFS and determines the next move
bool Clockface::findShortestPath(int startR, int startC, Direction& nextMove) {
    // Initialize BFS structures
    queueFront = 0;
    queueRear = -1;
    for (int i = 0; i < MAP_SIZE; ++i) {
        for (int j = 0; j < MAP_SIZE; ++j) {
            visited[i][j] = false;
            parent[i][j] = {-1, -1}; // Initialize parent pointers
        }
    }

    // Starting point
    Point startPoint = {startR, startC};
    visited[startR][startC] = true;
    queue[++queueRear] = startPoint;

    // Possible moves (row and column offsets)
    int dRow[] = {-1, 1, 0, 0}; // Up, Down
    int dCol[] = {0, 0, -1, 1}; // Left, Right

    while (queueFront <= queueRear) {
        Point current = queue[queueFront++];

        // Check if the current cell is a target
        if (isTarget(current.x, current.y)) {
            reconstructPath(startPoint, current, nextMove);
            return true; // Path found
        }

        // Explore neighbors
        for (int i = 0; i < 4; ++i) {
            int nextR = current.x + dRow[i];
            int nextC = maze_tunnel::connectColumn(current.x,current.y,current.y + dCol[i]);

            if (isValid(nextR, nextC) && !visited[nextR][nextC]) {
                visited[nextR][nextC] = true;
                parent[nextR][nextC] = current; // Record parent
                queue[++queueRear] = {nextR, nextC};

                 // Check queue bounds (simple circular queue might be better)
                if (queueRear >= MAX_QUEUE_SIZE -1) {
                    Serial.println("BFS Queue Overflow!");
                    return false; // Prevent overflow
                }
            }
        }
    }

    return false; // No path found
}


// Modified direction decision logic
void Clockface::directionDecision(MapBlock nextBlk, bool moving_axis_x) {

    int currentMapR = (pacman->getY() - 2) / 5;
    int currentMapC = (pacman->getX() - 2) / 5;
    Direction nextMove = pacman->_direction; // Default to current direction

    // A power pellet changes the autonomous goal, not collision rules.
    if (pacman->_state == Pacman::State::INVENCIBLE) {
        const auto remaining=pacman->powerRemaining();
        pacman_hunt::Tile targets[GHOST_COUNT];
        unsigned count=0;
        for(byte i=0;i<GHOST_COUNT;++i){
            const auto* g=ghosts[i];
            if(g&&g->isEdible(true)) targets[count++]={g->getY()/5,maze_tunnel::cellColumn(g->getX())};
        }
        // Five 75 ms movements per tile; keep a tile-sized safety margin.
        const unsigned maxSteps=remaining>375 ? (remaining-375)/375 : 0;
        const auto aim=pacman_hunt::choose({currentMapR,currentMapC},targets,count,maxSteps,
                             [this](int r,int c){return isValid(r,c);});
        if(aim!=pacman_hunt::None) {
            const Direction dirs[]={Direction::RIGHT,Direction::LEFT,Direction::UP,Direction::DOWN};
            if(dirs[aim]!=pacman->_direction) pacman->turn(dirs[aim]);
            return;
        }
    }

    // Only released ghosts are threats, and never during invincibility.
    if (pacman->_state == Pacman::State::MOVING) {
        pacman_flee::Cell threats[GHOST_COUNT];
        unsigned count = 0;
        for (byte i = 0; i < GHOST_COUNT; ++i) {
            const Ghost* g = ghosts[i];
            if (g && g->isReleased()) {
                // Pick the nearest tile to a sprite moving between centers.
                threats[count++] = {g->getY() / 5, maze_tunnel::cellColumn(g->getX())};
            }
        }
        const Direction directions[] = {
            Direction::RIGHT, Direction::LEFT, Direction::UP, Direction::DOWN
        };
        static_assert(MAP_SIZE == pacman_flee::kSize, "Flee grid size mismatch");
        auto heading = pacman_flee::NoStep;
        for (int i = 0; i < 4; ++i) {
            if (directions[i] == pacman->_direction)
                heading = static_cast<pacman_flee::Step>(i);
        }
        const auto step = pacman_flee::choose(
            {currentMapR, currentMapC}, threats, count, heading, 3,
            [this](int r, int c) { return isValid(r, c); });
        if (step != pacman_flee::NoStep) {
            if (directions[step] != pacman->_direction)
                pacman->turn(directions[step]);
            return;
        }
    }

    if (findShortestPath(currentMapR, currentMapC, nextMove)) {
        // Path found, turn Pacman
        if (nextMove != pacman->_direction) {
             pacman->turn(nextMove);
        }
        // If the next move is the current direction, just continue straight.
        // No explicit action needed here as Pacman continues in its current direction by default.

    } else {
        // No path found (e.g., trapped or no food left)
        // Fallback to random turning if the immediate next block is invalid
         if (!contains(nextBlock(), PACMAN_MOVING_BLOCKS)) {
            turnRandom();
         }
         // Otherwise, continue straight if possible, or turn randomly if blocked.
         // The original random logic might still be useful as a fallback.
         // For simplicity now, if blocked, turn random. If not blocked, continue.
         // If the next block in the current direction is a wall, turn randomly.
         MapBlock immediateNext = nextBlock();
         if (contains(immediateNext, PACMAN_BLOCKING_BLOCKS)) {
             turnRandom();
         }
         // If the pathfinding failed but the next block is movable,
         // let Pacman continue straight. This might happen if pathfinding
         // fails due to queue overflow or other unexpected issues.
    }
}


void Clockface::resetMap() {

  memcpy( _MAP, _MAP_CONST, sizeof(_MAP_CONST) );
  drawMap();
  drawGhostHouse();
  updateClock(true);
}


int Clockface::countBlocks(Clockface::MapBlock elem) {
  int count = 0;
  for (int i = 0; i<MAP_SIZE; i++) {
    for (int j = 0; j<MAP_SIZE; j++) {
      if (_MAP[i][j] == elem)
        count++;
    }
  }

  return count;
}


void Clockface::turnRandom() {
  int dir = random(4);
  //int dir = 3;
  //pacman->_state = Pacman::State::TURNING;

  do {
    pacman->turn(static_cast<Direction>(dir));
    dir = random(4);
    //dir++;

    
  } while (!contains(nextBlock(), PACMAN_MOVING_BLOCKS));

  Serial.print("New direction: ");
  Serial.println(pacman->_direction);
}


Clockface::MapBlock Clockface::nextBlock() {
  return nextBlock(pacman->_direction);
}

Clockface::MapBlock Clockface::nextBlock(Direction dir) {

  Clockface::MapBlock map_block = Clockface::MapBlock::OUT_OF_MAP;

  if (pacman->getY()==maze_tunnel::Y) {
    if (pacman->getX()==maze_tunnel::FirstX && dir==Direction::LEFT)
      return static_cast<MapBlock>(_MAP[maze_tunnel::Row][MAP_SIZE-1]);
    if (pacman->getX()==maze_tunnel::LastX && dir==Direction::RIGHT)
      return static_cast<MapBlock>(_MAP[maze_tunnel::Row][0]);
  }
  if (dir == Direction::RIGHT) {
    if (pacman->getX()+pacman->SPRITE_SIZE < MAP_MAX_POS) {
      map_block = static_cast<MapBlock>(_MAP[(pacman->getY()-2)/5][((pacman->getX()-2)/5)+1]);
    }
    
  } else if (dir == Direction::DOWN) {
    if (pacman->getY()+pacman->SPRITE_SIZE < MAP_MAX_POS) {
      map_block = static_cast<MapBlock>(_MAP[((pacman->getY()-2)/5)+1][(pacman->getX()-2)/5]);
    }
  } else if (dir == Direction::LEFT) {

    if ((pacman->getX()-2) > 0) {
      map_block = static_cast<MapBlock>(_MAP[(pacman->getY()-2)/5][((pacman->getX()-2)/5)-1]);
    }

  } else if (dir == Direction::UP) {
    if ((pacman->getY()-2) > 0) {
      map_block = static_cast<MapBlock>(_MAP[((pacman->getY()-2)/5)-1][((pacman->getX()-2)/5)]);
    }
  }

  return map_block;

}

bool Clockface::contains(int v, const int* values) {
  
  for (int i = 1; i<values[0]+1; i++) {
    if (v == values[i])
      return true;
  }

  return false;
}

void Clockface::drawMap() 
{
  //Locator::getDisplay()->drawRGBBitmap(0, 0, _PACMAN_MAP, 64, 64);
  //Locator::getDisplay()->getPixel(0, 0);

  Locator::getDisplay()->fillRect(0, 0, 64, 64, 0x0000);



  uint16_t food_color = 0xB58C;
  uint16_t wall_color = 0x0016;
  uint16_t spcfood_color = 0xFBE0;



  Locator::getDisplay()->drawRect(0,0,64,64,wall_color);
  Locator::getDisplay()->drawRect(1,1,62,62,wall_color);
  Locator::getDisplay()->fillRect(0,maze_tunnel::Y,2,maze_tunnel::SpriteSize,0);
  Locator::getDisplay()->fillRect(62,maze_tunnel::Y,2,maze_tunnel::SpriteSize,0);


  for (int i=0; i<MAP_SIZE; i++) {
    for (int j=0; j<MAP_SIZE; j++) {
      if (_MAP[j][i] == MapBlock::FOOD) {
        Locator::getDisplay()->fillRect((i*5)+3,(j*5)+4,3,1,food_color);
      } else if (_MAP[j][i] == MapBlock::WALL) {
        Locator::getDisplay()->fillRect((i*5)+2,(j*5)+2,5,5,wall_color);
      } else if (_MAP[j][i] == MapBlock::CLOCK) {
        // Bottom panel: keep edge pixels black to match the approved 18-pixel artwork.
        if (j >= 9 && (i == 4 || i == 7)) {
          Locator::getDisplay()->fillRect(i == 4 ? 23 : 37, j*5+2, 4, 5, wall_color);
          continue;
        }
        Locator::getDisplay()->fillRect((i*5)+2,(j*5)+2,5,5,wall_color);
      } else if (_MAP[j][i] == MapBlock::GATE) {
        //Locator::getDisplay()->fillRect((i*5)+((bool)i*2),(j*5)+2,7,5,0x0000);
        Locator::getDisplay()->fillRect((i*5)+3,(j*5)+4,3,1,food_color);
      } else if (_MAP[j][i] == MapBlock::SUPER_FOOD) {
        Locator::getDisplay()->fillRect((i*5)+3,(j*5)+3,3,3,spcfood_color);
      } else if (_MAP[j][i] == MapBlock::PACMAN) {
        if (!pacman) pacman = new Pacman((i*5)+2,(j*5)+2);

        // Locator::getDisplay()->drawRGBBitmap((i*5)+2,(j*5)+2, _PACMAN_2, 5, 5);
        // pacmanState = !pacmanState;
      }
    }
  }

  
}
