#pragma once
#include <cstdint>
#include <string>
#include <vector>

// A small sheet of pixels. Everything in the app is drawn on this.
// x counts from the left and y counts down from the top.
using Color = uint32_t;  // 0xRRGGBB

struct Canvas {
  static const int W = 320, H = 200;
  std::vector<Color> pixels = std::vector<Color>(W * H);

  void dot(int x, int y, Color c) {
    if (x >= 0 && y >= 0 && x < W && y < H) pixels[y * W + x] = c;
  }
  void box(int x, int y, int w, int h, Color c);
  void oval(double x, double y, double across, double down, Color c);  // the middle, then half the width and height
  // A thick line with round ends that can get thinner along the way. Good for arms.
  void limb(double x0, double y0, double r0, double x1, double y1, double r1, Color c);
  // Capital letters, numbers, dots and colons
  void text(int x, int y, const std::string& words, Color c, int size = 1);
  static int text_width(const std::string& words, int size = 1) { return (int)words.size() * 6 * size - size; }
};
