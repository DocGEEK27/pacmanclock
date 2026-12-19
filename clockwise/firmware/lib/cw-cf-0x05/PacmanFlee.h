#pragma once

#include <stdint.h>
#include "MazeTunnel.h"

namespace pacman_flee {
constexpr int kSize = maze_tunnel::Size;
constexpr uint8_t kUnreachable = 255;
struct Cell { int row, col; };
enum Step { Right, Left, Up, Down, NoStep };

template <typename Walkable>
Step choose(Cell from, const Cell* threats, unsigned count, Step heading,
            uint8_t nearby, Walkable walkable) {
    if (!count) return NoStep;
    const auto valid = [&walkable](int r, int c) {
        return r >= 0 && r < kSize && c >= 0 && c < kSize && walkable(r, c);
    };
    if (!valid(from.row, from.col)) return NoStep;

    uint8_t distances[kSize * kSize];
    for (auto& distance : distances) distance = kUnreachable;
    uint8_t queue[kSize * kSize];
    unsigned tail = 0;
    for (unsigned i = 0; i < count; ++i) {
        const auto g = threats[i];
        if (!valid(g.row, g.col)) continue;
        const int at = g.row * kSize + g.col;
        if (distances[at] == 0) continue;
        distances[at] = 0;
        queue[tail++] = static_cast<uint8_t>(at);
    }

    const int dr[] = {0, 0, -1, 1};
    const int dc[] = {1, -1, 0, 0};
    for (unsigned head = 0; head < tail; ++head) {
        const int at = queue[head];
        for (int step = 0; step < 4; ++step) {
            const int row=at/kSize, col=at%kSize;
            const int r=row+dr[step], c=maze_tunnel::connectColumn(row,col,col+dc[step]);
            if (!valid(r, c)) continue;
            const int next = r * kSize + c;
            if (distances[next] != kUnreachable) continue;
            distances[next] = distances[at] + 1;
            queue[tail++] = static_cast<uint8_t>(next);
        }
    }

    const auto distance = distances[from.row * kSize + from.col];
    if (distance > nearby) return NoStep;
    Step best = NoStep;
    uint8_t bestDistance = 0;
    for (int step = 0; step < 4; ++step) {
        const int r=from.row+dr[step], c=maze_tunnel::connectColumn(from.row,from.col,from.col+dc[step]);
        if (!valid(r, c)) continue;
        const auto candidate = distances[r * kSize + c];
        if (best == NoStep || candidate > bestDistance ||
            (candidate == bestDistance && step == heading)) {
            best = static_cast<Step>(step);
            bestDistance = candidate;
        }
    }
    return best;
}
}
