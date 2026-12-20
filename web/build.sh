#!/bin/bash
# Builds the browser version into build/web. Needs Emscripten (brew install emscripten)
# and the SparkFun Micro OLED library; set OLED to its src folder if it isn't in the
# usual Arduino place.
set -e
cd "$(dirname "$0")/.."
OLED="${OLED:-$HOME/Documents/Arduino/libraries/SparkFun_Micro_OLED_Breakout/src}"
mkdir -p build/web
em++ -O2 -DARDUINO=10819 -std=c++17 -sASYNCIFY -sENVIRONMENT=web \
  -Iweb/shim -I. -I"$OLED" \
  web/shim/sketch.cpp Wapuu.cpp SimpleTimer.cpp web/shim/arduino.cpp "$OLED/SFE_MicroOLED.cpp" \
  -o build/web/wapuugotchi.js
cp web/index.html build/web/
echo "Built build/web. Try: python3 -m http.server -d build/web"
