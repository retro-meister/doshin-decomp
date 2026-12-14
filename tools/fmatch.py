import argparse
import difflib
import json
import re
import shlex
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from version import BUILD, DEFINES, ROOT, retarget

OBJDUMP = ROOT / "build" / "binutils" / "powerpc-eabi-objdump"
REF_UNIT = "Kyojin/node"


def unit_command(unit):
    for v in DEFINES:
        r = subprocess.run(["ninja", "-t", "commands", f"build/{v}/src/{unit}.o"], cwd=ROOT, capture_output=True, text=True)
        lines = r.stdout.strip().splitlines()
        if not r.returncode and lines and "mwcceppc" in lines[-1]:
            return lines[-1]
    return None


def compile_cmd(src: Path, out: Path, unit=REF_UNIT):
    cmd = unit_command(unit) or unit_command(REF_UNIT)
    cmd = cmd.split(" && ")[0]
    args = shlex.split(cmd)
    i = args.index("-c")
    args = retarget([a for a in args[:i] if a != "-MMD"])
    return args + ["-c", str(src), "-o", str(out)]


def data_symbols(obj: Path):
    syms = subprocess.run([str(OBJDUMP), "-t", str(obj)], capture_output=True, text=True).stdout
    out = {}
    for l in syms.splitlines():
        m = re.match(r"([0-9a-f]{8}) (.{7}) (\S+)\s+([0-9a-f]{8}) (\S+)$", l)
        if m and m.group(3) not in ("*UND*", ".text") and "F" not in m.group(2) and "w" not in m.group(2) and not m.group(3).startswith("*"):
            sec = m.group(3).lstrip(".")
            out[m.group(5)] = (sec, int(m.group(1), 16))
    return out


def const_values(obj: Path, secs=(".sdata2",)):
    vals = {}
    for sec in secs:
        with tempfile.TemporaryDirectory() as td:
            out = Path(td) / "s.bin"
            subprocess.run([str(OBJDUMP).replace("objdump", "objcopy"), "-O", "binary", f"--only-section={sec}", str(obj), str(out)],
                           capture_output=True)
            if out.exists():
                vals[sec.lstrip(".")] = out.read_bytes() + bytes(8)
    return vals


DATA_SECS = (".rodata", ".data", ".sdata", ".sdata2")


def dead_local_data(obj: Path, target_obj: Path):
    kept = {l.split()[-1] for l in subprocess.run([str(OBJDUMP), "-t", str(target_obj)], capture_output=True, text=True).stdout.splitlines() if re.match(r"[0-9a-f]{8} ", l) and "*UND*" not in l}
    table = subprocess.run([str(OBJDUMP), "-t", str(obj)], capture_output=True, text=True).stdout
    syms, objs = {}, []
    for l in table.splitlines():
        m = re.match(r"([0-9a-f]{8}) (.{7}) (\S+)\s+([0-9a-f]{8}) (\S+)$", l)
        if not m:
            continue
        flags, sec, name = m.group(2), m.group(3), m.group(5)
        val, size = int(m.group(1), 16), int(m.group(4), 16)
        syms.setdefault(name, (sec, val))
        if sec in DATA_SECS and "O" in flags:
            weak = "w" in flags
            objs.append((sec, val, max(size, 1), name, flags[0] == "l" and not weak, weak and name not in kept))
    relocs = []
    cur = None
    for l in subprocess.run([str(OBJDUMP), "-r", str(obj)], capture_output=True, text=True).stdout.splitlines():
        m = re.match(r"RELOCATION RECORDS FOR \[(\S+)\]", l)
        if m:
            cur = m.group(1)
            continue
        m = re.match(r"([0-9a-f]{8}) (\S+)\s+(\S+)$", l)
        if m and cur:
            base, sign, add = re.match(r"([^+-]+)([+-]?)(?:0x)?([0-9a-f]*)", m.group(3)).groups()
            off = int(add, 16) * (-1 if sign == "-" else 1) if add else 0
            relocs.append((cur, int(m.group(1), 16), base, off))

    def owner(sec, off):
        for o in objs:
            if o[0] == sec and o[1] <= off < o[1] + o[2]:
                return o
        return None

    live, todo = set(), []
    for o in objs:
        if not o[4] and not o[5]:
            live.add(o)
            todo.append(o)
    objnames = {o[3] for o in objs}
    dropped = []
    for l in table.splitlines():
        m = re.match(r"([0-9a-f]{8}) (.{7}) (\S+)\s+([0-9a-f]{8}) (\S+)$", l)
        if m and "w" in m.group(2) and "F" in m.group(2) and m.group(5) not in kept:
            dropped.append((m.group(3), int(m.group(1), 16), int(m.group(4), 16)))
    for sec, roff, base, off in relocs:
        if sec in DATA_SECS or base not in syms:
            continue
        if any(d[0] == sec and d[1] <= roff < d[1] + d[2] for d in dropped):
            continue
        if base not in objnames:
            for o in objs:
                if o[0] == syms[base][0] and o not in live and not o[5]:
                    live.add(o)
                    todo.append(o)
            continue
        o = owner(syms[base][0], syms[base][1] + off)
        if o and o not in live and not o[5]:
            live.add(o)
            todo.append(o)
    while todo:
        cur_o = todo.pop()
        for sec, roff, base, off in relocs:
            if sec != cur_o[0] or not (cur_o[1] <= roff < cur_o[1] + cur_o[2]) or base not in syms:
                continue
            targets = [o for o in objs if o[0] == syms[base][0]] if base not in objnames else [owner(syms[base][0], syms[base][1] + off)]
            for o in targets:
                if o and o not in live and not o[5]:
                    live.add(o)
                    todo.append(o)
    return [o for o in objs if o not in live and o[4]]


def strip_dead(data: dict, dead):
    out = dict(data)
    for sec, val, size, *_ in sorted(dead, key=lambda o: -o[1]):
        k = sec.lstrip(".")
        if k in out:
            out[k] = out[k][:val] + out[k][val + size:]
    return out


def disasm(obj: Path, func: str):
    anchors = data_symbols(obj)
    consts = const_values(obj)
    out = subprocess.run([str(OBJDUMP), "-dr", "-M", "broadway", f"--disassemble={func}", str(obj)],
                         capture_output=True, text=True).stdout
    lines, start = [], None
    for l in out.splitlines():
        m = re.match(r"\s*([0-9a-f]+):\s+(?:[0-9a-f]{2} ){4}\s*(.*)", l)
        if m:
            addr = int(m.group(1), 16)
            if start is None:
                start = addr
            ins = m.group(2).strip()
            ins = re.sub(r"\b([0-9a-f]+) <[^>]*>", lambda b: f"+0x{int(b.group(1), 16) - start:x}", ins)
            lines.append(ins)
            continue
        m = re.match(r"\s*[0-9a-f]+: (R_\S+)\s+(\S+)", l)
        if m and lines:
            raw = m.group(2)
            base, _, add = raw.partition("+")
            if base in anchors:
                sec, off = anchors[base]
                off += int(add, 16) if add else 0
                sym = f"<{sec}+0x{off:x}>"
                if sec in consts:
                    sym += "=" + consts[sec][off:off + 4].hex()
            else:
                sym = re.sub(r"^@\d+", "@N", raw)
            lines[-1] += f"  [{m.group(1)} {sym}]"
    return lines


def score(target, ours):
    if target == ours:
        return 100.0
    sm = difflib.SequenceMatcher(None, target, ours, autojunk=False)
    return 100.0 * sum(b.size for b in sm.get_matching_blocks()) / max(len(target), len(ours))


def functions(obj: Path):
    syms = subprocess.run([str(OBJDUMP), "-t", str(obj)], capture_output=True, text=True).stdout
    rows = []
    for l in syms.splitlines():
        if " F .text" in l:
            f = l.split()
            rows.append((int(f[0], 16), f[-1], int(f[-2], 16)))
    return sorted(rows)


def record(unit, scores, src):
    try:
        common = subprocess.run(["git", "rev-parse", "--path-format=absolute", "--git-common-dir"],
                                cwd=ROOT, capture_output=True, text=True).stdout.strip()
        branch = subprocess.run(["git", "rev-parse", "--abbrev-ref", "HEAD"],
                                cwd=ROOT, capture_output=True, text=True).stdout.strip()
        log = Path(common).parent / "build" / "live" / "fmatch.jsonl"
        log.parent.mkdir(parents=True, exist_ok=True)
        entry = {"ts": time.time(), "unit": unit, "branch": branch, "root": str(ROOT),
                 "src": str(Path(src).resolve()) if src else None, "scores": scores}
        with log.open("a", encoding="utf-8") as fh:
            fh.write(json.dumps(entry) + "\n")
    except OSError:
        pass


def score_all(target_obj: Path, a):
    targets = functions(target_obj)
    ours = {}
    if a.c:
        with tempfile.TemporaryDirectory() as td:
            out = Path(td) / "draft.o"
            r = subprocess.run(compile_cmd(Path(a.c).resolve(), out, a.unit), cwd=ROOT, capture_output=True, text=True)
            if r.returncode != 0:
                print((r.stdout + r.stderr).strip()[-4000:])
                sys.exit("COMPILE ERROR")
            names = {n for _, n, _ in functions(out)}
            for _, n, _ in targets:
                if n in names:
                    ours[n] = disasm(out, n)
            data_secs = DATA_SECS
            want, have = const_values(target_obj, data_secs), const_values(out, data_secs)
            dead = dead_local_data(out, target_obj)
            if dead:
                have = strip_dead(have, dead)
                print("skipped unreferenced local data (linker strips it): " + ", ".join(o[3] for o in dead))
            for sec in data_secs:
                k = sec.lstrip(".")
                w, h = want.get(k, b"").rstrip(b"\0"), have.get(k, b"").rstrip(b"\0")
                if w != h:
                    i = next((j for j in range(min(len(w), len(h))) if w[j] != h[j]), min(len(w), len(h)))
                    print(f"DATA MISMATCH {sec}+0x{i:x}: want {w[i:i+16]!r} have {h[i:i+16]!r} (size 0x{len(w):x} vs 0x{len(h):x})")
    done = 0
    scores = {}
    for addr, n, size in targets:
        if n in ours:
            pct = score(disasm(target_obj, n), ours[n])
            scores[n] = round(pct, 2)
            done += pct == 100.0
            print(f"{'MATCH   ' if pct == 100.0 else 'MISMATCH'} {pct:6.2f}%  {size:5d}  {n}")
        else:
            print(f"MISSING            {size:5d}  {n}")
    print(f"{done}/{len(targets)} functions match")
    if a.c:
        record(a.unit, scores, a.c)


def main():
    p = argparse.ArgumentParser(description="Compile a C++ draft and compare one function against the target")
    p.add_argument("unit", help="unit path, e.g. Kyojin/txtstream")
    p.add_argument("symbol", nargs="?", help="mangled symbol, e.g. readInt__9TxtStreamFv (omit with --all)")
    p.add_argument("--all", action="store_true", help="score every function of the unit")
    p.add_argument("--c", help="draft source file (C++, compiled with the game flags)")
    p.add_argument("--asm", action="store_true", help="print the target disassembly")
    p.add_argument("--sbs", action="store_true", help="print a side-by-side diff")
    a = p.parse_args()

    target_obj = BUILD / "obj" / f"{a.unit}.o"
    if a.all:
        return score_all(target_obj, a)
    target = disasm(target_obj, a.symbol)
    if not target:
        sys.exit(f"symbol {a.symbol} not found in {target_obj.relative_to(ROOT)}")
    if a.asm:
        print("\n".join(f"{i * 4:04x}  {l}" for i, l in enumerate(target)))
    if not a.c:
        return
    with tempfile.TemporaryDirectory() as td:
        out = Path(td) / "draft.o"
        r = subprocess.run(compile_cmd(Path(a.c).resolve(), out, a.unit), cwd=ROOT, capture_output=True, text=True)
        if r.returncode != 0:
            print((r.stdout + r.stderr).strip()[-4000:])
            sys.exit("COMPILE ERROR")
        ours = disasm(out, a.symbol)
        if not ours:
            syms = subprocess.run([str(OBJDUMP), "-t", str(out)], capture_output=True, text=True).stdout
            names = [l.split()[-1] for l in syms.splitlines() if " F .text" in l]
            sys.exit(f"MISMATCH {a.symbol}: symbol not emitted; draft defines: {', '.join(names)}")
    pct = score(target, ours)
    record(a.unit, {a.symbol: round(pct, 2)}, a.c)
    if a.sbs or pct < 100.0:
        sm = difflib.SequenceMatcher(None, target, ours, autojunk=False)
        for tag, i1, i2, j1, j2 in sm.get_opcodes():
            if tag == "equal" and not a.sbs:
                continue
            for k in range(max(i2 - i1, j2 - j1)):
                t = target[i1 + k] if i1 + k < i2 else ""
                o = ours[j1 + k] if j1 + k < j2 else ""
                mark = " " if tag == "equal" else "|"
                print(f"{(i1 + k) * 4:04x} {t:<60.60} {mark} {o}")
    print(f"{'MATCH' if pct == 100.0 else 'MISMATCH'} {a.symbol}: {pct:.2f}% ({len(ours)} vs {len(target)} instructions)")


if __name__ == "__main__":
    main()
