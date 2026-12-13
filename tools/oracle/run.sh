#!/bin/sh
# Physical-feasibility check: an oracle that steers on the TRUE pose relative to the nominal centreline (no
# sensors) through the real wheel model. If it crashes, no sensor-based controller can do better.
# Usage (repo root): sh tools/oracle/run.sh [speed_mps] [noise_mult]
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
W=$(mktemp -d); mkdir -p "$W/o" "$W/firmware"; cp "$ROOT"/PID/*.hpp "$W/o/"; cp -r "$ROOT/firmware/shared_with_simulator" "$W/firmware/"
# The oracle drives through PidBrain::Control: add a pass-through hook to the scratch copy only.
python3 - "$W/o/PidController.hpp" <<'P'
import sys; p = sys.argv[1]; s = open(p).read()
s = s.replace("    void Control(const float dists[3], float dt, float& v_l, float& v_r) {",
              "    bool oracle = false; float oracle_l = 0, oracle_r = 0;\n    void Control(const float dists[3], float dt, float& v_l, float& v_r) {\n        if (oracle) { v_l = oracle_l; v_r = oracle_r; return; }", 1)
open(p, "w").write(s)
P
g++ -std=c++17 -O2 -I"$W/o" "$ROOT/tools/oracle/oracle.cpp" -o "$W/oracle"
cd "$ROOT/PID"
L=$(grep -E "^(train|heldout)_tracks" sim_config.txt | cut -d' ' -f2- | tr -d ' ' | paste -sd,)
"$W/oracle" "$L" "${1:-0.08}" "${2:-1}" | grep -v "^  "
rm -rf "$W"
