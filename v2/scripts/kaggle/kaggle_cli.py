#!/usr/bin/env python3
"""kaggle_cli.py - the Kaggle CLI, optionally against https://www.kaggle.com/api instead of https://api.kaggle.com.

    python3 v2/scripts/kaggle/kaggle_cli.py kernels status USER/NOTEBOOK

KAGGLE_WWW=1 sends every API call to www.kaggle.com/api (same API; for machines where only that host is reachable or
authenticated). Otherwise it is the plain `kaggle` command. Needs `pip install kaggle`.
"""
import os
import sys

if os.environ.get("KAGGLE_WWW") == "1":
    import kagglesdk.kaggle_env as E
    E._env_to_endpoint[E.KaggleEnv.PROD] = "https://www.kaggle.com/api"
from kaggle.cli import main  # noqa: E402

sys.argv[0] = "kaggle"
sys.exit(main())
