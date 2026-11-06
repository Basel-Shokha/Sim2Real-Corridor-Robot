#!/bin/sh
# Replays real robot run logs through a firmware folder's logic (see replay_fw.cpp).
# Usage (repo root): sh tools/fwreplay/run.sh robot_fw_run25_nnmap LOG.csv [LOG2.csv ...]
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
FW="$ROOT/firmware/$1"; shift
W=$(mktemp -d)
python3 - "$FW/$(basename "$FW").ino" "$W/apply.inc" <<'P'
import sys
s = open(sys.argv[1]).read(); a = s.index("static void applyParams() {"); i = s.index("{", a); depth = 0
for j in range(i, len(s)):
    depth += {"{": 1, "}": -1}.get(s[j], 0)
    if depth == 0: break
open(sys.argv[2], "w").write(s[a:j + 1] + "\n")
P
EXTRA=""; [ -f "$FW/nnmap_model.h" ] && EXTRA="-DHAVE_NNMAP"
${CXX:-g++} -std=c++17 -O2 $EXTRA -I"$FW" -I"$W" "$ROOT/tools/fwreplay/replay_fw.cpp" -o "$W/replay"
"$W/replay" "$@"; rc=$?
rm -rf "$W"; exit $rc
