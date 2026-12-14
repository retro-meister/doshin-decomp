#!/usr/bin/env python3
"""Run cpp_permuter (github.com/CriminalRETeam/cpp_permuter) on one game function with MWCC and permscore."""

import argparse
import json
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build" / "GKDP01"
REPORT = BUILD / "report.json"


def unit_info(unit, symbol):
    rep = json.loads(REPORT.read_text())
    for u in rep["units"]:
        if u["name"].split("/", 1)[-1] != unit:
            continue
        for f in u.get("functions", []):
            if f["name"] == symbol:
                name = f.get("metadata", {}).get("demangled_name", symbol).split("(")[0]
                src = u.get("metadata", {}).get("source_path") or f"src/{unit}.cpp"
                return ROOT / src, name
        sys.exit(f"{symbol} not found in {unit}")
    sys.exit(f"unit {unit} not in report.json")


def compile_script(unit, work):
    cmd = subprocess.run(["ninja", "-t", "commands", str((BUILD / "src" / f"{unit}.o").relative_to(ROOT))],
                         cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip().splitlines()[-1]
    args = shlex.split(cmd.split(" && ")[0])
    args = [a for a in args[: args.index("-c")] if a != "-MMD"]
    script = work / "compile.sh"
    script.write_text(
        "#!/bin/bash\n"
        f"cd {shlex.quote(str(ROOT))}\n"
        f"exec {' '.join(shlex.quote(a) for a in args)} -c \"$1\" -o \"$2\"\n"
    )
    script.chmod(0o755)
    return script


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("unit", help="e.g. Kyojin/flock")
    ap.add_argument("symbol", help="mangled symbol, e.g. update__8FlockObjFv")
    ap.add_argument("--seconds", type=int, default=60, help="wall-clock budget")
    ap.add_argument("-j", "--jobs", type=int, default=os.cpu_count())
    ap.add_argument("--permuter", default=os.environ.get("CPP_PERMUTER", shutil.which("cpp_permuter") or "cpp_permuter"))
    argv = sys.argv[1:]
    extra = argv[argv.index("--") + 1:] if "--" in argv else []
    a = ap.parse_args(argv[: argv.index("--")] if "--" in argv else argv)

    src, func = unit_info(a.unit, a.symbol)
    work = ROOT / "build" / "cpppermute" / a.symbol
    work.mkdir(parents=True, exist_ok=True)
    script = compile_script(a.unit, work)
    score = f"{shlex.quote(sys.executable)} {shlex.quote(str(ROOT / 'tools' / 'permscore.py'))} {a.unit} {a.symbol} {{obj}}"
    cmd = [
        a.permuter, "-s", str(src), "-f", func, "--symbol", a.symbol,
        "-c", f"{script} {{src}} {{obj}}", "--score-cmd", score,
        "-j", str(a.jobs), "-o", str(work / "out"), *extra,
    ]
    if (work / "out" / "checkpoint.txt").exists():
        cmd.append("--resume")
    try:
        r = subprocess.run(["timeout", "-s", "INT", str(a.seconds), *cmd], cwd=ROOT)
    except KeyboardInterrupt:
        return 130
    return r.returncode


if __name__ == "__main__":
    sys.exit(main())
