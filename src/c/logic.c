#include "logic.h"

void logic_phrase(int hour, int minute, bool quarters, int *step, int *spoken) {
  // rounded to the nearest 5 or 15 minutes
  int rounded = quarters ? (minute + 7) / 15 * 3 : (minute + 2) / 5;
  if (rounded == 12) {
    rounded = 0;
    hour++;
  }
  *step = rounded;
  *spoken = (hour + (rounded >= 4)) % 12;     // from :20 on, the next hour
}

int logic_parts(int minute, bool quarters) {
  return quarters ? (minute + 7) % 15 + 1 : (minute + 2) % 5 + 1;
}

// A running day number for a date in the Gregorian calendar.
static long prv_day_number(int year, int month, int day) {
  year -= month <= 2;
  const long era = year / 400;
  const int of_era = year - era * 400;
  const int of_year = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  return era * 146097 + of_era * 365L + of_era / 4 - of_era / 100 + of_year;
}

int logic_days_left(int year, int month, int day, int target) {
  if (target <= 0) {
    return -1;
  }
  const long days = prv_day_number(target / 10000, target / 100 % 100, target % 100) -
                    prv_day_number(year, month, day);
  return days < 0 ? -1 : (days > 999 ? 999 : (int)days);
}

int logic_moon(long long unix_time) {
  const long long new_moon = 947182440;       // 6 January 2000, 18:14 UTC
  const long long cycle = 2551443;            // seconds
  long long age = (unix_time - new_moon) % cycle;
  if (age < 0) {
    age += cycle;
  }
  return (int)(age * 1000 / cycle);
}
