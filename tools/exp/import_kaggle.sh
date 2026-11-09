#!/bin/sh
# import_kaggle.sh NOTEBOOK [LABEL] - copy the result files a Kaggle experiment run ADDED (kaggle-results-NOTEBOOK, made by
# kaggle-fetch.yml) into the current branch (new files only) and commit them with the notebook and run id. Files the run only carried
# over from an older snapshot (they differ because this branch moved on) are left alone.
set -e
nb=$1; label=${2:-$1}
git fetch -q origin "kaggle-results-$nb"
base=$(git rev-parse FETCH_HEAD~1)
files=$(git diff --name-only --diff-filter=A "$base" FETCH_HEAD -- docs/results tracks)
[ -n "$files" ] || { echo "$nb: nothing new"; exit 0; }
for f in $files; do mkdir -p "$(dirname "$f")"; git show "FETCH_HEAD:$f" > "$f"; git add "$f"; done
git commit -q -m "$label: results of Kaggle $(git log -1 --format=%s FETCH_HEAD | sed 's/^Kaggle experiment //')

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_01GWDvjyEeUW69SU6gAHLWwQ"
echo "$nb: imported $(echo "$files" | wc -l) files"
