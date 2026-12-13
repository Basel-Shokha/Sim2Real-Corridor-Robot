#!/bin/sh
# Sim vs firmware equivalence for firmware/loaded_on_robot: PID and LineFit in the CONSTANT-SPEED mode with
# the constant-speed models (PID/best_pid_model_constspeed.txt, LineFit/best_linefit_model_constspeed.txt), and the
# as-designed mode (speed_mode 0) with the committed models, at the simulator's 25 ms tick (the tick the models were
# trained at). As run_equiv_run25_nnmap.sh, the simulator is built against the firmware folder's OWN copies of the
# shared headers. Also the firmware's Hough wall finder (MODE LFH) against LineFitHough (hough_equiv.cpp).
# Usage (repo root): sh tools/equiv/run_equiv_run25_constspeed.sh
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
FW="$ROOT/firmware/loaded_on_robot"
for f in steer_smooth.h emergency.h wheel_pid.h; do cmp -s "$ROOT/firmware/shared_with_simulator/$f" "$FW/$f" || { echo "FAIL: $f differs from firmware/shared_with_simulator/$f"; exit 1; }; done
rc=0
for pair in PID:CTRL_PID:best_pid_model LineFit:CTRL_LINEFIT:best_linefit_model; do
  d=${pair%%:*}; rest=${pair#*:}; def=${rest%%:*}; model=${rest#*:}
  W=$(mktemp -d)
  mkdir "$W/src" && cp "$ROOT/$d"/*.hpp "$W/src/"
  for f in steer_smooth.h emergency.h wheel_pid.h; do sed -i "s|\.\./firmware/shared_with_simulator/$f|$FW/$f|g" "$W"/src/*.hpp; done
  sed -i "s|#include \"\.\./firmware/shared_with_simulator/|#include \"$ROOT/firmware/shared_with_simulator/|g" "$W"/src/*.hpp
  ${CXX:-g++} -std=c++17 -O2 -D$def -DFW_CONSTSPEED -I"$W/src" -I"$FW" "$ROOT/tools/equiv/equiv_test.cpp" -o "$W/equiv"
  for variant in constspeed asdesigned; do
    mkdir "$W/$variant" && cp "$ROOT/$d"/*.txt "$W/$variant/" && ln -s "$ROOT/tracks" "$W/$variant/tracks"
    [ $variant = constspeed ] && cp "$ROOT/$d/${model}_constspeed.txt" "$W/$variant/$model.txt"
    echo "[$d, $variant]"
    (cd "$W/$variant" && "$W/equiv" | grep -v "^Warning") || rc=1
  done
  rm -rf "$W"
done
echo "[NNMap, 36 ms tick]"  # MODE MAP with NNMap/best_nnmap_model.txt at its training clocks (tools/exp/nnmap_36ms.py T36)
for f in nnmap.h; do cmp -s "$ROOT/firmware/shared_with_simulator/$f" "$FW/$f" || { echo "FAIL: $f differs from firmware/shared_with_simulator/$f"; exit 1; }; done
W=$(mktemp -d)
mkdir "$W/src" && cp "$ROOT"/NNMap/*.hpp "$W/src/"
for f in nnmap.h steer_smooth.h emergency.h wheel_pid.h; do sed -i "s|\.\./firmware/shared_with_simulator/$f|$FW/$f|g" "$W"/src/*.hpp; done
sed -i "s|#include \"\.\./firmware/shared_with_simulator/|#include \"$ROOT/firmware/shared_with_simulator/|g" "$W"/src/*.hpp
${CXX:-g++} -std=c++17 -O2 -DCTRL_NNMAP -DFW_CONSTSPEED -I"$W/src" -I"$FW" "$ROOT/tools/equiv/equiv_test.cpp" -o "$W/equiv"
D=$(cd "$ROOT/tools/exp" && python3 -c "import common, tune, nnmap_36ms as M; print(tune.workdir('NNMap', 'cs_equiv_36', M.T36, open('$ROOT/NNMap/best_nnmap_model.txt').read()))" | tail -1)
(cd "$D" && "$W/equiv" | grep -v "^Warning") || rc=1
rm -rf "$W"
echo "[LineFit-RANSAC, 36 ms tick]"  # MODE LF-RANSAC with LineFit/best_linefit_model_ransac_constspeed.txt (retrained at 36 ms)
W=$(mktemp -d)
mkdir "$W/src" && cp "$ROOT"/LineFit/*.hpp "$W/src/"
for f in steer_smooth.h emergency.h wheel_pid.h; do sed -i "s|\.\./firmware/shared_with_simulator/$f|$FW/$f|g" "$W"/src/*.hpp; done
sed -i "s|#include \"\.\./firmware/shared_with_simulator/|#include \"$ROOT/firmware/shared_with_simulator/|g" "$W"/src/*.hpp
${CXX:-g++} -std=c++17 -O2 -DCTRL_LINEFIT -DFW_CONSTSPEED -I"$W/src" -I"$FW" "$ROOT/tools/equiv/equiv_test.cpp" -o "$W/equiv"
D=$(cd "$ROOT/tools/exp" && python3 -c "import common, tune, nnmap_36ms as M; print(tune.workdir('LineFit', 'cs_equiv_ransac36', M.T36, open('$ROOT/LineFit/best_linefit_model_ransac_constspeed.txt').read()))" | tail -1)
(cd "$D" && "$W/equiv" | grep -v "^Warning") || rc=1
rm -rf "$W"
echo "[NN-LineFit, 36 ms tick]"  # MODE NN-LineFit with docs/results/nnmap_models/nnlf.txt (NNMap built with -DNNLF=1)
W=$(mktemp -d)
mkdir "$W/src" && cp "$ROOT"/NNMap/*.hpp "$W/src/"
for f in nnmap.h steer_smooth.h emergency.h wheel_pid.h; do sed -i "s|\.\./firmware/shared_with_simulator/$f|$FW/$f|g" "$W"/src/*.hpp; done
sed -i "s|#include \"\.\./firmware/shared_with_simulator/|#include \"$ROOT/firmware/shared_with_simulator/|g" "$W"/src/*.hpp
${CXX:-g++} -std=c++17 -O2 -DNNLF=1 -DCTRL_NNLF -DFW_CONSTSPEED -I"$W/src" -I"$FW" "$ROOT/tools/equiv/equiv_test.cpp" -o "$W/equiv"
D=$(cd "$ROOT/tools/exp" && python3 -c "import common, tune, nnmap_36ms as M; print(tune.workdir('NNMap', 'cs_equiv_nnlf36', M.T36, open('$ROOT/docs/results/nnmap_models/nnlf.txt').read()))" | tail -1)
(cd "$D" && "$W/equiv" | grep -v "^Warning") || rc=1
rm -rf "$W"
echo "[Hough wall finder]"
${CXX:-g++} -std=c++17 -O2 -I"$ROOT/LineFitHough" -I"$FW" -I"$ROOT/tools/fwcheck/stubs" "$ROOT/tools/equiv/hough_equiv.cpp" -o /tmp/hough_equiv_cs && /tmp/hough_equiv_cs || rc=1
exit $rc
