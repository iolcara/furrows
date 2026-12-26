#!/bin/bash
# Tests the race and the app, then builds Furrows.app next to this file. Run: ./build.sh && open Furrows.app
set -e
cd "$(dirname "$0")"
parts="../race.cpp canvas.cpp scene.cpp app.cpp"
flags="-std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter"

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT  # clean up, even if something fails
c++ $flags ../race.cpp ../test.cpp -o "$work/race_test"
"$work/race_test"
c++ $flags $parts test_app.cpp -o "$work/app_test"
"$work/app_test"

# Build it out of sight, so a failed build never leaves half an app behind
new="$work/Furrows.app/Contents"
mkdir -p "$new/MacOS" "$new/Resources"
c++ $flags -fobjc-arc $parts main.mm -framework Cocoa -o "$new/MacOS/Furrows"
cp Info.plist "$new/"
cp Furrows.icns "$new/Resources/"
rm -rf Furrows.app
mv "$work/Furrows.app" .
echo "Built Furrows.app"
