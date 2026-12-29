// Uses the app the way a person would, without opening a window or waiting for a real clock.
#include "app.h"
#include "../fake_clock.h"
#include <iostream>

int failures = 0;

void check(bool passed, const char* name) {
  std::cout << (passed ? "PASS  " : "FAIL  ") << name << "\n";
  if (!passed) failures++;
}

const Nanos MS = 1000000;

// Runs a whole race and returns what the panel says.
std::string result(App& app, Nanos rows, Nanos columns) {
  FakeClock::set(rows, columns);
  app.race.stop();
  app.press();
  for (int i = 0; i < 100000 && app.race.stage() != Race::DONE; i++) app.tick();
  return headline(app.race) + ", " + margin(app.race);
}

int main() {
  FakeClock::set(MS, MS);
  App app(FakeClock::now, 20);
  app.tick();
  check(app.race.stage() == Race::WAITING && headline(app.race).empty(), "it waits for you to start");
  app.type('x'); app.type('\0'); app.type('\n');
  app.click(-5, -5); app.click(9999, 9999); app.click(100, 50);
  check(app.race.stage() == Race::WAITING, "other keys and clicks do nothing");
  app.type(' ');
  app.tick();
  check(app.scene.countdown == 3 && app.scene.done[0] == 0, "Space starts the countdown");
  app.type(' ');
  app.tick();
  check(app.race.stage() == Race::WAITING && app.scene.countdown == 0, "Space again stops it");
  int hits = 0;
  for (int x = 0; x < Canvas::W; x++)
    for (int y = 0; y < Canvas::H; y++) { app.race.stop(); app.click(x, y); hits += app.race.stage() == Race::READY; }
  check(hits == 100 * 17, "every part of the button works, and nothing else does");
  app.race.stop(); app.click(8, 177); bool corner = app.race.stage() == Race::READY;
  app.race.stop(); app.click(107, 193);
  check(corner && app.race.stage() == Race::READY, "and it's where it's drawn");

  check(result(app, MS / 2, 2 * MS) == "ROWS WIN, 4.0 TIMES FASTER", "rows can win");
  check(app.scene.winner == 0 && app.scene.done[0] == 1 && app.scene.done[1] < 0.4, "the picture shows the same result");
  check(result(app, 2 * MS, MS / 2) == "COLUMNS WIN, 4.0 TIMES FASTER" && app.scene.winner == 1, "columns can win");
  check(result(app, MS, MS) == "ROWS WIN, BUT ONLY JUST", "a tie says so");
  check(result(app, 100 * MS / 100, 104 * MS / 100) == "ROWS WIN, BUT ONLY JUST", "so does a gap of 4 percent");
  check(result(app, 100 * MS / 100, 110 * MS / 100) == "ROWS WIN, 1.1 TIMES FASTER", "but not a gap of 10 percent");

  // Columns keep being interrupted. The headline must still match the field.
  FakeClock::set(2 * MS, MS / 2);
  app.press();
  for (int i = 0; app.race.stage() != Race::DONE && i < 100000; i++) { if (i % 3) FakeClock::jump_for[1] = SECOND; app.tick(); }
  check(headline(app.race) == "COLUMNS WIN" && app.scene.done[1] == 1 && app.scene.done[0] < 0.4, "interruptions can't crown the wrong winner");
  app.press();
  for (int i = 0; i < 1000; i++) { FakeClock::jump_for[1] = SECOND; app.tick(); }
  check(app.race.stage() == Race::READY && margin(app.race).empty(), "if every turn is interrupted, nobody wins");
  app.race.stop();

  // 90 frames of five batches, each four rows of 1000 numbers at 1 ms a batch: 1.8 million, at 250 ns each
  App bigger(FakeClock::now, 1000);
  result(bigger, MS, 2 * MS);
  check(figure(bigger.race, Race::ROWS, 0) == "2 M" && figure(bigger.race, Race::ROWS, 1) == "250.00 NS" && figure(bigger.race, Race::ROWS, 2) == "100 PCT", "the rows results are right");
  check(figure(bigger.race, Race::COLUMNS, 0) == "1 M" && figure(bigger.race, Race::COLUMNS, 1) == "500.00 NS" && figure(bigger.race, Race::COLUMNS, 2) == "60 PCT", "the columns results are right");

  // The runners must be exactly as far along as the reading is.
  FakeClock::set(MS, 5 * MS);
  app.press();
  bool honest = true;
  while (app.race.stage() != Race::DONE) {
    app.tick();
    for (Race::Runner who : {Race::ROWS, Race::COLUMNS}) honest = honest && app.scene.done[who] == app.race.progress(who);
  }
  check(honest, "the runners move exactly as far as the numbers they've read");
  check(furrow(0).line == 0 && furrow(0).along == 0 && furrow(1).line == 7, "the field starts and ends in the right places");
  check(furrow(1.5 / 8).line == 1 && furrow(1.25 / 8).along == 0.75, "every second line is plowed backwards");

  App calm(FakeClock::now, 20);
  calm.still = true;
  FakeClock::set(MS, MS);
  calm.press();
  bool steps = true;
  while (calm.race.stage() != Race::DONE) { calm.tick(); double at = calm.scene.done[0] * 8; steps = steps && at == (int)at; }
  check(steps && calm.scene.frame == 0, "with Reduce motion, runners move one whole row or column at a time");

  // Count how often the picture needs drawing. Drawing when nothing has changed wastes power.
  App idle(FakeClock::now, 20);
  auto redraws = [&](App& a, int ticks) { int n = 0; while (ticks--) n += a.tick(); return n; };
  check(redraws(idle, 1000) == 0 && !idle.moving(), "it draws nothing while it waits, and the timer can stop");
  FakeClock::set(MS, 2 * MS);
  idle.press();
  check(redraws(idle, Race::READY_FRAMES - 1) == 3 && idle.moving(), "it draws the countdown three times, once for each number");
  check(redraws(idle, Race::RACE_FRAMES + 1) == Race::RACE_FRAMES + 1 && idle.race.stage() == Race::DONE, "it draws every frame of the race");
  bool timer = true;  // the window stops calling tick() as soon as moving() is false, so it has to stay true until the end
  int cheers = 0;
  for (int i = 0; i < 10 * Race::FPS; i++) { timer = timer && idle.moving(); cheers += idle.tick(); }
  check(timer && cheers == 10 * Race::FPS && !idle.scene.cheering && !idle.moving(), "the crew cheers for ten seconds, then settles");
  check(Race::FPS == 15 && idle.scene.frame == 2 * (Race::RACE_FRAMES + 10 * Race::FPS), "at 15 frames a second, the picture moves as fast as it did at 30");
  check(redraws(idle, 1000) == 0, "and then it draws nothing again");
  idle.press();
  check(idle.moving() && idle.tick(), "another race wakes it up");
  while (idle.race.stage() != Race::RUNNING) idle.tick();
  redraws(idle, 5);
  idle.press();
  check(redraws(idle, 1) == 1 && !idle.moving() && redraws(idle, 100) == 0, "STOP is drawn once, so no old picture is left up");
  while (calm.moving()) calm.tick();
  check(redraws(calm, 1000) == 0 && !calm.scene.cheering, "with Reduce motion, it rests as soon as the race ends");

  App huge(FakeClock::now, 2000000000);  // no computer has room for this many numbers
  Canvas before, after;
  huge.draw(before);
  huge.press();
  check(redraws(huge, 1) == 1 && !huge.moving() && redraws(huge, 100) == 0, "if there isn't enough memory, it draws once and rests");
  huge.draw(after);
  bool told = true;  // the words must really be on the panel, in the gold that results get
  for (auto& words : {"NOT ENOUGH MEMORY. CLOSE", "SOME APPS AND TRY AGAIN."}) {
    Canvas alone;
    int y = words[0] == 'N' ? 156 : 166;
    alone.text(8, y, words, 1);
    for (int j = y; j < y + 7; j++) for (int i = 8; i < 160; i++) told = told && (alone.pixels[j * Canvas::W + i] == 1) == (after.pixels[j * Canvas::W + i] == 0xe8b04a);
    for (const char* c = words; *c; c++) { Canvas one; one.text(0, 0, std::string(1, *c), 1); told = told && (*c == ' ' || one.pixels != Canvas().pixels); }  // the font has every letter
    told = told && 8 + Canvas::text_width(words) < 162;
  }
  check(told && before.pixels != after.pixels, "and it says so, and what to do");
  huge.press();
  check(huge.race.stage() == Race::NO_MEMORY && headline(huge.race).empty(), "trying again is safe");

  App patient(FakeClock::now, 20);
  patient.scene.frame = Scene::FRAMES - 5;
  bool in_range = true;
  result(patient, MS, MS);
  while (patient.moving()) { patient.tick(); in_range = in_range && patient.scene.frame >= 0 && patient.scene.frame < Scene::FRAMES; }
  check(in_range && patient.scene.frame < 1000, "the frame counter starts over instead of growing forever");

  // Draw off every edge. Each edge gets a near miss, which must not land anywhere else in the picture,
  // and a far miss, which would crash if the check in Canvas::dot were missing.
  Canvas edges;
  edges.pixels.resize(Canvas::W * (Canvas::H + 1));  // a spare row, to catch dots just below the bottom
  const std::vector<Color> blank = edges.pixels;
  for (int i = 0; i < Canvas::W; i++)
    for (int miss : {1, 1000000}) {
      edges.dot(-miss, i % Canvas::H, 0xffffff);
      edges.dot(Canvas::W - 1 + miss, i % Canvas::H, 0xffffff);
      edges.dot(i, -miss, 0xffffff);
      edges.dot(i, Canvas::H - 1 + miss, 0xffffff);
    }
  check(edges.pixels == blank, "nothing can be drawn past any edge");

  // Draw every stage of a race, then some impossible scenes. This catches crashes.
  Canvas canvas;
  int drawn = 0;
  FakeClock::set(MS, 5 * MS);
  app.press();
  while (app.race.stage() != Race::DONE) { app.tick(); app.draw(canvas); drawn++; }
  for (double done : {-1.0, 0.0, 0.125, 0.999999, 1.0, 5.0})
    for (int winner : {-1, 0, 1}) { app.scene.done[0] = app.scene.done[1] = done; app.scene.winner = winner; app.scene.frame = Scene::FRAMES - 1; app.draw(canvas); drawn++; }
  std::cout << "PASS  drew " << drawn << " pictures without crashing\n";

  return failures;  // 0 means success. Scripts stop on anything else.
}
