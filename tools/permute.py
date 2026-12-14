#!/usr/bin/env python3

import argparse
import io
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VERSION = "GKDP01"
BUILD = ROOT / "build" / VERSION
PERMUTER_COMMIT = "860b6d95b5350c2677c89b0c195c7bf3bb6bad0b"
PERMUTER_URL = f"https://github.com/simonlindholm/decomp-permuter/archive/{PERMUTER_COMMIT}.tar.gz"
PERMUTER_DIR = ROOT / "build" / "tools" / "decomp-permuter" / PERMUTER_COMMIT[:12]
VENV = ROOT / "build" / "tools" / "decomp-permuter" / "venv"
OBJDUMP = ROOT / "build" / "binutils" / "powerpc-eabi-objdump"
RESTORE_FIXED = """
import json, re, sys
fixed = json.load(open(sys.argv[1]))
text = open(sys.argv[2]).read()
for name, decl in fixed["data"].items():
    text = re.sub(r"^extern\\s+[^;\\n]*?\\b" + re.escape(name) + r"\\s*(\\[[^\\]\\n]*\\])?\\s*;", lambda m: decl, text, flags=re.M)
for name, body in fixed["asm"].items():
    text = re.sub(r"^(?=\\S)[^;{}\\n]*\\b" + re.escape(name) + r"\\s*\\([^;{}]*\\)\\s*;", lambda m: body, text, count=1, flags=re.M)
open(sys.argv[3], "w").write(text)
"""
PERMUTER_VIEW = """
import sys
sys.path.insert(0, ".")
from src.preprocess import preprocess
from src import ast_util
ast = ast_util.parse_c(preprocess(sys.argv[1]))
fn, _ = ast_util.extract_fn(ast, sys.argv[2])
ast_util.normalize_ast(fn, ast)
open(sys.argv[3], "w").write(ast_util.to_c(ast))
"""


def install_permuter() -> Path:
    script = PERMUTER_DIR / "permuter.py"
    if not script.is_file():
        print(f"Downloading decomp-permuter {PERMUTER_COMMIT[:10]}")
        with urllib.request.urlopen(PERMUTER_URL, timeout=60) as resp:
            data = resp.read()
        tmp = PERMUTER_DIR.with_name(PERMUTER_DIR.name + ".tmp")
        shutil.rmtree(tmp, ignore_errors=True)
        prefix = f"decomp-permuter-{PERMUTER_COMMIT}/"
        with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as tf:
            for m in tf.getmembers():
                rel = m.name[len(prefix):] if m.name.startswith(prefix) else ""
                if not rel:
                    continue
                out = tmp / rel
                if m.isdir():
                    out.mkdir(parents=True, exist_ok=True)
                elif m.isfile():
                    out.parent.mkdir(parents=True, exist_ok=True)
                    out.write_bytes(tf.extractfile(m).read())
                    out.chmod(m.mode | 0o600)
        tmp.replace(PERMUTER_DIR)
    python = VENV / "bin" / "python3"
    if not python.is_file():
        subprocess.run([sys.executable, "-m", "venv", str(VENV)], check=True)
        subprocess.run([str(python), "-m", "pip", "install", "-q", "pycparser", "toml", "Levenshtein"], check=True)
    return script


def compile_command(obj: Path):
    out = subprocess.run(["ninja", "-t", "commands", str(obj.relative_to(ROOT))], cwd=ROOT, capture_output=True, text=True, check=True).stdout
    line = out.strip().splitlines()[-1].split(" && ")[0]
    argv = shlex.split(line)
    exe = next(i for i, a in enumerate(argv) if a.endswith("mwcceppc.exe"))
    prefix = [str(ROOT / a) if (ROOT / a).exists() else a for a in argv[: exe + 1]]
    flags, src, i, rest = [], None, 0, argv[exe + 1:]
    while i < len(rest):
        a = rest[i]
        if a == "-c":
            src = rest[i + 1]
            i += 2
        elif a == "-o":
            i += 2
        elif a == "-MMD":
            i += 1
        else:
            flags.append(a)
            i += 1
    return prefix, flags, src


def func_bytes(obj: Path, func: str):
    out = subprocess.run([str(OBJDUMP), "-d", f"--disassemble={func}", str(obj)], capture_output=True, text=True).stdout
    return [l.split("\t")[1].strip() for l in out.splitlines() if l.startswith(" ") and l.count("\t") >= 2]


def va_arg_class(t: str) -> int:
    t = t.strip()
    if "*" in t:
        return 1
    if re.search(r"\b(float|double|f32|f64)\b", t):
        return 3
    if re.search(r"\b(long\s+long|s64|u64)\b", t):
        return 2
    if re.search(r"\b(struct|union)\b", t):
        return 0
    return 1


def drop_asm_bodies(text: str, keep: str, saved: dict) -> str:
    out, pos = [], 0
    header = re.compile(r"^[^\n;{}#]*?(\w+)\s*\([^;{}]*\)\s*\{", re.M)
    while True:
        m = header.search(text, pos)
        if not m:
            out.append(text[pos:])
            break
        depth, i = 1, m.end()
        while depth and i < len(text):
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
        body = text[m.start():i]
        out.append(text[pos:m.start()])
        if m.group(1) != keep and re.search(r"\basm\b", body):
            head = text[m.start():m.end() - 1]
            proto = re.sub(r"\basm\s+", "", head).rstrip()
            out.append(proto + ";")
            saved[m.group(1)] = body
        else:
            out.append(body)
        pos = i
    return "".join(out)


def main():
    p = argparse.ArgumentParser(description="Set up and run decomp-permuter on one function")
    p.add_argument("unit", help="unit path, e.g. musyx/runtime/stream")
    p.add_argument("function", help="function symbol, e.g. sndStreamAllocEx")
    p.add_argument("--setup-only", action="store_true")
    p.add_argument("--work-dir", help="permuter directory (default build/permuter/<function>)")
    argv = sys.argv[1:]
    extra = argv[argv.index("--") + 1:] if "--" in argv else []
    args = p.parse_args(argv[: argv.index("--")] if "--" in argv else argv)

    script = install_permuter()
    src_obj = BUILD / "src" / f"{args.unit}.o"
    subprocess.run(["ninja", str(src_obj.relative_to(ROOT))], cwd=ROOT, check=True)
    prefix, flags, src = compile_command(src_obj)

    work = Path(args.work_dir).resolve() if args.work_dir else ROOT / "build" / "permuter" / args.function
    work.mkdir(parents=True, exist_ok=True)
    for name in ("base.c", "compile.sh", "target.o", "settings.toml"):
        (work / name).unlink(missing_ok=True)

    target = BUILD / "obj" / f"{args.unit}.o"
    if not target.is_file():
        subprocess.run(["ninja", str(target.relative_to(ROOT))], cwd=ROOT, check=True)
    shutil.copy(target, work / "target.o")
    dis = subprocess.run([str(OBJDUMP), "-dr", f"--disassemble={args.function}", str(src_obj)], capture_output=True, text=True).stdout
    called = set(re.findall(r"R_PPC_REL24\s+(\S+)", dis))

    pre = subprocess.run(prefix + flags + ["-E", src], cwd=ROOT, capture_output=True, text=True)
    if pre.returncode != 0:
        sys.exit(pre.stderr)
    lines = [l for l in pre.stdout.splitlines() if not re.match(r"\s*(#line|/\* #line)", l)]
    asm_bodies = {}
    text = drop_asm_bodies("\n".join(lines), args.function, asm_bodies)
    text = re.sub(r"_var_arg_typeof\s*\(([^()]*)\)", lambda m: str(va_arg_class(m.group(1))), text)
    text = re.sub(r"__declspec\s*\((?:[^()]|\([^()]*\))*\)\s*", "", text)
    fixed = {}

    def to_extern(m):
        fixed[m.group(2)] = m.group(0).strip()
        return f"extern {m.group(1).strip()} {m.group(2)}{m.group(3) or ''};"

    text = re.sub(
        r"^(?:extern\s+)?(?!case\b|default\b)([A-Za-z_][\w \t\*]*?[\s\*])(\w+)\s*(\[[^\]\n]*\])?\s*:\s*([^;=\n]*0x[^;=\n]*?)\s*;",
        to_extern,
        text,
        flags=re.M,
    )
    text = re.sub(r"__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)\s*", "", text)
    (work / "fixed.json").write_text(json.dumps({"data": fixed, "asm": asm_bodies}))
    compile_sh = work / "compile.sh"
    compile_sh.write_text(
        "#!/bin/bash\n"
        f"cd {shlex.quote(str(ROOT))}\n"
        'src="$1.mw.c"\n'
        f"{shlex.quote(sys.executable)} -c {shlex.quote(RESTORE_FIXED)} {shlex.quote(str(work / 'fixed.json'))} \"$1\" \"$src\" || exit 1\n"
        f"{' '.join(shlex.quote(a) for a in prefix + flags)} -c \"$src\" -o \"$3\"\n"
        'status=$?\nrm -f "$src"\nexit $status\n'
    )
    compile_sh.chmod(0o755)

    helper = re.compile(r"^static\s+(?!inline)(?=[^;{]*?\b(\w+)\s*\([^;{]*\)\s*\{)", re.M)
    candidates = [n for n in dict.fromkeys(m.group(1) for m in helper.finditer(text)) if n not in called and n != args.function]
    want = func_bytes(src_obj, args.function)

    def render(marked):
        return helper.sub(lambda m: "static inline " if m.group(1) in marked else m.group(0), text)

    def diff_count(marked):
        (work / "base.c").write_text(render(marked))
        out = work / "check.o"
        view = work / "check.c"
        r = subprocess.run([str(VENV / "bin" / "python3"), "-c", PERMUTER_VIEW, str(work / "base.c"), args.function, str(view)], cwd=PERMUTER_DIR, capture_output=True)
        if r.returncode == 0:
            r = subprocess.run([str(compile_sh), str(view), "-o", str(out)], capture_output=True)
        view.unlink(missing_ok=True)
        got = func_bytes(out, args.function) if r.returncode == 0 else []
        out.unlink(missing_ok=True)
        if not got:
            return 10**9
        return sum(a != b for a, b in zip(got, want)) + abs(len(got) - len(want))

    marked = set(candidates)
    best = diff_count(marked)
    while best:
        trials = [(diff_count(marked - {n}), n) for n in sorted(marked)]
        if not trials or min(trials)[0] >= best:
            break
        best, drop = min(trials)
        marked.discard(drop)
    (work / "base.c").write_text(render(marked))
    if best:
        print(f"warning: base differs from the current build in {best} instructions")

    (work / "settings.toml").write_text(
        f'func_name = "{args.function}"\n'
        'compiler_type = "mwcc"\n'
        f'objdump_command = "{OBJDUMP} -dr -EB -mpowerpc -M broadway --disassemble={args.function}"\n'
    )
    print(f"Permuter directory: {work}")
    if args.setup_only:
        return
    if "--algorithm" not in extra:
        extra = ["--algorithm", "levenshtein", *extra]
    os.execv(str(VENV / "bin" / "python3"), [str(VENV / "bin" / "python3"), str(script), str(work), *extra])


if __name__ == "__main__":
    main()
