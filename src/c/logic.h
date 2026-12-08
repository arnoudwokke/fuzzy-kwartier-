// The sums of the face. No Pebble calls: tested on a PC.
#pragma once
#include <stdbool.h>

// Which phrase the time has: step 0..11 (five minutes after the hour, times
// step) and the hour that is spoken, 0..11. With `quarters` only steps 0, 3, 6, 9.
void logic_phrase(int hour, int minute, bool quarters, int *step, int *spoken);

// The bar at the bottom: how many of its 5 or 15 parts are full (at least 1).
int logic_parts(int minute, bool quarters);

// Days from today to the target, given as yyyymmdd. -1 if there is nothing to
// count to: no target, or it has passed.
int logic_days_left(int year, int month, int day, int target);

// Age of the moon in thousandths of its cycle: 0 new, 500 full.
int logic_moon(long long unix_time);
