#pragma once
#include "../race.h"
#include "canvas.h"
#include "scene.h"

// The whole app except the window: the button, the race and how to draw them
class App {
 public:
  explicit App(Nanos (*clock)(), int side = 5000) : race(clock, side) {}

  void press();                // start a race, or stop the one that's running
  void type(char letter) { if (letter == ' ') press(); }
  void click(int x, int y);    // in canvas pixels
  bool tick();                 // one frame: read some numbers, then move the picture. True if it needs drawing again.
  bool moving() const;         // is there anything left to do? If not, the window can stop its timer to save power.
  void draw(Canvas& canvas) const;

  bool still = false;          // less movement, for people who ask their Mac for that
  Race race;
  Scene scene;

 private:
  static const int CHEER_FRAMES = 10 * Race::FPS;  // ten seconds
  int cheer_left = 0;
  Race::Stage drawn = Race::WAITING;    // the stage the picture last showed
};

// "ROWS WIN" and "9.9 TIMES FASTER", or an empty string before there's a result
std::string headline(const Race& race);
std::string margin(const Race& race);

// The three results for one runner, from top to bottom: how much was read, the time for each number, and how much is done
std::string figure(const Race& race, Race::Runner who, int line);
