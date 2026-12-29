// Checks the race with a small grid and a pretend clock. Nothing here depends on how fast this computer is.
#include "fake_clock.h"
#include <cmath>
#include <iostream>

int failures = 0;

void check(bool passed, const char* name) {
  std::cout << (passed ? "PASS  " : "FAIL  ") << name << "\n";
  if (!passed) failures++;
}

const Nanos MS = 1000000;
const int SIDE = 20;  // 20 rows is exactly five batches, so one turn at 1 ms a batch reads the grid once

int finish(Race& race) {  // returns how many frames it took
  int frames = 0;
  while (race.stage() != Race::DONE && frames < 100000) { race.work(); frames++; }
  return frames;
}

int main() {
  const int small[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};  // three rows of three
  check(add_line(small + 3, 3, 1) == 4 + 5 + 6, "a row adds up its neighbors");
  check(add_line(small + 1, 3, 3) == 2 + 5 + 8, "a column jumps from row to row");

  // One slow batch fills a whole turn, so each runner reads just four rows or four columns. The two sums
  // differ, which proves they really read different things. Over the whole grid they'd be the same.
  FakeClock::set(5 * MS, 5 * MS);
  Race one_batch(FakeClock::now, SIDE);
  one_batch.start();
  one_batch.work();
  check(one_batch.lane(Race::ROWS).sum == 40040, "the first four rows add up to 40040");
  check(one_batch.lane(Race::COLUMNS).sum == 40080, "the first four columns add up to 40080");

  FakeClock::set(MS, MS);
  Race race(FakeClock::now, SIDE);
  race.work();
  check(race.stage() == Race::WAITING && race.lane(Race::ROWS).read == 0 && race.held() == 0, "nothing happens before it starts");

  race.start();
  check(race.stage() == Race::READY && race.countdown() == 3 && race.held() >= SIDE * SIDE, "the countdown starts at 3");
  race.work();
  check(race.lane(Race::ROWS).read == SIDE * SIDE && race.lane(Race::COLUMNS).read == SIDE * SIDE, "each turn here reads the whole grid once");
  long long total = 0;
  for (long long i = 0; i < SIDE * SIDE; i++) total += i * 7919 % 1000;  // the same numbers, added up in plain order
  check(race.lane(Race::ROWS).sum == total && race.lane(Race::COLUMNS).sum == total, "both ways get the right total");
  while (race.stage() == Race::READY) race.work();
  check(race.lane(Race::ROWS).read == 0 && race.progress(Race::COLUMNS) == 0, "the warm-up doesn't count");
  check(finish(race) == Race::RACE_FRAMES, "an even race lasts as long as it should");
  check(Race::READY_FRAMES == 2 * Race::FPS && Race::RACE_FRAMES == 6 * Race::FPS, "two seconds to get ready, and six to race");
  check(race.progress(Race::ROWS) == 1 && race.progress(Race::COLUMNS) == 1, "and ends in a tie");
  check(race.held() == 0, "the numbers are gone from memory once it's over");

  FakeClock::set(MS / 2, 2 * MS);
  race.start();
  while (race.stage() == Race::READY) race.work();
  check(finish(race) == Race::RACE_FRAMES, "the faster runner sets the length of the race");
  check(race.progress(Race::ROWS) == 1 && race.progress(Race::COLUMNS) < 0.4, "slow columns fall behind");
  check(std::abs(race.lane(Race::COLUMNS).each() / race.lane(Race::ROWS).each() - 4) < 0.01, "and are measured as 4 times slower");
  FakeClock::set(2 * MS, MS / 2);
  race.start();
  finish(race);
  check(race.progress(Race::COLUMNS) == 1 && race.progress(Race::ROWS) < 0.4, "columns can win too, if they're really faster");

  FakeClock::set(MS, MS);
  race.start();
  while (race.stage() == Race::READY) race.work();
  race.work();
  Lane rows = race.lane(Race::ROWS), columns = race.lane(Race::COLUMNS);
  FakeClock::jump = 3600 * SECOND;  // the Mac goes to sleep for an hour during the next turn
  race.work();
  check(race.lane(Race::COLUMNS).spent == columns.spent && race.lane(Race::COLUMNS).read == columns.read, "a turn interrupted by sleep doesn't count");
  check(race.lane(Race::ROWS).spent == rows.spent && race.lane(Race::ROWS).read == rows.read, "and neither does the other runner's");
  race.work();
  check(race.lane(Race::COLUMNS).spent > columns.spent, "then the race carries on");
  while (race.stage() == Race::RUNNING) {  // something interrupts columns in two frames out of three
    if (FakeClock::turns / 2 % 3) FakeClock::jump_for[1] = SECOND;
    race.work();
  }
  check(race.lane(Race::ROWS).read == race.lane(Race::COLUMNS).read, "interrupting one runner over and over doesn't help the other");

  race.stop();
  check(race.stage() == Race::WAITING && race.held() == 0 && race.lane(Race::ROWS).read == 0, "stopping clears everything");
  race.start();
  check(race.stage() == Race::READY && race.countdown() == 3, "it can start again");

  Race huge(FakeClock::now, 2000000000);  // no computer has room for this many numbers
  huge.start();
  huge.work();
  check(huge.stage() == Race::NO_MEMORY && huge.held() == 0 && huge.lane(Race::ROWS).read == 0, "if there isn't enough memory, there's no race, and no crash");

  return failures;  // 0 means success. Scripts stop on anything else.
}
