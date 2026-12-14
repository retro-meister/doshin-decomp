#!/usr/bin/env python3
"""Try removing or resizing each `char pad...[N];` local in a draft and keep the best fmatch result."""

import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PAD = re.compile(r"^(\s*)char (pad\w*|padding)\[(\d+)\];$")
SIZES = [0, 4, 8, 12, 16, 24, 32, 48, 64]


def render(lines, choice):
    out = []
    for i, line in enumerate(lines):
        if i in choice:
            if choice[i]:
                m = PAD.match(line)
                out.append(f"{m.group(1)}char {m.group(2)}[{choice[i]}];")
            continue
        out.append(line)
    return "\n".join(out)


def score(unit, path):
    r = subprocess.run([sys.executable, str(ROOT / "tools" / "fmatch.py"), unit, "--c", str(path), "--all"],
                       cwd=ROOT, capture_output=True, text=True)
    if "COMPILE ERROR" in r.stdout + r.stderr:
        return (-1, 0, 0.0)
    matched, data, total = 0, 0, 0.0
    for line in r.stdout.splitlines():
        m = re.match(r"^(MATCH|MISMATCH)\s+([\d.]+)%", line)
        if m:
            total += float(m.group(2))
            matched += m.group(1) == "MATCH"
        elif line.startswith("DATA MISMATCH"):
            data += 1
    return (matched, -data, total)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("unit", help="e.g. Kyojin/sys")
    ap.add_argument("src", help="draft source file")
    ap.add_argument("--write", action="store_true", help="write the best result back to the source")
    a = ap.parse_args()

    src = Path(a.src).resolve()
    lines = src.read_text().split("\n")
    idx = [i for i, l in enumerate(lines) if PAD.match(l)]
    if not idx:
        print("no padding locals")
        return 0
    choice = {i: int(PAD.match(lines[i]).group(3)) for i in idx}
    tmp = src.with_name(src.stem + ".padsearch" + src.suffix)
    try:
        def trial(ch):
            tmp.write_text(render(lines, ch))
            return score(a.unit, tmp)

        best = trial(choice)
        print("start", best[0], "matched")
        for _ in range(3):
            improved = False
            for i in idx:
                for size in SIZES:
                    if size == choice[i]:
                        continue
                    ch = dict(choice)
                    ch[i] = size
                    s = trial(ch)
                    if s > best:
                        best, choice, improved = s, ch, True
            if not improved:
                break
    finally:
        if tmp.exists():
            os.remove(tmp)

    print("best", best[0], "matched")
    for i in idx:
        old = int(PAD.match(lines[i]).group(3))
        new = choice[i]
        print(f"  line {i + 1}: [{old}] -> {'removed' if not new else f'[{new}]'}" + ("" if new != old else " (kept)"))
    if a.write:
        src.write_text(render(lines, choice))
    return 0


if __name__ == "__main__":
    sys.exit(main())
