#!/usr/bin/env bash
# The fair comparison: both brains benchmarked under the SAME sensor model.
# One CSV row per (seed, trained_under, tested_under). Run from the repo root.
set -u
export PATH="/c/Users/AsusExpert/AppData/Local/Microsoft/WinGet/Packages/BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe/mingw64/bin:$PATH"
SEEDS=${SEEDS:-"0 1 2 3 4 5 6 7"}
TRIALS=${TRIALS:-50}

echo "seed,trained_under,tested_under,trials,crashes,crash_rate_pct,finishes,completion_rate_pct,mean_finish_time_s"
for s in $SEEDS; do
  for v in min sig; do
    M="experiments/models/${v}_seed${s}.txt"
    [ -s "$M" ] || { echo "# missing $M" >&2; continue; }
    for tested in 1 0; do
      [ "$tested" = "1" ] && TN=signal || TN=min
      row=$(./tof_experiment.exe eval --model "$M" --signal-model "$tested" --rays 3 --trials "$TRIALS")
      echo "${s},${v},${TN},${row}"
    done
  done
done
