# Furrows

A small pixel-art race for the Mac, written in C++. It shows why the order you read memory in matters.

To win the Golden Fleece, Jason had to plow a field. Here his crew makes a race of it. Two runners go over the same field of 25 million numbers again and again, adding them up as they go. One goes **row by row**, the other **column by column**. Once over the field gives the same total either way, but one of them usually gets through it many times faster.

![Two runners plowing halves of a square field while a crew cheers. Rows have finished, and columns have barely started.](screenshot.png)

**The race is real.** In every frame, each runner gets the same amount of time to read real numbers from memory. They move exactly as far as they've read, so the winner is whoever read more in the same time.

## Why one way is faster

Memory is one long line, so a square of numbers is stored one row after another. The chip fetches memory in small blocks of neighbors, called **cache lines**, and keeps them in its fastest memory, the **cache**.

- **Rows** uses every number in a block before moving on. With neighbors side by side, the chip can also add several at once.
- **Columns** uses one number from a block, then jumps 5,000 ahead to a different one. By the time it comes back for the neighbors, they've been pushed out of the fastest part of the cache, which is tiny. So it fetches them again, and spends much of its time waiting.

In the code, the only difference between the runners is how far they step each time.

## Build it

You need Apple's command line tools (`xcode-select --install`). Nothing else to download. Tested on an M2 Mac with macOS 27.3.1.

    cd app
    ./build.sh && open Furrows.app

The script runs all the tests first, and cleans up after itself.

## Use it

Press **Space** or click the button to start, stop or race again. The countdown is also a warm-up, which sets the length of the race so it takes a few seconds on any computer.

| Result | Meaning |
|---|---|
| READ | How many numbers were read, in millions. The same ones count again on each time over the field. |
| EACH | The average time for one number, in nanoseconds (billionths of a second) |
| DONE | How much of the field is plowed, in percent |

Your numbers will differ from ours, and a little from race to race. If your Mac is set to **Reduce motion** when you open Furrows, the runners move one whole row or column at a time.

Furrows draws 15 pictures a second, like an old video game. When nothing is moving, it stops drawing to save power. The crew settles down about ten seconds after a race.

## How it's laid out

| File | Job |
|---|---|
| `race.cpp` | The race. It reads the memory and times it, and never draws anything. |
| `test.cpp` | Checks the race |
| `fake_clock.h` | A pretend clock, so tests can make either runner slow |
| `app/canvas.cpp` | Pixels, shapes and letters |
| `app/scene.cpp` | The field, the place and the people. One function draws everyone, and a table says how they differ. |
| `app/app.cpp` | The button and the results |
| `app/main.mm` | The Mac window and its clock |
| `app/test_app.cpp` | Checks the app without opening a window |

## Privacy

Furrows runs only on your computer. It has no internet code, saves nothing itself, and quits when you close its window. macOS may keep a small graphics cache for it, as it does for other apps.

## Limits

- It uses about 100 MB of memory during a race, and gives it back at the end.
- Each square of grass stands for many real rows or columns, so the runners' path is a picture of progress, not a map of every step.
- Other busy apps can slow either runner.
- VoiceOver can't read the screen.

A companion to [Thaw](https://github.com/iolcara/thaw) and [Knots](https://github.com/iolcara/knots). Built with help from Claude. MIT license.
