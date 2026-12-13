#!/bin/sh
# Builds and runs the sim-vs-firmware equivalence test for all four controllers.
# Usage (from the repository root): sh tools/equiv/run_equiv.sh
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
rc=0
for pair in NN:CTRL_NN PID:CTRL_PID LineFit:CTRL_LINEFIT NNMap:CTRL_NNMAP; do
  d=${pair%%:*}; def=${pair##*:}
  cd "$ROOT/$d"
  ${CXX:-g++} -std=c++17 -O2 -Wall -D$def -I. -I"$ROOT/firmware/shared_with_simulator" "$ROOT/tools/equiv/equiv_test.cpp" -o equiv_test.out
  ./equiv_test.out | grep -v "^Warning" || rc=1
  if [ "$d" = LineFit ]; then  # also the window in metres and the PID fallback
    echo "[LineFit with --lf-window-m 0.45 --lf-fallback]"
    ./equiv_test.out --lf-window-m 0.45 --lf-fallback | grep -v "^Warning" || rc=1
  fi
  rm -f equiv_test.out
done
exit $rc
