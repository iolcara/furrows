#pragma once
#include <cstddef>
#include <vector>

// Time is counted in whole nanoseconds (billionths of a second).
using Nanos = long long;
const Nanos SECOND = 1000000000;

// One runner's work so far
struct Lane {
  int line = 0;        // the row or column it will read next
  long long read = 0;  // how many numbers it has read
  long long sum = 0;   // what they add up to
  Nanos spent = 0;     // how long that took

  double each() const { return read ? double(spent) / read : 0; }  // nanoseconds per number
};

// Two runners add up the same big square of numbers. ROWS reads it row by row, COLUMNS column by column.
//
// Memory is one long line, so the square is stored one row after another. The chip fetches it in
// small blocks of neighbors, called cache lines, and keeps them in its fastest memory, the cache.
// ROWS uses every number in a block before it moves on. COLUMNS uses one, then jumps thousands
// ahead to another block. The fastest cache can't hold that many blocks, so by the time COLUMNS
// comes back for the neighbors, they have to be fetched again.
//
// Both get the same amount of time in every frame, and a frame only counts if neither was
// interrupted. So whoever has read more is really ahead.
class Race {
 public:
  static const int FPS = 15;                 // frames a second, like an old video game
  enum Runner { ROWS, COLUMNS };
  enum Stage { WAITING, READY, RUNNING, DONE, NO_MEMORY };

  // The clock is handed in, so tests can pretend that time has passed.
  explicit Race(Nanos (*clock)(), int side = 5000) : clock(clock), side(side) {}

  void start();  // the stage is NO_MEMORY afterward if the computer couldn't spare 100 MB
  void stop();   // back to waiting
  void work();   // one frame of reading, for both runners

  Stage stage() const { return now; }
  const Lane& lane(Runner who) const { return lanes[who]; }
  double progress(Runner who) const;  // 0 at the start, 1 at the finish
  Runner ahead() const { return lanes[COLUMNS].read > lanes[ROWS].read ? COLUMNS : ROWS; }
  int countdown() const;              // 3, 2, 1 while getting ready
  size_t held() const { return grid.capacity(); }  // how many numbers are in memory right now

  static const int READY_FRAMES = 2 * FPS;  // two seconds
  static const int RACE_FRAMES = 6 * FPS;   // about six seconds for the winner
  static const Nanos SLICE = 5000000;      // each runner's time in one frame: 5 thousandths of a second

 private:
  bool run(Runner who, Lane& lane) const;
  void finish(Stage next);

  Nanos (*clock)();
  int side;
  std::vector<int> grid;  // side x side numbers. Only exists during a race.
  Lane lanes[2];
  Stage now = WAITING;
  int frames = 0;
  long long goal = 0;     // how many numbers it takes to win
};

// Adds up "count" numbers, moving "step" places through memory each time.
// Both runners use this. The step is the only difference between them.
long long add_line(const int* first, int count, int step);
