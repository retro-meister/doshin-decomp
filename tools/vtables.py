import argparse
import json
import re
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build" / "GKDP01"
OBJDUMP = ROOT / "build" / "binutils" / "powerpc-eabi-objdump"


def demangled():
    names = {}
    r = json.loads((BUILD / "report.json").read_text())
    for u in r["units"]:
        for f in u.get("functions", []):
            d = f.get("metadata", {}).get("demangled_name")
            if d:
                names[f["name"]] = d
    return names


def vtables(obj: Path):
    syms = subprocess.run([str(OBJDUMP), "-t", str(obj)], capture_output=True, text=True).stdout
    tables = []
    for l in syms.splitlines():
        f = l.split()
        if len(f) >= 5 and f[-1].startswith("__vt__") and ".data" in l:
            tables.append((int(f[0], 16), int(f[-2], 16), f[-1]))
    relocs = {}
    out = subprocess.run([str(OBJDUMP), "-r", "-j", ".data", str(obj)], capture_output=True, text=True).stdout
    for l in out.splitlines():
        m = re.match(r"([0-9a-f]{8})\s+R_PPC_ADDR32\s+(\S+)", l)
        if m:
            relocs[int(m.group(1), 16)] = m.group(2)
    return [(name, [(off, relocs.get(addr + off)) for off in range(0, size, 4)]) for addr, size, name in tables]


def main():
    p = argparse.ArgumentParser(description="Print game class vtables (slot offset, method) from the target objects")
    p.add_argument("cls", nargs="?", help="class name filter, e.g. Gfx")
    p.add_argument("--unit", help="unit path, e.g. Kyojin/gfx (default: all game units)")
    a = p.parse_args()
    names = demangled()
    objs = [BUILD / "obj" / f"{a.unit}.o"] if a.unit else sorted((BUILD / "obj" / "Kyojin").glob("*.o"))
    seen = set()
    for obj in objs:
        for vt, slots in vtables(obj):
            cls = re.sub(r"^__vt__\d+", "", vt)
            if a.cls and cls != a.cls and not re.fullmatch(r"\d+" + re.escape(a.cls), vt[6:]):
                continue
            if vt in seen:
                continue
            seen.add(vt)
            print(f"{vt}  ({obj.relative_to(BUILD / 'obj').with_suffix('')})")
            for off, target in slots:
                if target is None:
                    print(f"  0x{off:03x}  -")
                elif target.startswith("__RTTI__"):
                    print(f"  0x{off:03x}  RTTI {target}")
                else:
                    print(f"  0x{off:03x}  {names.get(target, target)}    [{target}]")


if __name__ == "__main__":
    main()
