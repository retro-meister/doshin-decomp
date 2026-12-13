#!/usr/bin/env python3

import argparse
import io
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


def drop_asm_bodies(text: str, keep: str) -> str:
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
            proto = re.sub(r"\basm\s+", "", text[m.start():m.end() - 1]).rstrip()
            out.append(proto + ";")
        else:
            out.append(body)
        pos = i
    return "".join(out)


def main():
    p = argparse.ArgumentParser(description="Set up and run decomp-permuter on one function")
    p.add_argument("unit", help="unit path, e.g. musyx/runtime/stream")
    p.add_argument("function", help="function symbol, e.g. sndStreamAllocEx")
    p.add_argument("--setup-only", action="store_true")
    argv = sys.argv[1:]
    extra = argv[argv.index("--") + 1:] if "--" in argv else []
    args = p.parse_args(argv[: argv.index("--")] if "--" in argv else argv)

    script = install_permuter()
    src_obj = BUILD / "src" / f"{args.unit}.o"
    subprocess.run(["ninja", str(src_obj.relative_to(ROOT))], cwd=ROOT, check=True)
    prefix, flags, src = compile_command(src_obj)

    work = ROOT / "build" / "permuter" / args.function
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)

    target = BUILD / "obj" / f"{args.unit}.o"
    subprocess.run(["ninja", str(target.relative_to(ROOT))], cwd=ROOT, check=True)
    shutil.copy(target, work / "target.o")
    dis = subprocess.run([str(OBJDUMP), "-dr", f"--disassemble={args.function}", str(target)], capture_output=True, text=True).stdout
    called = set(re.findall(r"R_PPC_REL24\s+(\S+)", dis))

    pre = subprocess.run(prefix + flags + ["-E", src], cwd=ROOT, capture_output=True, text=True)
    if pre.returncode != 0:
        sys.exit(pre.stderr)
    lines = [l for l in pre.stdout.splitlines() if not re.match(r"\s*(#line|/\* #line)", l)]
    text = drop_asm_bodies("\n".join(lines), args.function)
    text = re.sub(r"_var_arg_typeof\s*\(([^()]*)\)", lambda m: str(va_arg_class(m.group(1))), text)
    text = re.sub(r"^static\s+(?![^;{]*\()", "", text, flags=re.M)
    text = re.sub(
        r"^static\s+(?!inline)(?=[^;{]*?\b(\w+)\s*\([^;{]*\)\s*\{)",
        lambda m: m.group(0) if m.group(1) in called or m.group(1) == args.function else "static inline ",
        text,
        flags=re.M,
    )
    (work / "base.c").write_text(text)

    compile_sh = work / "compile.sh"
    compile_sh.write_text(
        "#!/bin/bash\n"
        f"cd {shlex.quote(str(ROOT))}\n"
        f"exec {' '.join(shlex.quote(a) for a in prefix + flags)} -c \"$1\" -o \"$3\"\n"
    )
    compile_sh.chmod(0o755)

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
