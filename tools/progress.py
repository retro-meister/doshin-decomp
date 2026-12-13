"""Render docs/progress-map.svg (function treemap grouped by game / SDK / middleware) from objdiff's report.json."""

import argparse
import json
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "progress-map.svg"

BG = "#0d1117"
TEXT = "#e6edf3"
MUTED = "#8b949e"
BORDER = "#30363d"

# (category id, region label, matched color, unmatched color)
REGIONS = [
    ("game", "Game (Kyojin)", "#3fb950", "#da3633"),
    ("sdk", "Dolphin SDK · MSL · Runtime · TRK", "#388bfd", "#3d4450"),
    ("lib", "MusyX · libjpeg · charPipeline", "#388bfd", "#3d4450"),
]


def squarify(items, x, y, w, h):
    """Bruls-Huizing-van Wijk squarified treemap layout."""
    if not items or w <= 0 or h <= 0:
        return []
    total = sum(v for v, _ in items)
    if total <= 0:
        return []
    scale = (w * h) / total
    areas = [(v * scale, p) for v, p in items]
    rects = []

    def worst(row, side):
        s = sum(a for a, _ in row)
        if s <= 0 or side <= 0:
            return float("inf")
        rmax = max(a for a, _ in row)
        rmin = min(a for a, _ in row)
        return max((side * side * rmax) / (s * s), (s * s) / (side * side * rmin))

    def layout_row(row, rx, ry, rw, rh):
        s = sum(a for a, _ in row)
        if rw >= rh:
            col_w = s / rh if rh > 0 else 0
            cy = ry
            for a, p in row:
                ch = a / col_w if col_w > 0 else 0
                rects.append((rx, cy, col_w, ch, p))
                cy += ch
            return rx + col_w, ry, rw - col_w, rh
        row_h = s / rw if rw > 0 else 0
        cx = rx
        for a, p in row:
            cw = a / row_h if row_h > 0 else 0
            rects.append((cx, ry, cw, row_h, p))
            cx += cw
        return rx, ry + row_h, rw, rh - row_h

    rx, ry, rw, rh = x, y, w, h
    row = []
    for item in areas:
        side = min(rw, rh)
        if not row or worst(row + [item], side) <= worst(row, side):
            row.append(item)
        else:
            rx, ry, rw, rh = layout_row(row, rx, ry, rw, rh)
            row = [item]
    if row:
        layout_row(row, rx, ry, rw, rh)
    return rects


def category_of(unit):
    cats = unit.get("metadata", {}).get("progress_categories") or []
    for cat in cats:
        if cat in ("game", "sdk", "lib"):
            return cat
    name = unit["name"].split("/", 1)[-1]
    if name.startswith("Kyojin/"):
        return "game"
    if name.startswith(("musyx/", "libjpeg/", "charPipeline/")):
        return "lib"
    return "sdk"


def load_functions(report_path):
    report = json.loads(report_path.read_text(encoding="utf-8"))
    funcs = {cat: [] for cat, *_ in REGIONS}
    for unit in report["units"]:
        cat = category_of(unit)
        for fn in unit.get("functions", []):
            size = int(fn.get("size", 0))
            if size <= 0:
                continue
            meta = fn.get("metadata", {})
            funcs[cat].append({
                "name": meta.get("demangled_name") or fn["name"],
                "unit": unit["name"].split("/", 1)[-1],
                "size": size,
                "matched": fn.get("fuzzy_match_percent", 0.0) == 100.0,
            })
    for lst in funcs.values():
        lst.sort(key=lambda f: f["size"], reverse=True)
    return funcs


def stats(funcs):
    total = sum(f["size"] for f in funcs)
    done = sum(f["size"] for f in funcs if f["matched"])
    return done, total, sum(1 for f in funcs if f["matched"]), len(funcs)


def render(funcs, title):
    width, pad = 1200, 14
    inner_w = width - 2 * pad
    header_h, tile_h, label_h, bottom = 108, 520.0, 20, 14
    total_h = int(header_h + tile_h + bottom)

    g_done, g_total, g_fdone, g_fn = stats(funcs["game"])
    everything = [f for lst in funcs.values() for f in lst]
    a_done, a_total, a_fdone, a_fn = stats(everything)
    l_done, l_total, _, _ = stats(funcs["sdk"] + funcs["lib"])
    g_pct = g_done / g_total * 100 if g_total else 0
    a_pct = a_done / a_total * 100 if a_total else 0
    l_pct = l_done / l_total * 100 if l_total else 0
    stats_x = pad + round(len(f"{g_pct:.2f}% game matched") * 12.1) + 14

    out = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{total_h}" viewBox="0 0 {width} {total_h}" font-family="ui-monospace,Menlo,Consolas,monospace">',
        f'<rect width="{width}" height="{total_h}" fill="{BG}"/>',
        f'<text x="{pad}" y="34" fill="{TEXT}" font-size="24" font-weight="700">{escape(title)}</text>',
        f'<text x="{pad}" y="62" fill="#3fb950" font-size="20" font-weight="700">{g_pct:.2f}% game matched</text>',
        f'<text x="{stats_x}" y="62" fill="{MUTED}" font-size="14">{g_done:,} / {g_total:,} bytes · {g_fdone:,} / {g_fn:,} functions</text>',
        f'<text x="{pad}" y="88" fill="{MUTED}" font-size="14">Libraries {l_pct:.2f}% · whole DOL {a_pct:.2f}% ({a_done:,} / {a_total:,} bytes · {a_fdone:,} / {a_fn:,} functions)</text>',
    ]
    legend = [("game matched", "#3fb950"), ("game asm", "#da3633"), ("lib matched", "#388bfd"), ("lib asm", "#3d4450")]
    lx = width - pad - 4
    for name, _ in reversed(legend):
        lx -= 20 + len(name) * 7.9 + 16
    for name, col in legend:
        out.append(f'<rect x="{lx:.0f}" y="48" width="14" height="14" rx="2" fill="{col}"/>')
        out.append(f'<text x="{lx + 20:.0f}" y="60" fill="{TEXT}" font-size="13">{name}</text>')
        lx += 20 + len(name) * 7.9 + 16

    regions = [(sum(f["size"] for f in funcs[cat]), (cat, label, mc, uc)) for cat, label, mc, uc in REGIONS if funcs[cat]]
    for rx, ry, rw, rh, (cat, label, mc, uc) in squarify(regions, pad, header_h, inner_w, tile_h):
        done, total, _, _ = stats(funcs[cat])
        pct = done / total * 100 if total else 0
        out.append(f'<rect x="{rx:.2f}" y="{ry:.2f}" width="{rw:.2f}" height="{label_h}" fill="#161b22"/>')
        out.append(
            f'<text x="{rx + 6:.2f}" y="{ry + 14:.2f}" fill="{TEXT}" font-size="12" font-weight="700">{escape(label)}'
            f'<tspan fill="{MUTED}" font-weight="400">  {pct:.2f}% · {total:,} B</tspan></text>'
        )
        tiles = squarify([(f["size"], f) for f in funcs[cat]], rx, ry + label_h, rw, rh - label_h)
        for tx, ty, tw, th, fn in tiles:
            status = "matched" if fn["matched"] else "asm"
            tip = escape(f"{fn['name']}  ·  {fn['unit']}  ·  {fn['size']:,} bytes  ·  {status}")
            out.append(
                f'<rect x="{tx:.2f}" y="{ty:.2f}" width="{tw:.2f}" height="{th:.2f}" '
                f'fill="{mc if fn["matched"] else uc}" stroke="{BG}" stroke-width="0.4"><title>{tip}</title></rect>'
            )
        out.append(f'<rect x="{rx:.2f}" y="{ry:.2f}" width="{rw:.2f}" height="{rh:.2f}" fill="none" stroke="{BORDER}" stroke-width="2"/>')
    out.append("</svg>\n")
    return "\n".join(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", default="GKDP01")
    parser.add_argument("--report", type=Path, help="objdiff report.json (default: build/<version>/report.json)")
    args = parser.parse_args()
    report = args.report or ROOT / "build" / args.version / "report.json"
    if not report.is_file():
        raise SystemExit(f"{report} not found; run ninja first")
    OUT.parent.mkdir(exist_ok=True)
    OUT.write_text(render(load_functions(report), f"Doshin the Giant ({args.version})"), encoding="utf-8")
    print(OUT.relative_to(ROOT))


if __name__ == "__main__":
    main()
