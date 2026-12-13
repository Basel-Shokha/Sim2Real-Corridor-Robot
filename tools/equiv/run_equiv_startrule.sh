#!/bin/sh
# Sim vs firmware/loaded_on_robot with the START RULE ON (BlindStart.hpp; docs/results/startrule): PID gap_aware, LineFit,
# LF-Hough and LF-RANSAC blind_start (+ their min_fit_spread_m), NN-LineFit blind_start, at the startrule setup (36 ms tick, track 118 mm,
# tools/exp/startrule.py SETUP). Models: the installed ones if they have the rule, else the rule-only test models
# (current gains + rule, docs/results/startrule/models_rule_only). Usage (repo root): sh tools/equiv/run_equiv_startrule.sh
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
FW="$ROOT/firmware/loaded_on_robot"
RO="$ROOT/docs/results/startrule/models_rule_only"
pick() { grep -qE "^(blind_start|gap_aware) 1" "$1" && echo "$1" || echo "$2"; }
rc=0
for spec in "PID:CTRL_PID::$(pick "$ROOT/PID/best_pid_model_constspeed.txt" "$RO/PID.txt")" \
            "LineFit:CTRL_LINEFIT::$(pick "$ROOT/LineFit/best_linefit_model_constspeed.txt" "$RO/LineFit.txt")" \
            "LineFitHough:CTRL_LINEFIT:-DLF_HOUGH=1:$(pick "$ROOT/LineFitHough/best_linefit_model_constspeed.txt" "$RO/LineFit-Hough.txt")" \
            "LineFit:CTRL_LINEFIT::$(pick "$ROOT/LineFit/best_linefit_model_ransac_constspeed.txt" "$RO/LineFit-RANSAC.txt")" \
            "NNMap:CTRL_NNLF:-DNNLF=1:$(pick "$ROOT/docs/results/nnmap_models/nnlf.txt" "$RO/NN-LineFit.txt")"; do
  d=${spec%%:*}; r=${spec#*:}; def=${r%%:*}; r=${r#*:}; extra=${r%%:*}; model=${r#*:}
  W=$(mktemp -d)
  mkdir "$W/src" && cp "$ROOT/$d"/*.hpp "$W/src/"
  for f in nnmap.h steer_smooth.h emergency.h wheel_pid.h; do sed -i "s|\.\./firmware/shared_with_simulator/$f|$FW/$f|g" "$W"/src/*.hpp; done
  sed -i "s|#include \"\.\./firmware/shared_with_simulator/|#include \"$ROOT/firmware/shared_with_simulator/|g" "$W"/src/*.hpp
  ${CXX:-g++} -std=c++17 -O2 $extra -D$def -DFW_CONSTSPEED -I"$W/src" -I"$FW" "$ROOT/tools/equiv/equiv_test.cpp" -o "$W/equiv"
  D=$(cd "$ROOT/tools/exp" && python3 -c "import startrule as R, tune; print(tune.workdir('$d', 'equiv_sr_$def', R.SETUP, R.fix_track(open('$model').read())))" | tail -1)
  echo "[$d $def, $(basename "$model")]"
  (cd "$D" && "$W/equiv" | grep -v "^Warning") || rc=1
  rm -rf "$W"
done
exit $rc
