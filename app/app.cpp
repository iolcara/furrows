// Runs the race one frame at a time, and draws the control panel. scene.cpp draws the picture above it.
#include "app.h"
#include <cmath>
#include <cstdio>

// The panel's colors, as 0xRRGGBB
static const Color PANEL = 0x1a2430, FRAME = 0xb48a4a, PAPER = 0xf2e6c8, QUIET = 0xa9b4b8, FAINT = 0x34404b, ACCENT = 0xe8b04a, INK = 0x0e151d;

// The button, in canvas pixels
static const int LEFT = 8, TOP = 177, WIDE = 100, TALL = 17;

void App::press() {
  if (race.stage() == Race::READY || race.stage() == Race::RUNNING) race.stop();
  else race.start();
}

void App::click(int x, int y) {
  if (x >= LEFT && x < LEFT + WIDE && y >= TOP && y < TOP + TALL) press();
}

bool App::moving() const { return race.stage() == Race::READY || race.stage() == Race::RUNNING || cheer_left > 0; }

bool App::tick() {
  Scene before = scene;
  race.work();
  Race::Stage stage = race.stage();
  if (stage != Race::DONE) cheer_left = 0;
  else if (stage != drawn) cheer_left = still ? 0 : CHEER_FRAMES;  // the race just ended
  else if (cheer_left) cheer_left--;

  for (Race::Runner who : {Race::ROWS, Race::COLUMNS}) {
    double done = race.progress(who);
    scene.done[who] = still && done < 1 ? std::floor(done * 8) / 8 : done;  // one whole row or column at a time
  }
  scene.racing = stage == Race::RUNNING;
  scene.winner = stage == Race::DONE ? race.ahead() : -1;
  scene.cheering = cheer_left > 0;
  scene.countdown = race.countdown();
  // The picture was drawn for 30 frames a second, so at 15 it takes two steps at a time.
  if (!still && (scene.racing || scene.cheering)) scene.frame = (scene.frame + 2) % Scene::FRAMES;

  // While they race, the results change in every frame. Otherwise, only draw what's new.
  bool changed = scene.racing || stage != drawn || scene.frame != before.frame || scene.countdown != before.countdown || scene.cheering != before.cheering;
  drawn = stage;
  return changed;
}

static std::string with(const char* pattern, double value) {
  char text[48];
  std::snprintf(text, sizeof text, pattern, value);
  return text;
}

std::string headline(const Race& race) {
  if (race.stage() != Race::DONE) return "";
  return race.ahead() == Race::ROWS ? "ROWS WIN" : "COLUMNS WIN";
}

std::string margin(const Race& race) {
  if (race.stage() != Race::DONE) return "";
  Race::Runner winner = race.ahead(), other = winner == Race::ROWS ? Race::COLUMNS : Race::ROWS;
  double times = race.lane(other).each() / race.lane(winner).each();
  return times < 1.05 ? "BUT ONLY JUST" : with("%.1f TIMES FASTER", times);
}

std::string figure(const Race& race, Race::Runner who, int line) {
  const Lane& lane = race.lane(who);
  if (line == 2) return with("%.0f PCT", std::floor(race.progress(who) * 100));
  if (!lane.read || race.stage() == Race::READY) return "...";  // the warm-up doesn't count
  return line == 0 ? with("%.0f M", lane.read / 1e6) : with("%.2f NS", lane.each());  // millions of numbers, and nanoseconds
}

void App::draw(Canvas& canvas) const {
  draw_scene(canvas, scene);
  canvas.box(0, Scene::HEIGHT, Canvas::W, Canvas::H - Scene::HEIGHT, PANEL);
  canvas.box(0, Scene::HEIGHT, Canvas::W, 1, FRAME);

  // What's going on, on the left
  Race::Stage stage = race.stage();
  bool busy = stage == Race::READY || stage == Race::RUNNING;
  bool full = stage == Race::NO_MEMORY;  // the computer couldn't spare the memory, so say that, and what to do
  std::string big = full ? "NO RACE" : stage == Race::DONE ? headline(race) : stage == Race::READY ? "GET READY" : stage == Race::RUNNING ? "PLOWING" : "FURROWS";
  std::string small = stage == Race::DONE ? margin(race) : busy ? "SAME NUMBERS. SAME TIME." : "WHICH WAY IS FASTER";
  canvas.text(LEFT, full ? 139 : 144, big, busy ? ACCENT : PAPER, 2);
  if (full) { canvas.text(LEFT, 156, "NOT ENOUGH MEMORY. CLOSE", ACCENT); canvas.text(LEFT, 166, "SOME APPS AND TRY AGAIN.", ACCENT); }
  else canvas.text(LEFT, 163, small, stage == Race::DONE ? ACCENT : QUIET);
  canvas.box(LEFT, TOP, WIDE, TALL, FRAME);
  canvas.text(LEFT + 6, TOP + 5, busy ? "STOP" : stage == Race::DONE ? "AGAIN" : "START", INK);
  canvas.text(LEFT + WIDE - 6 - Canvas::text_width("SPACE"), TOP + 5, "SPACE", 0x6b4a20);

  // The results, in the bottom right corner
  canvas.box(162, 143, 1, 51, FAINT);
  auto right = [&](int edge, int y, const std::string& words, Color c) { canvas.text(edge - Canvas::text_width(words), y, words, c); };
  const char* labels[] = {"READ", "EACH", "DONE"};
  for (int i = 0; i < 3; i++) canvas.text(170, 158 + i * 13, labels[i], QUIET);
  for (Race::Runner who : {Race::ROWS, Race::COLUMNS}) {
    int edge = who == Race::ROWS ? 252 : 312;
    right(edge, 144, who == Race::ROWS ? "ROWS" : "COLUMNS", who == Race::ROWS ? 0xe07a58 : 0x6fb4b8);
    for (int i = 0; i < 3; i++) right(edge, 158 + i * 13, figure(race, who, i), i == 2 ? ACCENT : PAPER);
  }
}
