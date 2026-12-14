"""Check sizeof(Class) in include/Kyojin headers against sizes recovered from `new Class` in the target asm."""

import argparse
import glob
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import fmatch

OBJDUMP = ROOT / "build" / "binutils" / "powerpc-eabi-objdump"


def target_sizes(version):
    sizes = {}
    for path in sorted(glob.glob(str(ROOT / "build" / version / "asm" / "Kyojin" / "*.s"))):
        lines = Path(path).read_text(encoding="utf-8", errors="replace").splitlines()
        for i, line in enumerate(lines):
            if "bl __nw__FUl" not in line:
                continue
            size = None
            for j in range(i - 1, max(i - 8, 0), -1):
                m = re.search(r"\bli r3, (0x[0-9a-fA-F]+|\d+)", lines[j])
                if m:
                    size = int(m.group(1), 0)
                    break
            if size is None:
                continue
            for j in range(i + 1, min(i + 25, len(lines))):
                m = re.search(r"bl __ct__(\d+)(\w+)", lines[j])
                if m:
                    n = int(m.group(1))
                    sizes.setdefault(m.group(2)[:n], set()).add(size)
                    break
    return sizes


def header_for(cls):
    pat = re.compile(rf"^class {re.escape(cls)}\b[^;]*$", re.M)
    for h in sorted((ROOT / "include" / "Kyojin").glob("*.hpp")):
        if pat.search(h.read_text(encoding="utf-8", errors="replace")):
            return h.name
    return None


def our_size(cls, header, td):
    src, out = Path(td) / "sz.cpp", Path(td) / "sz.o"
    src.write_text(f'#include "Kyojin/{header}"\nint sz = sizeof({cls});\n', encoding="utf-8")
    r = subprocess.run(fmatch.compile_cmd(src, out), cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        return None
    dump = subprocess.run([str(OBJDUMP), "-s", "-j", ".sdata", str(out)], capture_output=True, text=True).stdout
    rows = [l.split()[1] for l in dump.splitlines() if l.startswith(" 0000")]
    return int(rows[0], 16) if rows else None


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("classes", nargs="*", help="only check these classes")
    p.add_argument("--version", default="GKDP01")
    p.add_argument("--all", action="store_true", help="also list classes with no header yet")
    a = p.parse_args()
    sizes = target_sizes(a.version)
    bad = 0
    with tempfile.TemporaryDirectory() as td:
        for cls in sorted(a.classes or sizes):
            want = sorted(sizes.get(cls, ()))
            if not want:
                print(f"UNKNOWN   {cls}: no `new {cls}` in the target")
                continue
            header = header_for(cls)
            if header is None:
                if a.all:
                    print(f"NOHEADER  {cls}: want {', '.join(hex(w) for w in want)}")
                continue
            got = our_size(cls, header, td)
            if got is None:
                bad += 1
                print(f"ERROR     {cls} ({header}): header does not compile on its own")
            elif got in want:
                print(f"OK        {cls} ({header}): {hex(got)}")
            else:
                bad += 1
                print(f"MISMATCH  {cls} ({header}): have {hex(got)}, want {', '.join(hex(w) for w in want)}")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
