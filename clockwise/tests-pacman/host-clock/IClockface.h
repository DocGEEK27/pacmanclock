#pragma once
#include "Arduino.h"
#include <cstdio>
class CWDateTime {
  char hour[3], minute[3];
public:
  const char* getHour(const char*){std::snprintf(hour,3,"%02u",22u);return hour;}
  const char* getMinute(const char*){std::snprintf(minute,3,"%02u",19u+static_cast<unsigned>((millis()/60000)%2));return minute;}
  bool pacmanUses24Hour() const { return true; }
  bool pacmanMonthFirst() const { return false; }
  bool getClockFields(int (&f)[5]) {
    f[0]=22; f[1]=19+static_cast<unsigned>((millis()/60000)%2);
    f[2]=19; f[3]=12; f[4]=2026; return true;
  }
  unsigned long getMilliseconds(){return 123;}
};
class IClockface {
 virtual void setup(CWDateTime*)=0;
 virtual void update()=0;
};
