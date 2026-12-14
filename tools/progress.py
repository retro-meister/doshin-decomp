"""Render build/progress-map.svg (game code treemap by translation unit) from objdiff's report.json."""

import argparse
import json
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build" / "progress-map.svg"

BG = "#0d1117"
TEXT = "#e6edf3"
MUTED = "#8b949e"
BORDER = "#30363d"

CATEGORIES = ("game", "sdk", "lib")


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


def colour(p):
    if p >= 100:
        return "#3fb950"
    if p <= 0:
        return "#da3633"
    a, b = (138, 42, 38), (210, 153, 34)
    t = p / 100
    return "#%02x%02x%02x" % tuple(round(x + (y - x) * t) for x, y in zip(a, b))


def load_units(report_path):
    report = json.loads(report_path.read_text(encoding="utf-8"))
    units = {cat: [] for cat in CATEGORIES}
    for unit in report["units"]:
        fns = []
        for fn in unit.get("functions", []):
            size = int(fn.get("size", 0))
            if size <= 0:
                continue
            meta = fn.get("metadata", {})
            fns.append({
                "name": meta.get("demangled_name") or fn["name"],
                "size": size,
                "pct": float(fn.get("fuzzy_match_percent", 0.0)),
            })
        if not fns:
            continue
        fns.sort(key=lambda f: f["size"], reverse=True)
        total = sum(f["size"] for f in fns)
        done = sum(f["size"] for f in fns if f["pct"] >= 100)
        units[category_of(unit)].append({
            "name": unit["name"].split("/", 1)[-1],
            "complete": bool(unit.get("metadata", {}).get("complete")),
            "functions": fns,
            "size": total,
            "done": done,
        })
    for lst in units.values():
        lst.sort(key=lambda u: u["size"], reverse=True)
    game = next((c["measures"] for c in report.get("categories", []) if c["id"] == "game"), {})
    units["linked"] = (int(game.get("complete_units", 0)), int(game.get("total_units", 0)))
    return units


def stats(units):
    fns = [f for u in units for f in u["functions"]]
    total = sum(f["size"] for f in fns)
    done = sum(f["size"] for f in fns if f["pct"] >= 100)
    return done, total, sum(1 for f in fns if f["pct"] >= 100), len(fns)


def render(units, title):
    width, pad = 1200, 14
    inner_w = width - 2 * pad
    header_h, tile_h, bottom = 108, 640.0, 14
    total_h = int(header_h + tile_h + bottom)
    game = units["game"]

    g_done, g_total, g_fdone, g_fn = stats(game)
    l_done, l_total, _, _ = stats(units["sdk"] + units["lib"])
    g_pct = g_done / g_total * 100 if g_total else 0
    l_pct = l_done / l_total * 100 if l_total else 0
    linked, unit_count = units["linked"]
    stats_x = pad + round(len(f"{g_pct:.2f}% game matched") * 12.1) + 14

    out = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{total_h}" viewBox="0 0 {width} {total_h}" font-family="ui-monospace,Menlo,Consolas,monospace">',
        f'<rect width="{width}" height="{total_h}" fill="{BG}"/>',
        f'<text x="{pad}" y="34" fill="{TEXT}" font-size="24" font-weight="700">{escape(title)}</text>',
        f'<text x="{pad}" y="62" fill="#3fb950" font-size="20" font-weight="700">{g_pct:.2f}% game matched</text>',
        f'<text x="{stats_x}" y="62" fill="{MUTED}" font-size="14">{g_done:,} / {g_total:,} bytes · {g_fdone:,} / {g_fn:,} functions · {linked} / {unit_count} units linked</text>',
        f'<text x="{pad}" y="88" fill="{MUTED}" font-size="14">Game code by translation unit, sized by bytes · SDK and middleware {l_pct:.2f}%</text>',
    ]
    legend = [("matched", "#3fb950"), ("partial", colour(60)), ("asm", "#da3633")]
    lx = width - pad - 4
    for name, _ in reversed(legend):
        lx -= 20 + len(name) * 7.9 + 16
    for name, col in legend:
        out.append(f'<rect x="{lx:.0f}" y="76" width="14" height="14" rx="2" fill="{col}"/>')
        out.append(f'<text x="{lx + 20:.0f}" y="88" fill="{TEXT}" font-size="13">{name}</text>')
        lx += 20 + len(name) * 7.9 + 16

    labels = []
    for ux, uy, uw, uh, u in squarify([(u["size"], u) for u in game], pad, header_h, inner_w, tile_h):
        pct = u["done"] / u["size"] * 100
        for fx, fy, fw, fh, fn in squarify([(f["size"], f) for f in u["functions"]], ux, uy, uw, uh):
            status = "matched" if fn["pct"] >= 100 else f"{fn['pct']:.1f}%"
            tip = escape(f"{fn['name']}  ·  {u['name']}  ·  {fn['size']:,} bytes  ·  {status}")
            out.append(
                f'<rect x="{fx:.2f}" y="{fy:.2f}" width="{fw:.2f}" height="{fh:.2f}" '
                f'fill="{colour(fn["pct"])}" stroke="{BG}" stroke-width="0.4"><title>{tip}</title></rect>'
            )
        out.append(f'<rect x="{ux:.2f}" y="{uy:.2f}" width="{uw:.2f}" height="{uh:.2f}" fill="none" stroke="{BG}" stroke-width="2"/>')
        name = u["name"].replace("Kyojin/", "").rsplit(".", 1)[0]
        label = f"{name} {pct:.0f}%"
        if uw > 40 and uh > 16:
            fit = int((uw - 8) / 7.2)
            if len(label) > fit:
                label = name[:fit] if fit >= 3 else ""
            if label:
                labels.append(
                    f'<text x="{ux + 4:.2f}" y="{uy + 13:.2f}" fill="#fff" font-size="12" font-weight="700" '
                    f'stroke="{BG}" stroke-width="3" paint-order="stroke">{escape(label)}</text>'
                )
    out.extend(labels)
    out.append(f'<rect x="{pad}" y="{header_h}" width="{inner_w}" height="{tile_h}" fill="none" stroke="{BORDER}" stroke-width="2"/>')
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
    OUT.write_text(render(load_units(report), f"Doshin the Giant ({args.version})"), encoding="utf-8")
    print(OUT.relative_to(ROOT))


if __name__ == "__main__":
    main()
