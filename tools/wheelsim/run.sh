#!/bin/sh
# Builds tools/wheelsim and runs it inside NN/ (it reads NN/sim_config.txt and NN/error_params.txt, which are
# identical to PID/ and LineFit/ for everything the inner loop uses).
# Usage (repository root): sh tools/wheelsim/run.sh tune [--step 0.2] [--write]
#                          sh tools/wheelsim/run.sh synth OUTDIR [--true kL kR sL sR tauL tauR]
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BIN="${TMPDIR:-/tmp}/wheelsim_$$"
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -I"$ROOT/NN" "$ROOT/tools/wheelsim/wheelsim.cpp" -o "$BIN"
case "$2" in /*) ;; *) [ "$1" = synth ] && set -- "$1" "$(pwd)/$2" $(echo "$@" | cut -d' ' -f3-) ;; esac
cd "$ROOT/NN"
"$BIN" "$@" | grep -v '^Warning'
rm -f "$BIN"
