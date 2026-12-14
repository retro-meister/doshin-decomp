#!/usr/bin/env python3
"""Score one function of a candidate object against the target: prints 0 for a match, higher is further."""

import difflib
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fmatch

REG = re.compile(r"\b(r\d+|f\d+|cr\d)\b")


def main():
    if len(sys.argv) != 4:
        sys.exit("usage: permscore.py <unit> <symbol> <candidate.o>")
    unit, sym, obj = sys.argv[1:]
    target = fmatch.disasm(fmatch.BUILD / "obj" / f"{unit}.o", sym)
    ours = fmatch.disasm(Path(obj), sym)
    if not ours:
        print(100000)
        return
    score = 0
    sm = difflib.SequenceMatcher(None, target, ours, autojunk=False)
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == "equal":
            continue
        if op == "replace":
            for a, b in zip(target[i1:i2], ours[j1:j2]):
                score += 1 if REG.sub("R", a) == REG.sub("R", b) else 5
            score += 10 * abs((i2 - i1) - (j2 - j1))
        else:
            score += 10 * max(i2 - i1, j2 - j1)
    print(score)


if __name__ == "__main__":
    main()
