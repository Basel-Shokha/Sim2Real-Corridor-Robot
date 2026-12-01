# train_kernel.py - runs ON KAGGLE (a CPU "script" notebook). v2 copy: started by v2/scripts/kaggle/launch.sh (the same
# steps as .github/workflows/kaggle-train.yml), always in experiment mode: the code is the v2/ folder only (dataset
# src-<notebook> = git archive HEAD v2), the command runs from the repository root, and v2/results + v2/models come back
# in the notebook output (v2/scripts/kaggle/fetch.sh copies the new files into v2/).
#
# v1 description:
#
# Clones the repository, trains with tools/train.py loop for TRAIN_HOURS hours (each controller resumed from the
# committed model, a result kept only if its crash rate improved), and pushes every improvement to the branch
# kaggle-results (never to main). Merge or cherry-pick from that branch yourself.
#
# Kaggle setup (once): Add-ons -> Secrets -> GH_TOKEN = a GitHub fine-grained token with "Contents: read and write"
# on this repository; attach it to this notebook. Internet must be on (needs a phone-verified Kaggle account).
import os
import subprocess
import sys

REPO = "Basel-Shokha/Simulation-To-Real-Life"
HOURS = "__HOURS__"          # filled in by the workflow
ONLY = "__ONLY__"            # controllers, e.g. PID,LineFit
STOP = "__STOP__"            # stop once crash % at 1x is below this (0 = run all hours)
BRANCH = "kaggle-results"


SECRET = None  # set below; never printed


def sh(cmd, check=True, **kw):
    text = cmd if isinstance(cmd, str) else " ".join(cmd)
    if SECRET:
        text = text.replace(SECRET, "***")  # the token is part of the clone URL: never put it in the log
    print("+", text, flush=True)
    return subprocess.run(cmd, shell=isinstance(cmd, str), check=check, **kw)


try:
    from kaggle_secrets import UserSecretsClient
    token = UserSecretsClient().get_secret("GH_TOKEN")
except Exception as e:  # no secret attached: train anyway, but results stay in this notebook's output only
    print("GH_TOKEN secret not available, results will NOT be pushed:", e)
    token = None

SECRET = token
url = f"https://x-access-token:{token}@github.com/{REPO}.git" if token else f"https://github.com/{REPO}.git"
# The workflow uploads the code as the private dataset str-robot-src (no GitHub token needed to read it).
import glob
src = glob.glob("/kaggle/input/*/repo.tar.gz") + glob.glob("/kaggle/input/**/repo.tar.gz", recursive=True)
# Kaggle may also unpack the archive itself: then the code is a folder holding tools/train.py.
tree = [os.path.dirname(os.path.dirname(os.path.dirname(t))) for t in glob.glob("/kaggle/input/**/v2/scripts/v2_train.py", recursive=True)]
sh("find /kaggle/input -maxdepth 3 | head -20", check=False)
if not src and tree:
    import shutil
    shutil.copytree(tree[0], "repo")
    os.chdir("repo")
    sh("git init -q && git add -A && git -c user.name=kaggle -c user.email=kaggle@users.noreply.github.com commit -qm 'code from the dataset'", check=False)
    if token:
        sh(["git", "remote", "add", "origin", url], check=False)
elif not src and not token:
    sys.exit("The code dataset str-robot-src is not attached / not ready, and there is no GH_TOKEN to clone the private "
             "repository. Start the run again from the workflow (it waits for the dataset now).")
elif src:
    os.makedirs("repo", exist_ok=True)
    sh(["tar", "-xzf", src[0], "-C", "repo"])
    os.chdir("repo")
    sh("git init -q && git add -A && git -c user.name=kaggle -c user.email=kaggle@users.noreply.github.com commit -qm 'code from the dataset'", check=False)
    if token:
        sh(["git", "remote", "add", "origin", url], check=False)
else:
    sh(["git", "clone", "--depth", "50", url, "repo"])
    os.chdir("repo")
sh("nproc; g++ --version | head -1; python3 --version", check=False)
import base64
EXP = base64.b64decode("__CMD_B64__".replace("__CMD" + "_B64__", "")).decode()  # filled in by the workflow (cmd input)
if EXP:
    # Experiment mode (Nov 2026): run the command, return docs/results (+ the log) in the notebook output; the fetch
    # workflow commits them to kaggle-results-<notebook>. Nothing is pushed from here.
    sh("pip install --quiet matplotlib numpy", check=False)
    r = sh(["bash", "-c", EXP + " 2>&1 | tee /kaggle/working/exp.log"], check=False)
    sh("mkdir -p /kaggle/working/results && tar -czf /kaggle/working/results/exp.tar.gz v2/results v2/models && "
       "cp /kaggle/working/exp.log /kaggle/working/results/", check=False)
    sys.exit(0)
sh("git config user.name 'Kaggle training' && git config user.email 'kaggle-training@users.noreply.github.com'")
# Continue on kaggle-results if it exists (previous runs), else start it from main.
if sh(f"git ls-remote --exit-code --heads origin {BRANCH}", check=False).returncode == 0:
    sh(f"git fetch -q origin {BRANCH} && git checkout -q -B {BRANCH} origin/{BRANCH} && git merge -q --no-edit origin/main", check=False)
else:
    sh(f"git checkout -q -b {BRANCH}")
if token:
    sh(f"git push -q -u origin {BRANCH}", check=False)
sh("nproc; g++ --version | head -1; python3 --version", check=False)
cmd = [sys.executable, "tools/train.py", "loop", "--hours", HOURS, "--only", ONLY, "--stop-below", "__STOP__"]
if token:
    cmd.append("--git")
sh(cmd, check=False)
sh([sys.executable, "tools/train.py", "bench", "all", "--trials", "30"], check=False)
sh([sys.executable, "tools/train.py", "export"], check=False)
if token:
    sh("git add -A PID LineFit NN NNMap docs/results firmware/robot_fw/model_defaults.h firmware/robot_fw/nnmap_model.h && "
       "git commit -qm 'Kaggle run: benchmark + firmware export' && git push -q", check=False)
# Copy the results into the notebook output too (downloadable from Kaggle even without the token).
sh("mkdir -p /kaggle/working/results && cp -r docs/results/narrow PID/best_pid_model.txt LineFit/best_linefit_model.txt "
   "NN/best_robot_model.txt /kaggle/working/results/", check=False)
sh("cp NNMap/best_nnmap_model.txt /kaggle/working/results/ 2>/dev/null", check=False)
