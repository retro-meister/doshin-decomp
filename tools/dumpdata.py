import argparse
import re
import struct
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build" / "GKDP01"
OBJDUMP = ROOT / "build" / "binutils" / "powerpc-eabi-objdump"
OBJCOPY = ROOT / "build" / "binutils" / "powerpc-eabi-objcopy"


def symbols(obj: Path):
    out = subprocess.run([str(OBJDUMP), "-t", str(obj)], capture_output=True, text=True).stdout
    rows = []
    for l in out.splitlines():
        m = re.match(r"([0-9a-f]{8}) (.{7}) (\S+)\s+([0-9a-f]{8}) (\S+)$", l)
        if m and not m.group(3).startswith("*"):
            rows.append((m.group(5), m.group(3), int(m.group(1), 16), int(m.group(4), 16)))
    return rows


def section_bytes(obj: Path, sec: str, tmp: Path):
    subprocess.run([str(OBJCOPY), "-O", "binary", f"--only-section={sec}", str(obj), str(tmp)], check=True)
    return tmp.read_bytes()


def relocs(obj: Path, sec: str):
    out = subprocess.run([str(OBJDUMP), "-r", "-j", sec, str(obj)], capture_output=True, text=True).stdout
    r = {}
    for l in out.splitlines():
        m = re.match(r"([0-9a-f]{8})\s+(R_PPC_\S+)\s+(\S+)", l)
        if m:
            r[int(m.group(1), 16)] = m.group(3)
    return r


def c_string(b: bytes):
    s = b.split(b"\0", 1)[0]
    try:
        t = s.decode("shift_jis")
    except UnicodeDecodeError:
        t = s.decode("latin1")
    return '"' + t.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t") + '"'


def main():
    p = argparse.ArgumentParser(description="Dump a data symbol of a target object as C initializer values")
    p.add_argument("unit", help="unit path, e.g. Kyojin/showmsg")
    p.add_argument("symbol", nargs="?", help="data symbol (omit to list data symbols)")
    p.add_argument("--width", type=int, default=4, choices=(1, 2, 4), help="element size for non-pointer data")
    p.add_argument("--per-line", type=int, default=8)
    a = p.parse_args()
    obj = BUILD / "obj" / f"{a.unit}.o"
    syms = symbols(obj)
    if not a.symbol:
        for name, sec, addr, size in syms:
            if sec not in (".text",) and not name.startswith("...") and size:
                print(f"{sec:8s} 0x{addr:05x} size 0x{size:x}  {name}")
        return
    hit = [s for s in syms if s[0] == a.symbol]
    if not hit:
        raise SystemExit(f"{a.symbol} not in {obj}")
    _, sec, addr, size = hit[0]
    tmp = ROOT / "build" / "dumpdata.bin"
    data = section_bytes(obj, sec, tmp)
    rel = relocs(obj, sec)
    by_name = {s[0]: s for s in syms}
    strings = {}
    for name, ssec, saddr, ssize in syms:
        if ssec in (".rodata", ".sdata", ".sdata2", ".data") and name.startswith("@"):
            strings[name] = (ssec, saddr)
    cache = {}
    items = []
    off = addr
    while off < addr + size:
        if off in rel:
            target = rel[off]
            base, _, add = target.partition("+")
            if base in strings:
                ssec, saddr = strings[base]
                if ssec not in cache:
                    cache[ssec] = section_bytes(obj, ssec, tmp)
                items.append(c_string(cache[ssec][saddr + (int(add, 16) if add else 0):]))
            else:
                items.append(f"&{target}" if not add else f"(char*)&{base} + 0x{int(add, 16):x}")
            off += 4
            continue
        if a.width == 4 and (off - addr) % 4 == 0 and off + 4 <= addr + size:
            v = struct.unpack(">i", data[off:off + 4])[0]
            items.append(str(v) if -4096 < v < 65536 else f"0x{v & 0xffffffff:08X}")
            off += 4
        elif a.width == 2 and off + 2 <= addr + size:
            items.append(str(struct.unpack(">h", data[off:off + 2])[0]))
            off += 2
        else:
            items.append(str(data[off]))
            off += 1
    for i in range(0, len(items), a.per_line):
        print("\t" + ", ".join(items[i:i + a.per_line]) + ",")
    tmp.unlink(missing_ok=True)


if __name__ == "__main__":
    main()
