#!/bin/sh
# fetch.sh NOTEBOOK - download a finished v2 Kaggle run (launch.sh) and copy the files it ADDED under v2/results and
# v2/models into this checkout (files that already exist here are left alone). Then commit them yourself.
set -e
nb=$1
[ -n "$KAGGLE_USERNAME" ] || { echo "set KAGGLE_USERNAME"; exit 1; }
here=$(cd "$(dirname "$0")" && pwd); root=$(git -C "$here" rev-parse --show-toplevel)
K="python3 $here/kaggle_cli.py"
$K kernels status "$KAGGLE_USERNAME/$nb" | tee /dev/stderr | grep -qi complete || { echo "$nb has not finished (or failed)"; exit 1; }
work=$(mktemp -d)
$K kernels output "$KAGGLE_USERNAME/$nb" -p "$work" >/dev/null
mkdir -p "$work/x" && tar -xzf "$work/results/exp.tar.gz" -C "$work/x"
n=0
for f in $(cd "$work/x" && find v2 -type f); do
  if [ ! -e "$root/$f" ]; then mkdir -p "$root/$(dirname "$f")"; cp "$work/x/$f" "$root/$f"; n=$((n + 1)); fi
done
mkdir -p "$root/v2/results/kaggle_logs" && cp "$work/results/exp.log" "$root/v2/results/kaggle_logs/$nb.log"
echo "$nb: $n new files + v2/results/kaggle_logs/$nb.log"
