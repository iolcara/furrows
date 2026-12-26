#pragma once
#include "race.h"

// A pretend clock for tests. It decides how long each runner's reading seems to take,
// so a test can make either one slow without waiting for anything.
//
// The race asks for the time once when a runner's turn begins, then again after every batch it reads.
// So the first call starts a turn, and each later call adds one batch's cost, until the turn's time is up.
struct FakeClock {
  static inline Nanos time = 0, began = 0, cost[2] = {0, 0}, jump = 0, jump_for[2] = {0, 0};  // a jump is an interruption: for whoever is next, or for one runner
  static inline long long turns = 0;
  static inline bool timing = false;

  // Each cost is how long one batch of four rows or columns takes.
  static void set(Nanos rows, Nanos columns) { time = began = 0; cost[0] = rows; cost[1] = columns; jump = jump_for[0] = jump_for[1] = 0; turns = 0; timing = false; }

  static Nanos now() {
    if (!timing) { timing = true; return began = time; }
    // The runners swap who goes first in every frame: rows, columns, columns, rows, and so on.
    bool columns = (turns % 2 != 0) != (turns / 2 % 2 != 0);
    time += cost[columns] + jump + jump_for[columns];
    jump = jump_for[columns] = 0;
    if (time - began >= Race::SLICE) { timing = false; turns++; }
    return time;
  }
};
