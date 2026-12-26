// Paints the picture, back to front: sky, bay, trees, meadow, the field, then the people.
// The square field is a picture of memory, roped down the middle. The left half is plowed row by row
// and the right half column by column, exactly as fast as each runner really reads.
// y = 0 is the top row, so a smaller y is higher up. Many numbers here are positions and sizes
// picked by eye. Change them freely and see how it looks.
#include "scene.h"
#include <algorithm>
#include <cmath>
#include <initializer_list>

static const int W = Canvas::W, SHORE = 48, TOP = 70, BOTTOM = 131;  // the field's top and bottom edges
static const int LINES = 8;  // each half of the field has 8 rows and 8 columns
static const double PI = 3.14159265358979;
static const Color DARK = 0x231c22, CREAM = 0xe2d3b0, BRONZE = 0xc08a3c;

struct Spot { double x, y; };

// Old games faked extra colors by checkering two of them. This decides which one a pixel gets.
static bool dither(int x, int y, double amount) {
  static const int grid[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  return amount * 16 > grid[y & 3][x & 3] + 0.5;
}

// The same "random" number every time for the same input, so the picture never jumps around.
// The big numbers have no meaning. They just stir the bits well.
static int scatter(int n) { unsigned x = n * 2654435761u; x ^= x >> 15; x *= 2246822519u; return (x ^ x >> 13) & 0xFFFF; }

// One stroke of a thick line: where it starts and ends, and how thick it is at each end
struct Stroke { double x0, y0, r0, x1, y1, r1; };

// Draws strokes as one shape with a dark edge around the outside. The edges all go first,
// so where two strokes meet, no line shows between them.
static void shape(Canvas& canvas, Color c, std::initializer_list<Stroke> strokes, double edge = 0.8) {
  for (const Stroke& k : strokes) canvas.limb(k.x0, k.y0, k.r0 + edge, k.x1, k.y1, k.r1 + edge, DARK);
  for (const Stroke& k : strokes) canvas.limb(k.x0, k.y0, k.r0, k.x1, k.y1, k.r1, c);
}

// ---- The people. There's one way to draw a person, and this table is all that tells them apart. ----

enum Hat { NO_HAT, BAND, CAP };
struct Look { Color skin, tunic, hair; bool beard; Hat hat; };
static const Look LOOKS[] = {
  {0xb87848, 0xa8482f, 0x3a2620, true, BAND},     // the sailor with the reel in Knots. He runs the rows.
  {0x925a38, 0x34686f, 0x8a5a34, true, CAP},      // the sailor with the rope in Knots. He runs the columns.
  {0xd9a878, 0xc79a4a, 0x6b4428, false, NO_HAT},  // the rest of the crew
  {0x6e4228, 0x8a9a5a, 0x1f1a1c, true, NO_HAT},
  {0xc98f60, 0x6f5a86, 0xb8743a, true, BAND},
  {0xb87848, 0xd8c79c, 0x2a2226, false, CAP},
  {0x84502f, 0xb5662f, 0x3a2620, false, BAND},
  {0xe0b48c, 0x4a6a8c, 0xd0a860, true, NO_HAT},
};

struct Pose {
  int facing = 1;     // 1 for right and -1 for left
  double stride = 0;  // where they are in a running step. 1 is two full paces.
  bool running = false, cheering = false;
};

// Draws a person standing at "feet". At size 1 they're 24 pixels tall.
static void draw_person(Canvas& canvas, Spot feet, double size, const Look& look, const Pose& pose) {
  double swing = pose.running ? std::sin(pose.stride * 2 * PI) : 0, lean = pose.running ? 1.6 : 0;
  // at() turns "this far forward of the feet and this far up" into a place on the canvas, whichever way they face.
  // stroke() makes one thick line between two such places. Both scale with the person's size.
  auto at = [&](double forward, double up) { return Spot{feet.x + pose.facing * forward * size, feet.y - up * size}; };
  auto stroke = [&](Spot a, double r0, Spot b, double r1) { return Stroke{a.x, a.y, r0 * size, b.x, b.y, r1 * size}; };
  auto arm = [&](double side) {
    Spot hand = pose.cheering ? at(side * 5, 25) : pose.running ? at(lean + 4 * side * swing + 2, 12) : at(side * 3.6, 9);
    shape(canvas, look.skin, {stroke(at(lean + side * 2, 16), 1.2, hand, 1)});
  };
  canvas.oval(feet.x, feet.y, 5 * size, 1.4 * size, 0x4a5a34);  // shadow
  arm(-1);
  for (int side : {-1, 1}) shape(canvas, look.skin, {stroke(at(0, 8), 1.4, at(side * (1.8 + 3.4 * swing), 0.8 + std::max(0.0, side * swing) * 2), 1)});
  shape(canvas, look.tunic, {stroke(at(lean, 15.5), 2.8, at(0, 8), 3.2)});
  canvas.limb(at(-2.6, 10.6).x, feet.y - 10.6 * size, 0.6, at(2.8, 10.6).x, feet.y - 10.6 * size, 0.6, 0x5a3426);  // belt
  Spot head = at(lean, 20.5);
  shape(canvas, look.hair, {stroke(head, 2.9, at(lean - 0.6, 21.4), 2.7)});
  canvas.oval(head.x + pose.facing * size, head.y + 0.4 * size, 2 * size, 2.3 * size, look.skin);
  if (look.beard) canvas.oval(head.x + pose.facing * size, head.y + 2.2 * size, 2 * size, 1.4 * size, look.hair);
  if (look.hat == CAP) shape(canvas, BRONZE, {stroke(at(lean, 22.2), 2.4, at(lean - 0.4, 24.6), 0.8)}, 0.5);
  if (look.hat == BAND) canvas.limb(at(lean - 2.8, 21.4).x, at(0, 21.4).y, 0.6, at(lean + 2.8, 22).x, at(0, 22).y, 0.6, CREAM);
  arm(1);
}

// ---- The place ----

static void draw_sky_and_bay(Canvas& canvas, const Scene& s) {
  // Five colors from top to horizon, with four bands of dithering between them
  const Color sky[] = {0x3a6078, 0x5f8794, 0x93a79c, 0xd2b080, 0xf0cc8e};
  for (int y = 0; y < SHORE; y++) {
    double at = y * 4.0 / SHORE;
    int band = std::min(3, (int)at);
    for (int x = 0; x < W; x++) canvas.dot(x, y, sky[band + dither(x, y, at - band)]);
  }
  canvas.oval(92, 17, 8.8, 8.8, 0xfbe6b0);
  for (int i = 0; i < 6; i++) {  // thin clouds, drifting very slowly
    int x = (scatter(i) + s.frame / 40) % (W + 60) - 60, y = 5 + scatter(i + 9) % 22, wide = 22 + scatter(i + 5) % 30;
    canvas.box(x, y, wide, 1, 0xecd2a4);
    canvas.box(x + 5, y + 1, wide - 13, 1, 0xc9b898);
  }
  for (int x = 0; x < W; x++) {  // the snowy mountain from Thaw, and hills
    int jag = scatter(x / 3) % 3, peak = (int)(8 + std::abs(x - 214) * 0.62 + jag), hills = (int)(37 + 4 * std::sin(x * 0.05) + std::max(0.0, (132 - x) * 0.7) + jag / 2);
    for (int y = peak; y < SHORE; y++) canvas.dot(x, y, y < 18 + scatter(x) % 5 ? 0xefe6d4 : x > 214 ? 0x5d7082 : 0x7d8f92);
    if (x > 116) for (int y = hills; y < SHORE; y++) canvas.dot(x, y, 0x55705a);
    for (int y = 42; x <= 116 && y < SHORE; y++) canvas.dot(x, y, (x + y * 5 + s.frame / 12) % 13 < 3 ? 0x7fb0ac : 0x3f7480);
  }
  // The ship, at anchor in the bay
  shape(canvas, 0x6b4632, {{48, 41, 1.6, 56, 43, 2}, {56, 43, 2, 72, 43, 2}, {72, 43, 2, 78, 40, 1.2}, {48, 41, 1.6, 46, 34, 0.8}});
  canvas.box(62, 21, 1, 21, DARK);
  canvas.box(54, 24, 17, 12, CREAM);
  canvas.box(54, 24, 17, 1, 0x6b4632);
  canvas.oval(62.5, 30, 3, 3, 0xb5502f);
}

static void draw_meadow(Canvas& canvas) {
  for (int y = SHORE; y < Scene::HEIGHT; y++)
    for (int x = 0; x < W; x++) {
      int tuft = scatter(x * 131 + y * 977) % 60;
      Color grass = dither(x, y, (y - SHORE) / 110.0) ? 0x587a3c : 0x76954a;
      canvas.dot(x, y, tuft == 0 ? 0xe8d070 : tuft == 1 ? 0xe0e4d0 : tuft < 6 ? 0x4a6a34 : grass);
    }
  // The far edge of the woods: pines and round trees, taller toward the sides
  for (int i = 0; i < 44; i++) {
    int x = i * 7 + 3 + scatter(i) % 5, tall = 7 + std::abs(x - 160) / 9 + scatter(i + 40) % 6, foot = SHORE + 5 + scatter(i + 80) % 3;
    if (x > 34 && x < 92) continue;  // a gap, so the ship can be seen
    if (scatter(i + 7) % 3) {
      for (int j = 0; j < tall; j++) canvas.box(x - j / 3, foot - tall + j, j / 3 * 2 + 1, 1, j % 4 == 3 ? 0x2c4a3a : 0x23402f);
    } else {
      canvas.box(x, foot - tall / 2, 2, tall / 2, 0x5a3f2a);
      canvas.oval(x + 1, foot - tall * 0.65, tall * 0.45, tall * 0.4, 0x3f6634);
      canvas.oval(x + 2, foot - tall * 0.75, tall * 0.28, tall * 0.22, 0x6a8f45);
    }
  }
}

// ---- The field ----

Furrow furrow(double done) {
  double at = std::min(1.0, std::max(0.0, done)) * LINES;
  int line = std::min(LINES - 1, (int)at);
  double along = at - line;
  return {line, line % 2 ? 1 - along : along};
}

// The field gets wider toward us. This is half its width at row y.
static double half_width(double y) { return 76 + 44 * (y - TOP) / (BOTTOM - TOP); }

// Where a point of the field is on the canvas. Across and down go from 0 to 1 within one runner's half.
// The path down the middle takes up the last 0.03 of each half, which leaves 0.97 for grass.
// Raising "down" to the power 1.2 squeezes the far rows together, so the field looks like it's lying flat.
static Spot on_field(int who, double across, double down) {
  double y = TOP + (BOTTOM - TOP) * std::pow(down, 1.2);
  return {160 + half_width(y) * (who ? 0.03 + 0.97 * across : -1 + 0.97 * across), y};
}

static void draw_field(Canvas& canvas, const Scene& s) {
  // This goes the other way from on_field(): from each pixel back to a point in the field.
  for (int y = TOP - 2; y <= BOTTOM + 2; y++) {
    double wide = half_width(y), down = std::pow(std::max(0.0, double(y - TOP) / (BOTTOM - TOP)), 1 / 1.2);
    for (int x = (int)(160 - wide - 3); x <= 160 + wide + 3; x++) {
      int who = x >= 160;
      double across = who ? ((x - 160) / wide - 0.03) / 0.97 : ((x - 160) / wide + 1) / 0.97;
      if (across < 0 || across >= 1 || down >= 1 || y < TOP) { canvas.dot(x, y, (x + y) % 4 ? 0xc9b07a : 0xa8905c); continue; }  // the path around it
      // The two halves are the same, except that one swaps across and down.
      double line = (who ? across : down) * LINES, along = who ? down : across;
      Furrow now = furrow(s.done[who]);
      bool plowed = (int)line < now.line || s.done[who] >= 1 || ((int)line == now.line && (now.line % 2 ? along > now.along : along < now.along));
      double groove = line * 3 - std::floor(line * 3);
      bool light = ((int)line + (int)(along * LINES)) % 2;
      canvas.dot(x, y, plowed ? (groove < 0.4 ? 0x5a3a28 : groove > 0.8 ? 0xa8744a : 0x8a5a3a) : light ? 0x93b258 : 0x82a24c);
    }
  }
  for (int who : {0, 1}) {  // a sign for each half
    const char* name = who ? "COLUMNS" : "ROWS";
    int wide = Canvas::text_width(name) + 8, x = (int)on_field(who, 0.5, 1).x - wide / 2;
    canvas.box(x, 125, wide, 11, DARK);
    canvas.box(x + 1, 126, wide - 2, 9, LOOKS[who].tunic);
    canvas.text(x + 4, 127, name, 0xf2e6c8);
  }
}

static void draw_crew(Canvas& canvas, const Scene& s) {
  // Along the far edge, then down both sides, so nearer people cover farther ones
  static const struct { int x, y; double size; } PLACES[] = {
    {92, 66, 0.74}, {109, 65, 0.74}, {126, 66, 0.74}, {143, 65, 0.74}, {177, 66, 0.74}, {194, 65, 0.74}, {211, 66, 0.74}, {228, 65, 0.74},
    {66, 77, 0.88}, {254, 77, 0.88}, {48, 93, 1.05}, {273, 94, 1.05}, {31, 111, 1.22}, {290, 112, 1.22}, {13, 131, 1.4}, {307, 132, 1.4}};
  int i = 0;
  for (auto& p : PLACES) {
    Pose pose;
    pose.facing = p.x < 160 ? 1 : -1;
    // During the race a few cheer at a time. At the end, the winner's side goes wild.
    pose.cheering = s.winner >= 0 ? s.cheering && (p.x >= 160) == s.winner : s.racing && scatter(s.frame / 14 * 31 + i) % 4 == 0;
    double jump = pose.cheering ? std::abs(std::sin(s.frame * 0.25 + i)) * 2.5 : 0;
    draw_person(canvas, {(double)p.x, p.y - jump}, p.size, LOOKS[2 + i * 5 % 6], pose);
    i++;
  }
}

static void draw_runners(Canvas& canvas, const Scene& s) {
  for (int who : {0, 1}) {
    Furrow now = furrow(s.done[who]);
    double line = (now.line + 0.6) / LINES;
    Spot feet = who ? on_field(who, line, now.along) : on_field(who, now.along, line);
    Pose pose;
    pose.facing = who ? -1 : now.line % 2 ? -1 : 1;
    pose.stride = s.done[who] * LINES * 3;  // their legs only move when they really get somewhere
    pose.running = s.racing;
    pose.cheering = s.cheering && s.winner == who;
    draw_person(canvas, feet, 0.8 + 0.4 * (feet.y - TOP) / (BOTTOM - TOP), LOOKS[who], pose);
  }
}

void draw_scene(Canvas& canvas, const Scene& s) {
  draw_sky_and_bay(canvas, s);
  draw_meadow(canvas);
  draw_field(canvas, s);
  draw_crew(canvas, s);
  draw_runners(canvas, s);
  if (s.countdown) {
    std::string number = std::to_string(s.countdown);
    for (int edge : {2, 0}) canvas.text(148 + edge, 78 + edge, number, edge ? DARK : 0xffe9b0, 5);
  }
}
