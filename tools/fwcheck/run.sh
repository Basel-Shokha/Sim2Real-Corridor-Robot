#!/bin/sh
# Type-checks firmware/robot_fw/robot_fw.ino on a PC against minimal stand-in Arduino/ESP32 headers (stubs/).
# It cannot replace the Arduino IDE build (library versions), but catches C++ mistakes before flashing.
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
# Usage: sh tools/fwcheck/run.sh [firmware folder name, default robot_fw]
FW=${1:-robot_fw}
cd "$ROOT/firmware/$FW" && ${CXX:-g++} -std=gnu++17 -fsyntax-only -Wall -Wextra -I"$ROOT/tools/fwcheck/stubs" -x c++ "$FW.ino" 2>&1 \
  | grep -E "error|warning" | grep -v -E "fwcheck/stubs.*warning" && exit 1   # errors count even when reported inside a stub (e.g. a PI macro clash)
echo "$FW.ino: OK (syntax / types)"
