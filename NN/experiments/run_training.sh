#!/usr/bin/env bash
# Paired training for the ToF sensor model comparison.
#
# For each seed: one brain trained under min(), one under the signal model. Same seed, same
# generation count, same everything else. Resumable -- a seed whose checkpoint already exists is
# skipped, so this can be re-run after an interruption.
#
# Run from the repo root: bash experiments/run_training.sh
set -u
export PATH="/c/Users/AsusExpert/AppData/Local/Microsoft/WinGet/Packages/BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe/mingw64/bin:$PATH"

GENS=${GENS:-300}
SEEDS=${SEEDS:-"0 1 2 3 4 5 6 7"}
mkdir -p experiments/models experiments/logs

for s in $SEEDS; do
  for v in min sig; do
    [ "$v" = "min" ] && SM=0 || SM=1
    OUT="experiments/models/${v}_seed${s}.txt"
    if [ -s "$OUT" ]; then echo "skip $v seed $s (exists)"; continue; fi
    echo "=== train $v seed $s ($GENS gens) ==="
    ./train.exe --seed "$s" --gens "$GENS" --resume none --signal-model "$SM" \
                --out "$OUT" --quiet > "experiments/logs/${v}_seed${s}.log" 2>&1
    tail -1 "experiments/logs/${v}_seed${s}.log"
  done
done
echo "ALL_TRAINING_DONE"
