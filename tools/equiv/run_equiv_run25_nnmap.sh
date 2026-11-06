#!/bin/sh
# Sim vs firmware equivalence for firmware/robot_fw_run25_nnmap in MODE MAP, at that firmware's clocks (68 ms tick,
# smoothing 0.03 per tick: tools/nnmap_run25.py OVERRIDES) with NNMap/best_nnmap_model_run25.txt. The simulator is
# built against the firmware folder's OWN copies of the shared headers (nnmap.h, steer_smooth.h, emergency.h,
# wheel_pid.h), so the test checks exactly the files that get flashed.
# Usage (repo root): sh tools/equiv/run_equiv_run25_nnmap.sh
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
FW="$ROOT/firmware/robot_fw_run25_nnmap"
W=$(mktemp -d)
for f in nnmap.h steer_smooth.h emergency.h wheel_pid.h; do cmp -s "$ROOT/firmware/robot_fw/$f" "$FW/$f" || { echo "FAIL: $f differs from firmware/robot_fw/$f"; exit 1; }; done
mkdir "$W/src" && cp "$ROOT"/NNMap/*.hpp "$W/src/"
for f in nnmap.h steer_smooth.h emergency.h wheel_pid.h; do  # the shared files: the firmware folder's own copies
  sed -i "s|\.\./firmware/robot_fw/$f|$FW/$f|g" "$W"/src/*.hpp
done
sed -i "s|#include \"\.\./firmware/robot_fw/|#include \"$ROOT/firmware/robot_fw/|g" "$W"/src/*.hpp  # sim-only headers (reflex.h)
${CXX:-g++} -std=c++17 -O2 -DCTRL_NNMAP -I"$W/src" -I"$FW" "$ROOT/tools/equiv/equiv_test.cpp" -o "$W/equiv"
D=$(cd "$ROOT" && python3 -c "import sys; sys.path.insert(0, 'tools'); import nnmap_run25 as r; print(r.workdir('r25_equiv', 'NNMap/best_nnmap_model_run25.txt'))")
cd "$D" && "$W/equiv" | grep -v "^Warning"; rc=$?
rm -rf "$W"; exit $rc
