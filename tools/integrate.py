#!/usr/bin/env python3
"""Squash-merge an agent branch into main: rule checks, DOL check, class sizes, progress map, push."""

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VERSIONS = {"GKDP01": "PAL", "GKDJ01": "JP"}
CODE_RE = re.compile(r"^(src|include)/.*\.(c|cpp|h|hpp)$")
LIB_RE = re.compile(r"^libs/.*\.(c|cpp|cp|h|hpp|s)$")
RULES = [
    (re.compile(r"//|/\*"), "comment"),
    (re.compile(r"\bvolatile\b"), "volatile"),
    (re.compile(r"\basm\b|__asm"), "asm"),
    (re.compile(r"#\s*pragma"), "pragma"),
    (re.compile(r"force_active"), "force_active"),
]
GUARDED = {"src", "include", "libs", "config", "configure.py", "tools", "docs", "orig"}
BAD_MSG = re.compile(r"co-authored-by|claude|anthropic|generated with", re.I)


def run(*cmd, check=True, capture=True):
    r = subprocess.run(cmd, cwd=ROOT, text=True, capture_output=capture)
    if check and r.returncode:
        sys.exit(f"command failed: {' '.join(cmd)}\n{r.stdout or ''}{r.stderr or ''}")
    return r


def git(*args, check=True):
    return run("git", *args, check=check).stdout


def strip_strings(line):
    return re.sub(r'"(\\.|[^"\\])*"|\'(\\.|[^\'\\])*\'', '""', line)


def rule_check(base, branch, revs):
    problems = []
    diff = git("diff", "-U0", base, branch)
    path = None
    for line in diff.splitlines():
        if line.startswith("+++ "):
            path = line[6:] if line.startswith("+++ b/") else None
            continue
        if not path or not line.startswith("+") or line.startswith("+++"):
            continue
        if not (CODE_RE.match(path) or LIB_RE.match(path) or path == "configure.py"):
            continue
        text = strip_strings(line[1:])
        for rx, what in RULES:
            if path == "configure.py" and what in ("comment", "volatile", "asm"):
                continue
            if rx.search(text):
                problems.append(f"{what}: {path}: {line[1:].strip()}")
    for name in git("diff", "--name-only", "--diff-filter=A", base, branch).split():
        if name.endswith(".md") or Path(name).name in (".env", "credentials.json"):
            problems.append(f"added file not allowed: {name}")
    for msg in git("log", "--format=%B%x00", revs).split("\0"):
        if BAD_MSG.search(msg):
            problems.append(f"commit message: {msg.strip().splitlines()[0] if msg.strip() else msg!r}")
    return problems


def unit_scores(version):
    try:
        rep = json.loads((ROOT / "build" / version / "report.json").read_text())
    except (OSError, ValueError):
        return {}
    out = {}
    for u in rep.get("units", []):
        fns = [f for f in u.get("functions", []) if int(f.get("size", 0)) > 0]
        out[u["name"].split("/", 1)[-1]] = (
            sum(1 for f in fns if f.get("fuzzy_match_percent", 0) >= 100),
            len(fns),
            bool(u.get("metadata", {}).get("complete")),
        )
    return out


def abort_merge():
    run("git", "reset", "-q", "--merge", check=False)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("branch", help="agent branch, or a commit with --pick")
    ap.add_argument("--pick", action="store_true", help="take only this one commit (e.g. a shared-header change)")
    ap.add_argument("-m", "--message", help="commit message (short one-liner)")
    ap.add_argument("--check", action="store_true", help="only run the rule check")
    ap.add_argument("--force", action="store_true", help="merge despite rule-check findings")
    ap.add_argument("--no-push", action="store_true")
    args = ap.parse_args()

    if git("rev-parse", "--abbrev-ref", "HEAD").strip() != "main":
        sys.exit("not on main")
    dirty = [l[3:] for l in git("status", "--porcelain", "--untracked-files=no").splitlines()]
    dirty = [d for d in dirty if d.split("/")[0] in GUARDED]
    if dirty and not args.check:
        sys.exit("main has uncommitted changes in " + ", ".join(dirty))
    if args.pick:
        base, revs = f"{args.branch}^", f"{args.branch}^!"
    else:
        base, revs = git("merge-base", "main", args.branch).strip(), f"main..{args.branch}"
        if not git("log", "--oneline", revs).strip():
            sys.exit(f"{args.branch} has nothing new for main")

    problems = rule_check(base, args.branch, revs)
    for p in problems:
        print("RULE", p)
    if args.check:
        return 1 if problems else 0
    if problems and not args.force:
        sys.exit("rule check failed (review, then --force if they are fine)")
    if not args.message:
        sys.exit("need -m")
    if BAD_MSG.search(args.message):
        sys.exit("commit message must not carry attribution")

    before = {v: unit_scores(v) for v in VERSIONS}
    if args.pick:
        r = run("git", "cherry-pick", "--no-commit", args.branch, check=False)
    else:
        r = run("git", "merge", "--squash", args.branch, check=False)
    conflicts = [l[3:] for l in git("status", "--porcelain").splitlines() if l[:2] in ("UU", "AA", "DU", "UD")]
    for path in [c for c in conflicts if c.startswith(("docs/", "assets/"))]:
        git("rm", "-q", "--cached", path)
        (ROOT / path).unlink(missing_ok=True)
        conflicts.remove(path)
    if conflicts or (r.returncode and not git("diff", "--cached", "--name-only").strip()):
        abort_merge()
        sys.exit("merge conflicts, agent must merge main first: " + ", ".join(conflicts) + (r.stdout or "") + (r.stderr or ""))

    for version in ("GKDJ01", "GKDP01"):
        run(sys.executable, "configure.py", "--version", version)
        (ROOT / "build" / version / "ok").unlink(missing_ok=True)
        b = run("ninja", check=False)
        if b.returncode or f"build/{version}/DolphinDefault.dol: OK" not in (b.stdout + b.stderr):
            tail = "\n".join((b.stdout + b.stderr).splitlines()[-15:])
            abort_merge()
            sys.exit(f"{version} DOL check failed, merge undone\n{tail}")
        c = run(sys.executable, "tools/classsizes.py", "--version", version, check=False)
        if c.returncode:
            print(c.stdout)
            abort_merge()
            sys.exit(f"{version} class size check failed, merge undone")

    run(sys.executable, "tools/progress.py")
    git("commit", "-qm", args.message)
    if not args.no_push:
        git("push", "-q")

    print(git("log", "--oneline", "-1").strip(), "| DOL OK (PAL, JP)")
    for version, tag in VERSIONS.items():
        after = unit_scores(version)
        for name in sorted(after):
            a, b0 = after[name], before[version].get(name, (0, 0, False))
            if a[:3] != b0[:3]:
                link = " LINKED" if a[2] and not b0[2] else ""
                print(f"  {tag} {name}: {b0[0]}/{b0[1]} -> {a[0]}/{a[1]}{link}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
