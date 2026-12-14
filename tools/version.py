import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFINES = {"GKDP01": "VERSION_PAL", "GKDJ01": "VERSION_JP"}


def pick_version() -> str:
    v = os.environ.get("DOSHIN_VERSION", "GKDP01")
    for i, a in enumerate(sys.argv):
        if a == "--version" and i + 1 < len(sys.argv):
            v = sys.argv[i + 1]
            del sys.argv[i:i + 2]
            break
        if a.startswith("--version="):
            v = a.split("=", 1)[1]
            del sys.argv[i]
            break
    v = v.upper()
    if v not in DEFINES:
        sys.exit(f"unknown version {v}, expected one of {', '.join(DEFINES)}")
    os.environ["DOSHIN_VERSION"] = v
    return v


VERSION = pick_version()
BUILD = ROOT / "build" / VERSION


def retarget(args):
    out = []
    for a in args:
        if re.fullmatch(r"-DVERSION_[A-Z]+", a):
            a = "-D" + DEFINES[VERSION]
        a = re.sub(r"build/GKD[A-Z]01/", f"build/{VERSION}/", a)
        out.append(a)
    return out
