#!/bin/sh
# launch.sh NOTEBOOK "COMMAND" [cpu|gpu] - start a v2 run on Kaggle: the same steps as .github/workflows/kaggle-train.yml
# (experiment mode), run by hand. Needs KAGGLE_USERNAME and Kaggle API credentials (see kaggle_cli.py).
#   1. the code = git archive HEAD v2 (committed v2/ only) -> private dataset src-NOTEBOOK (new version if it exists),
#      waits until Kaggle says "ready";
#   2. the notebook = train_kernel.py with COMMAND filled in (run from the repository root on Kaggle), CPU session
#      (gpu = a GPU session running the same CPU code: one more parallel slot, as the workflow's machine=gpu);
#   3. kaggle kernels push. Results: v2/scripts/kaggle/fetch.sh NOTEBOOK once it is complete.
# Example: sh v2/scripts/kaggle/launch.sh str-v2-pid "cd v2 && python3 scripts/v2_train.py PID --coarse 4 --gens 60"
set -e
nb=$1; cmd=$2; machine=${3:-cpu}
[ -n "$KAGGLE_USERNAME" ] || { echo "set KAGGLE_USERNAME"; exit 1; }
here=$(cd "$(dirname "$0")" && pwd); root=$(git -C "$here" rev-parse --show-toplevel)
K="python3 $here/kaggle_cli.py"
work=$(mktemp -d); mkdir -p "$work/ds" "$work/kernel"
git -C "$root" archive --format=tar.gz -o "$work/ds/repo.tar.gz" HEAD v2
ds="src-$nb"
printf '{"title":"%s","id":"%s/%s","licenses":[{"name":"other"}]}' "$ds" "$KAGGLE_USERNAME" "$ds" > "$work/ds/dataset-metadata.json"
if $K datasets status "$KAGGLE_USERNAME/$ds" >/dev/null 2>&1; then
  $K datasets version -p "$work/ds" -m "code $(git -C "$root" rev-parse --short HEAD)"
else
  $K datasets create -p "$work/ds"
fi
sleep 20  # the status of the previous version still reads "ready" right after the upload
ok=0; for i in $(seq 1 60); do s=$($K datasets status "$KAGGLE_USERNAME/$ds" 2>/dev/null || true); echo "dataset: $s"; [ "$s" = "ready" ] && { ok=1; break; }; sleep 10; done
[ $ok = 1 ] || { echo "the code dataset is not ready after 10 min"; exit 1; }
sleep 30
cp "$here/train_kernel.py" "$here/kernel-metadata.json" "$work/kernel/"
b64=$(printf '%s' "$cmd" | base64 -w0)
sed -i "s#__CMD_B64__#${b64}#; s/__HOURS__/0/; s/__ONLY__//; s/__STOP__/0/g" "$work/kernel/train_kernel.py"
sed -i "s/__KAGGLE_USER__/${KAGGLE_USERNAME}/; s/str-robot-training/${nb}/; s/STR robot training/${nb}/; s#\"dataset_sources\": \[\]#\"dataset_sources\": [\"$KAGGLE_USERNAME/$ds\"]#" "$work/kernel/kernel-metadata.json"
[ "$machine" = gpu ] && sed -i 's/"enable_gpu": false/"enable_gpu": true/' "$work/kernel/kernel-metadata.json"
$K kernels push -p "$work/kernel" 2>&1 | tee "$work/push.txt"
if grep -qi "error" "$work/push.txt"; then echo "Kaggle did not start the notebook"; exit 1; fi
echo "started $nb: $cmd"
