#include "race.h"
#include <algorithm>
#include <exception>

long long add_line(const int* first, int count, int step) {
  long long sum = 0;
  for (long long i = 0; i < count; i++) sum += first[i * step];
  return sum;
}

void Race::start() {
  // About 100 MB. It has to be much bigger than the chip's own fast memory, or there's no race.
  stop();
  try { grid.resize((size_t)side * side); }
  catch (const std::exception&) { finish(NO_MEMORY); return; }
  for (size_t i = 0; i < grid.size(); i++) grid[i] = i * 7919 % 1000;  // any mixed-up numbers will do
  frames = 0;
  goal = 0;
  now = READY;
}

void Race::stop() {
  lanes[ROWS] = lanes[COLUMNS] = Lane();
  finish(WAITING);
}

void Race::finish(Stage next) {
  now = next;
  std::vector<int>().swap(grid);  // gives the memory back right away. clear() would hold on to it.
}

// Reads whole rows or columns until this runner's time for the frame is up, and adds the work to "lane".
// Returns false if it took far too long, because the computer was busy with something else or asleep.
bool Race::run(Runner who, Lane& lane) const {
  Nanos began = clock(), spent = 0;
  while (spent < SLICE) {
    for (int i = 0; i < 4; i++) {  // four at a time, so checking the clock doesn't slow the race
      lane.sum += who == ROWS ? add_line(&grid[(size_t)lane.line * side], side, 1) : add_line(&grid[lane.line], side, side);
      lane.line = (lane.line + 1) % side;
      lane.read += side;
    }
    spent = clock() - began;
  }
  lane.spent += spent;
  return spent < SLICE * 4;
}

void Race::work() {
  if (now != READY && now != RUNNING) return;
  // Take turns going first, in case going first is an advantage.
  Runner first = frames % 2 ? COLUMNS : ROWS, second = first == ROWS ? COLUMNS : ROWS;
  Lane next[2] = {lanes[ROWS], lanes[COLUMNS]};
  bool fair = run(first, next[first]);
  fair = run(second, next[second]) && fair;
  // If either turn was interrupted, neither counts. Dropping just one would favor the other runner.
  if (fair) std::copy(next, next + 2, lanes);
  frames++;

  if (now == READY && frames >= READY_FRAMES && lanes[ROWS].read && lanes[COLUMNS].read) {
    // The countdown was also a warm-up. Its speeds set the length of the race, so it takes
    // about as long on a fast computer as on a slow one. Then both start again from zero.
    double fastest = std::min(lanes[ROWS].each(), lanes[COLUMNS].each());
    goal = std::max(1LL, (long long)(SLICE * RACE_FRAMES / fastest));
    lanes[ROWS] = lanes[COLUMNS] = Lane();
    now = RUNNING;
  } else if (now == RUNNING && std::max(lanes[ROWS].read, lanes[COLUMNS].read) >= goal) {
    finish(DONE);
  }
}

double Race::progress(Runner who) const { return goal ? std::min(1.0, double(lanes[who].read) / goal) : 0; }

int Race::countdown() const { return now == READY ? std::max(1, 3 - frames * 3 / READY_FRAMES) : 0; }
