#pragma once
#include "canvas.h"

// What the picture should show. app.cpp decides this and scene.cpp draws it.
struct Scene {
  static const int HEIGHT = 136;  // the picture's height. The control panel is below it.
  double done[2] = {0, 0};        // how much of their half each runner has plowed, from 0 to 1. Rows first, then columns.
  bool racing = false;
  int winner = -1;                // 0 for rows, 1 for columns, -1 for nobody yet
  bool cheering = false;          // for the winner, until everyone settles down
  int countdown = 0;              // 3, 2, 1, or 0 for none
  int frame = 0;                  // counts up while things move, for the water, the clouds and the crowd
  static const int FRAMES = 2736000;  // it starts over about once a day, so it can never get too big
};

// Row or column number of the piece of field being plowed, and how far along it the runner is (0 to 1).
// They go back and forth, the way oxen plow, so odd lines are run backwards.
struct Furrow { int line; double along; };
Furrow furrow(double done);

void draw_scene(Canvas& canvas, const Scene& scene);
