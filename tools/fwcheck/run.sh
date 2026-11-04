#!/bin/sh
# Type-checks firmware/robot_fw/robot_fw.ino on a PC against minimal stand-in Arduino/ESP32 headers (stubs/).
# It cannot replace the Arduino IDE build (library versions), but catches C++ mistakes before flashing.
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT/firmware/robot_fw" && ${CXX:-g++} -std=gnu++17 -fsyntax-only -Wall -Wextra -I"$ROOT/tools/fwcheck/stubs" -x c++ robot_fw.ino 2>&1 \
  | grep -v "fwcheck/stubs" | grep -E "error|warning" && exit 1
echo "robot_fw.ino: OK (syntax / types)"
