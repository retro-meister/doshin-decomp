"""Live progress dashboard (treemap, SSE updates, match feed) from objdiff's report.json, with Cloudflare Tunnel."""

import argparse
import json
import re
import shutil
import subprocess
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

ROOT = Path(__file__).resolve().parent.parent
TRYCLOUDFLARE_RE = re.compile(r"https://[a-zA-Z0-9-]+\.trycloudflare\.com")
CATEGORIES = [
    ("game", "Game (Kyojin)"),
    ("sdk", "Dolphin SDK · MSL · Runtime · TRK"),
    ("lib", "MusyX · libjpeg · charPipeline"),
]


def category_of(unit):
    cats = unit.get("metadata", {}).get("progress_categories") or []
    for cid, _ in CATEGORIES:
        if cid in cats:
            return cid
    return "lib"


WORKTREES_DIR = Path.home() / ".t3" / "worktrees"
FMATCH_LOG = ROOT / "build" / "live" / "fmatch.jsonl"
MATCHES_FILE = ROOT / "build" / "live" / "matches.json"
ASSIGNMENTS = ROOT / "knowledge" / "assignments.md"


def read_assignments():
    rows = []
    try:
        text = ASSIGNMENTS.read_text(encoding="utf-8")
    except OSError:
        return rows
    for line in text.splitlines():
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) >= 4 and cells[1].startswith("t3/"):
            rows.append({"agent": cells[0], "branch": cells[1], "now": cells[2], "next": cells[3]})
    return rows
ACTIVE_SECONDS = 24 * 3600


def worktree_reports(version):
    try:
        out = subprocess.run(["git", "worktree", "list", "--porcelain"], cwd=ROOT,
                             capture_output=True, text=True, timeout=10).stdout
    except (OSError, subprocess.TimeoutExpired):
        return []
    now = time.time()
    found = []
    for line in out.splitlines():
        if not line.startswith("worktree "):
            continue
        wt = Path(line[9:])
        if wt == ROOT:
            continue
        rep = wt / "build" / version / "report.json"
        try:
            st = rep.stat()
        except OSError:
            continue
        if now - st.st_mtime < ACTIVE_SECONDS:
            found.append((wt, rep, st))
    return found


class StateCache:
    def __init__(self, report):
        self.report = report
        self._cond = threading.Condition()
        self._fp = None
        self._payload = None
        self._version = 0
        self.units = {}
        self.sources = {}
        self._wt = []
        self._wt_at = 0.0
        self._wt_cache = {}
        self._first100 = {}
        try:
            self.matched = json.loads(MATCHES_FILE.read_text(encoding="utf-8"))
            self._seeded = True
        except (OSError, ValueError):
            self.matched = {}
            self._seeded = False

    def worktrees(self):
        if time.time() - self._wt_at > 20:
            self._wt = worktree_reports(self.report.parent.name)
            self._wt_at = time.time()
        return self._wt

    def fingerprint(self):
        parts = []
        for path in (self.report, ASSIGNMENTS, ROOT / ".git" / "HEAD", ROOT / ".git" / "refs" / "heads" / "main", FMATCH_LOG):
            if path.is_file():
                st = path.stat()
                parts.append(f"{st.st_mtime_ns}:{st.st_size}")
        for wt, rep, _ in self.worktrees():
            try:
                st = rep.stat()
                parts.append(f"{wt.name}:{st.st_mtime_ns}")
            except OSError:
                pass
        return "|".join(parts)

    def agent_scores(self):
        best = {}

        def offer(unit, fn, pct, src):
            key = (unit, fn)
            if pct > best.get(key, (-1, None))[0]:
                best[key] = (pct, src)

        for wt, rep, _ in self.worktrees():
            try:
                mt = rep.stat().st_mtime_ns
            except OSError:
                continue
            cached = self._wt_cache.get(rep)
            if not cached or cached[0] != mt:
                try:
                    data = json.loads(rep.read_text(encoding="utf-8"))
                except (OSError, ValueError):
                    continue
                rows = []
                for unit in data.get("units", []):
                    name = unit["name"].split("/", 1)[-1]
                    srcp = unit.get("metadata", {}).get("source_path")
                    for fn in unit.get("functions", []):
                        rows.append((name, fn["name"], fn.get("fuzzy_match_percent", 0.0), str(wt / srcp) if srcp else None))
                cached = (mt, rows)
                self._wt_cache[rep] = cached
            for row in cached[1]:
                offer(*row)
        self._first100 = {}
        self._branches = {}
        if FMATCH_LOG.is_file():
            cutoff = time.time() - ACTIVE_SECONDS
            for line in FMATCH_LOG.read_text(encoding="utf-8", errors="replace").splitlines():
                try:
                    e = json.loads(line)
                except ValueError:
                    continue
                if e.get("ts", 0) < cutoff:
                    continue
                br = e.get("branch")
                if br and e.get("ts", 0) >= self._branches.get(br, {}).get("ts", 0):
                    self._branches[br] = {"ts": e.get("ts", 0), "unit": e.get("unit", "")}
                for fn, pct in (e.get("scores") or {}).items():
                    offer(e.get("unit", ""), fn, float(pct), e.get("src"))
                    if float(pct) >= 100:
                        self._first100.setdefault(e.get("unit", "") + "|" + fn, e.get("ts"))
        return best

    def refresh(self, force=False):
        fp = self.fingerprint()
        if not force and fp == self._fp:
            return False
        try:
            report = json.loads(self.report.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            return False
        units = []
        unit_meta = {}
        sources = {}
        agent = self.agent_scores()
        for unit in report.get("units", []):
            fns = []
            name = unit["name"].split("/", 1)[-1]
            for fn in unit.get("functions", []):
                size = int(fn.get("size", 0))
                if size <= 0:
                    continue
                pct = fn.get("fuzzy_match_percent", 0.0)
                alt = agent.get((name, fn["name"]))
                if alt and alt[0] > pct:
                    pct = alt[0]
                    if alt[1]:
                        sources[(name, fn["name"])] = alt[1]
                fns.append({
                    "n": fn["name"],
                    "d": fn.get("metadata", {}).get("demangled_name") or fn["name"],
                    "s": size,
                    "p": round(pct, 2),
                })
            if not fns:
                continue
            meta = unit.get("metadata", {})
            m = unit.get("measures", {})
            unit_meta[name] = meta.get("source_path")
            units.append({
                "name": name,
                "cat": category_of(unit),
                "complete": bool(meta.get("complete")),
                "src": meta.get("source_path"),
                "fuzzy": round(m.get("fuzzy_match_percent", 0.0), 2),
                "functions": fns,
            })
        now = time.time()
        changed = False
        for u in units:
            for f in u["functions"]:
                if f["p"] < 100:
                    continue
                key = u["name"] + "|" + f["n"]
                if key in self.matched:
                    continue
                ts = self._first100.get(key) or (now if self._seeded else 0)
                self.matched[key] = {"ts": ts, "unit": u["name"], "n": f["n"], "d": f["d"], "s": f["s"]}
                changed = True
        if changed or not self._seeded:
            self._seeded = True
            try:
                MATCHES_FILE.parent.mkdir(parents=True, exist_ok=True)
                MATCHES_FILE.write_text(json.dumps(self.matched), encoding="utf-8")
            except OSError:
                pass
        recent = sorted((m for m in self.matched.values() if m["ts"]), key=lambda m: -m["ts"])[:80]
        cats = []
        for cid, label in CATEGORIES:
            fl = [f for u in units if u["cat"] == cid for f in u["functions"]]
            tot = sum(f["s"] for f in fl)
            cats.append({
                "id": cid,
                "label": label,
                "matched_code": sum(f["s"] for f in fl if f["p"] >= 100),
                "total_code": tot,
                "matched_functions": sum(1 for f in fl if f["p"] >= 100),
                "total_functions": len(fl),
                "complete_units": sum(1 for u in units if u["cat"] == cid and u["complete"]),
                "total_units": sum(1 for u in units if u["cat"] == cid),
                "fuzzy": round(sum(f["s"] * f["p"] for f in fl) / tot, 3) if tot else 0.0,
            })
        by_name = {u["name"]: u for u in units}
        agents = []
        for row in read_assignments():
            info = self._branches.get(row["branch"], {})
            uname = info.get("unit") or ("Kyojin/" + row["now"])
            u = by_name.get(uname)
            fl = u["functions"] if u else []
            agents.append({
                **row,
                "unit": uname,
                "ts": info.get("ts", 0),
                "matched": sum(1 for f in fl if f["p"] >= 100),
                "total": len(fl),
                "complete": bool(u and u["complete"]),
            })
        tm = report.get("measures", {})
        state = {
            "title": "Doshin the Giant (GKDP01)",
            "total": {
                "matched_code": int(tm.get("matched_code", 0)),
                "total_code": int(tm.get("total_code", 0)),
                "complete_code": int(tm.get("complete_code", 0)),
                "matched_functions": int(tm.get("matched_functions", 0)),
                "total_functions": int(tm.get("total_functions", 0)),
            },
            "categories": cats,
            "units": units,
            "matches": recent,
            "agents": agents,
            "updated_at": time.time(),
        }
        payload = json.dumps(state, separators=(",", ":")).encode("utf-8")
        with self._cond:
            self.units = unit_meta
            self.sources = sources
            self._fp = fp
            self._payload = payload
            self._version += 1
            self._cond.notify_all()
        return True

    def get(self):
        with self._cond:
            return self._version, self._payload

    def wait_for_update(self, last_version, timeout=15.0):
        with self._cond:
            if self._version == last_version:
                self._cond.wait(timeout=timeout)
            return self._version, self._payload


def function_detail(cache, unit, func):
    if unit not in cache.units or not re.fullmatch(r"[\w$@.<>,~:-]+", func):
        return None
    asm = None
    asm_path = (ROOT / "build" / "GKDP01" / "asm" / unit).with_suffix(".s")
    if asm_path.is_file() and asm_path.resolve().is_relative_to(ROOT / "build"):
        lines = asm_path.read_text(encoding="utf-8", errors="replace").splitlines()
        start = next((i for i, ln in enumerate(lines) if re.match(rf"\.fn {re.escape(func)},", ln)), None)
        if start is not None:
            end = next((i for i in range(start, len(lines)) if lines[i].startswith(f".endfn {func}")), len(lines) - 1)
            asm = "\n".join(lines[start:end + 1])
    src = None
    src_rel = cache.units.get(unit)
    alt = cache.sources.get((unit, func))
    if alt:
        path = Path(alt).resolve()
        if path.is_file() and path.suffix in (".c", ".cpp") and (path.is_relative_to(ROOT) or path.is_relative_to(WORKTREES_DIR)):
            src = path.read_text(encoding="utf-8", errors="replace")
            src_rel = str(path.relative_to(WORKTREES_DIR)) if path.is_relative_to(WORKTREES_DIR) else str(path.relative_to(ROOT))
    if src is None and src_rel:
        path = (ROOT / src_rel).resolve()
        if path.is_file() and path.is_relative_to(ROOT):
            src = path.read_text(encoding="utf-8", errors="replace")
    return {"unit": unit, "name": func, "asm": asm, "src": src, "src_path": src_rel}


HTML_PAGE = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8" />
<meta name="viewport" content="width=device-width,initial-scale=1" />
<meta name="darkreader-lock" />
<meta name="color-scheme" content="dark" />
<title>doshin-decomp — Live Progress</title>
<style>
  :root { --bg:#0d1117; --panel:#161b22; --border:#30363d; --text:#e6edf3; --muted:#8b949e;
          --matched:#3fb950; --unmatched:#da3633; --accent:#58a6ff; }
  * { box-sizing: border-box; }
  body { margin:0; background:var(--bg); color:var(--text); font:14px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif; }
  header { display:flex; flex-wrap:wrap; align-items:center; justify-content:space-between; gap:12px; padding:16px 20px; border-bottom:1px solid var(--border); background:var(--panel); }
  .title { font-size:18px; font-weight:700; }
  .sub { color:var(--muted); font-size:12px; }
  .stats { display:flex; flex-wrap:wrap; gap:20px; align-items:center; }
  .stat { text-align:right; }
  .stat .val { font-size:18px; font-weight:700; font-variant-numeric:tabular-nums; }
  .stat .lbl { font-size:11px; color:var(--muted); text-transform:uppercase; letter-spacing:.04em; }
  button.pill { color:var(--text); cursor:pointer; font:inherit; font-size:12px; }
  .pill { display:inline-flex; align-items:center; gap:6px; padding:4px 10px; border-radius:999px; font-size:12px; background:#1c2430; border:1px solid var(--border); }
  .dot { width:8px; height:8px; border-radius:50%; background:#56d364; }
  .dot.off { background:#d29922; }
  .bar-wrap { height:6px; background:#1d232c; }
  .bar-fill { height:100%; background:linear-gradient(90deg,#2ea043,#56d364); width:0; transition:width .35s ease; }
  main { display:grid; grid-template-columns:minmax(0,1fr) 340px; gap:16px; padding:16px 20px; max-width:1700px; margin:0 auto; }
  @media (max-width:1000px) { main { grid-template-columns:1fr; } }
  .card { background:var(--panel); border:1px solid var(--border); border-radius:8px; overflow:hidden; }
  .card-head { display:flex; flex-wrap:wrap; align-items:center; justify-content:space-between; gap:8px; padding:10px 14px; border-bottom:1px solid var(--border); font-weight:600; font-size:13px; }
  .legend { display:inline-flex; gap:12px; font-size:12px; color:var(--muted); font-weight:400; }
  .swatch { display:inline-block; width:11px; height:11px; border-radius:2px; margin-right:4px; vertical-align:-1px; }
  button, select { background:#21262d; color:var(--text); border:1px solid var(--border); border-radius:6px; padding:4px 10px; font-size:12px; cursor:pointer; }
  button:hover, select:hover { border-color:var(--accent); }
  #map-wrap { position:relative; width:100%; padding:10px; }
  svg#treemap { width:100%; aspect-ratio:1172/640; display:block; }
  .cell { stroke:#0d1117; stroke-width:.5; cursor:pointer; }
  .cell:hover { stroke:#fff; stroke-width:1.5; }
  svg.spot .cell { opacity:.22; transition:opacity .15s; }
  svg.spot .cell.unit { opacity:.5; }
  svg.spot .cell.hit { opacity:1; stroke:#fff; stroke-width:1.5; }
  .spot-line { stroke:#fff; stroke-width:1; stroke-dasharray:4 4; opacity:.55; pointer-events:none; }
  .spot-box { fill:none; stroke:#fff; stroke-width:2.5; pointer-events:none; animation:spotpulse 1s ease-in-out infinite; }
  @keyframes spotpulse { 0%,100% { stroke-opacity:1; } 50% { stroke-opacity:.35; } }
  .ubox { fill:none; stroke:#0d1117; stroke-width:1.6; pointer-events:none; }
  .ulbl { fill:#fff; font-size:12px; font-weight:700; pointer-events:none; paint-order:stroke; stroke:#0d1117; stroke-width:2.5px; }
  .clbl { fill:var(--text); font-size:12px; font-weight:700; pointer-events:none; }
  .cats { display:grid; grid-template-columns:repeat(3,1fr); gap:1px; background:var(--border); border-top:1px solid var(--border); }
  .catbox { background:var(--panel); padding:10px 14px; }
  .catbox .nm { font-size:12px; color:var(--muted); }
  .catbox .pc { font-size:20px; font-weight:700; font-variant-numeric:tabular-nums; }
  .catbox .dt { font-size:11px; color:var(--muted); }
  .mini { height:4px; background:#1d232c; border-radius:2px; margin-top:6px; overflow:hidden; }
  .mini div { height:100%; background:var(--matched); }
  #tip { position:fixed; pointer-events:none; z-index:99; background:rgba(14,17,22,.96); border:1px solid var(--border); border-radius:6px; padding:8px 10px; font-size:12px; display:none; max-width:460px; box-shadow:0 8px 24px rgba(0,0,0,.45); }
  #tip code { font-size:11px; }
  .side { display:flex; flex-direction:column; gap:16px; }
  .feed { max-height:420px; overflow-y:auto; }
  .feed-item { padding:8px 14px; border-bottom:1px solid var(--border); font-size:12px; }
  .feed-item:last-child { border-bottom:none; }
  .feed-item .msg { font-weight:600; }
  .feed-item .meta { color:var(--muted); font-size:11px; display:flex; justify-content:space-between; }
  .feed-item.match .msg { color:#56d364; }
  .feed-item[data-u] { cursor:pointer; }
  .feed-item[data-u]:hover { background:rgba(255,255,255,.04); }
  .ulist { max-height:420px; overflow-y:auto; }
  .urow { display:grid; grid-template-columns:1fr 56px; gap:6px; padding:5px 14px; font-size:12px; border-bottom:1px solid #21262d; cursor:pointer; }
  .urow:hover { background:#1c222b; }
  .urow .bar { grid-column:1/3; height:3px; background:#1d232c; border-radius:2px; overflow:hidden; }
  .urow .bar div { height:100%; }
  .num { text-align:right; font-variant-numeric:tabular-nums; color:var(--muted); }
  .modal-bg { position:fixed; inset:0; z-index:200; background:rgba(5,8,13,.78); display:none; align-items:center; justify-content:center; padding:20px; }
  .modal-bg.open { display:flex; }
  .modal { width:min(1400px,96vw); height:min(820px,88vh); background:var(--panel); border:1px solid var(--border); border-radius:10px; display:flex; flex-direction:column; overflow:hidden; }
  .modal-head { display:flex; align-items:center; justify-content:space-between; gap:12px; padding:12px 16px; border-bottom:1px solid var(--border); }
  .modal-title { font-family:ui-monospace,SFMono-Regular,monospace; font-weight:700; font-size:13px; word-break:break-all; }
  .modal-body { display:grid; grid-template-columns:1fr 1fr; gap:1px; background:var(--border); flex:1; min-height:0; }
  @media (max-width:900px) { .modal-body { grid-template-columns:1fr; } }
  .pane { background:#0d1117; display:flex; flex-direction:column; min-height:0; }
  .pane-head { padding:8px 12px; background:#161b22; border-bottom:1px solid var(--border); font-size:12px; font-weight:600; color:var(--muted); }
  .pane pre { margin:0; padding:12px; overflow:auto; flex:1; font:12px/1.5 ui-monospace,SFMono-Regular,Menlo,monospace; white-space:pre; }
  .hl { background:#2d333b; display:inline-block; min-width:100%; }
</style>
</head>
<body>
<header>
  <div>
    <div class="title">Doshin the Giant (<code>GKDP01</code>): Live Decomp Progress</div>
    <div class="sub" id="sub">dtk + objdiff · byte-identical DOL target</div>
  </div>
  <div class="stats">
    <div class="stat"><div class="val" id="s-game">—</div><div class="lbl">Game Code Matched</div></div>
    <div class="stat"><div class="val" id="s-funcs">—</div><div class="lbl">Game Functions</div></div>
    <div class="stat"><div class="val" id="s-units">—</div><div class="lbl">Game Units Linked</div></div>
    <button class="pill" id="snd" title="Play a sound when a new function matches"></button>
    <div class="pill"><span class="dot" id="live-dot"></span><span id="live-txt">Live</span></div>
  </div>
</header>
<div class="bar-wrap"><div class="bar-fill" id="bar"></div></div>
<main>
  <section class="card">
    <div class="card-head">
      <span>Function treemap (sized by bytes)</span>
      <span class="legend">
        <span><span class="swatch" style="background:#3fb950"></span>matched</span>
        <span><span class="swatch" style="background:linear-gradient(90deg,#8a2a26,#d29922)"></span>partial (by fuzzy %)</span>
        <span><span class="swatch" style="background:#da3633"></span>asm</span>
      </span>
      <select id="view">
        <option value="all">Everything</option>
        <option value="game" selected>Game only</option>
        <option value="sdk">SDK only</option>
        <option value="lib">Middleware only</option>
      </select>
    </div>
    <div id="map-wrap"><svg id="treemap" preserveAspectRatio="none"></svg></div>
    <div class="cats" id="cats"></div>
  </section>
  <div class="side">
    <section class="card">
      <div class="card-head"><span>Recent matches</span><span class="num" id="m-count"></span></div>
      <div class="feed" id="feed"></div>
    </section>
    <section class="card">
      <div class="card-head"><span>Agents</span><span class="num" id="a-count"></span></div>
      <div class="ulist" id="alist"></div>
    </section>
    <section class="card">
      <div class="card-head"><span>Game units</span><span class="num" id="u-count"></span></div>
      <div class="ulist" id="ulist"></div>
    </section>
  </div>
</main>
<div id="tip"></div>
<div class="modal-bg" id="modal-bg">
  <div class="modal">
    <div class="modal-head"><div class="modal-title" id="m-title"></div><button id="m-close">Close</button></div>
    <div class="modal-body">
      <div class="pane"><div class="pane-head" id="m-asm-head">Target asm</div><pre id="m-asm"></pre></div>
      <div class="pane"><div class="pane-head" id="m-src-head">Source</div><pre id="m-src"></pre></div>
    </div>
  </div>
</div>
<script>
let state = null, focus = null;
const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"]/g, c => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;"}[c]));
const pct = (a, b) => b ? (100 * a / b) : 0;
const fmtK = n => n >= 1024 ? (n / 1024).toFixed(1) + " KB" : n + " B";

function colour(p) {
  if (p >= 100) return "#3fb950";
  if (p <= 0) return "#da3633";
  const t = p / 100, a = [138, 42, 38], b = [210, 153, 34];
  return `rgb(${a.map((v, i) => Math.round(v + (b[i] - v) * t)).join(",")})`;
}

function squarify(items, x, y, w, h) {
  const out = [];
  const total = items.reduce((s, it) => s + it.v, 0);
  if (!items.length || w <= 0 || h <= 0 || total <= 0) return out;
  const scale = w * h / total;
  let rest = items.map(it => ({a: it.v * scale, it})).sort((p, q) => q.a - p.a);
  const worst = (row, side) => {
    const s = row.reduce((t, r) => t + r.a, 0);
    let mx = -Infinity, mn = Infinity;
    for (const r of row) { mx = Math.max(mx, r.a); mn = Math.min(mn, r.a); }
    return Math.max(side * side * mx / (s * s), s * s / (side * side * mn));
  };
  while (rest.length) {
    const side = Math.min(w, h);
    let row = [rest[0]], i = 1;
    while (i < rest.length && worst(row.concat([rest[i]]), side) <= worst(row, side)) { row.push(rest[i]); i++; }
    rest = rest.slice(i);
    const s = row.reduce((t, r) => t + r.a, 0);
    if (w >= h) {
      const cw = s / h; let cy = y;
      for (const r of row) { const ch = r.a / cw; out.push({x, y: cy, w: cw, h: ch, it: r.it}); cy += ch; }
      x += cw; w -= cw;
    } else {
      const rh = s / w; let cx = x;
      for (const r of row) { const c = r.a / rh; out.push({x: cx, y, w: c, h: rh, it: r.it}); cx += c; }
      y += rh; h -= rh;
    }
  }
  return out;
}

function render() {
  if (!state) return;
  const cats = state.categories;
  const game = cats.find(c => c.id === "game");
  $("s-game").textContent = pct(game.matched_code, game.total_code).toFixed(2) + "%";
  $("s-funcs").textContent = `${game.matched_functions} / ${game.total_functions}`;
  $("s-units").textContent = `${game.complete_units} / ${game.total_units}`;
  $("bar").style.width = pct(game.matched_code, game.total_code).toFixed(3) + "%";
  $("sub").textContent = "Updated " + new Date(state.updated_at * 1000).toLocaleTimeString();
  $("cats").innerHTML = cats.map(c => {
    const p = pct(c.matched_code, c.total_code);
    return `<div class="catbox"><div class="nm">${esc(c.label)}</div><div class="pc">${p.toFixed(2)}%</div>
      <div class="dt">${fmtK(c.matched_code)} / ${fmtK(c.total_code)} · ${c.matched_functions}/${c.total_functions} fns · ${c.complete_units}/${c.total_units} units linked · fuzzy ${c.fuzzy.toFixed(2)}%</div>
      <div class="mini"><div style="width:${p}%"></div></div></div>`;
  }).join("");

  const view = $("view").value;
  const svg = $("treemap");
  const W = svg.clientWidth || 1200, H = svg.clientHeight || 600;
  svg.setAttribute("viewBox", `0 0 ${W} ${H}`);
  let units = state.units.filter(u => view === "all" || u.cat === view);
  if (focus) units = units.filter(u => u.name === focus);
  const parts = [];
  const groups = view === "all" && !focus
    ? cats.map(c => ({label: c.label, units: units.filter(u => u.cat === c.id)}))
    : [{label: null, units}];
  const gitems = groups.map(g => ({v: g.units.reduce((s, u) => s + u.functions.reduce((a, f) => a + f.s, 0), 0), g})).filter(x => x.v > 0);
  for (const gr of squarify(gitems, 0, 0, W, H)) {
    let top = gr.y;
    if (gr.it.g.label) { parts.push(`<text class="clbl" x="${gr.x + 4}" y="${gr.y + 13}">${esc(gr.it.g.label)}</text>`); top += 18; }
    const uitems = gr.it.g.units.map(u => ({v: u.functions.reduce((a, f) => a + f.s, 0), u}));
    for (const ur of squarify(uitems, gr.x, top, gr.w, gr.y + gr.h - top)) {
      const u = ur.it.u;
      for (const fr of squarify(u.functions.map(f => ({v: f.s, f})), ur.x, ur.y, ur.w, ur.h)) {
        const f = fr.it.f;
        parts.push(`<rect class="cell" data-u="${esc(u.name)}" data-f="${esc(f.n)}" x="${fr.x.toFixed(1)}" y="${fr.y.toFixed(1)}" width="${Math.max(fr.w, 0).toFixed(1)}" height="${Math.max(fr.h, 0).toFixed(1)}" fill="${colour(f.p)}"/>`);
      }
      parts.push(`<rect class="ubox" x="${ur.x.toFixed(1)}" y="${ur.y.toFixed(1)}" width="${ur.w.toFixed(1)}" height="${ur.h.toFixed(1)}"/>`);
      if (ur.w > 40 && ur.h > 16) {
        const nm = u.name.split("/").pop();
        const tot = u.functions.reduce((a, f) => a + f.s, 0), done = u.functions.filter(f => f.p >= 100).reduce((a, f) => a + f.s, 0);
        let label = `${nm} ${Math.round(pct(done, tot))}%`;
        const fit = Math.floor((ur.w - 8) / 7.2);
        if (label.length > fit) label = fit >= 3 ? nm.slice(0, fit) : "";
        if (label) parts.push(`<text class="ulbl" x="${(ur.x + 4).toFixed(1)}" y="${(ur.y + 13).toFixed(1)}">${esc(label)}</text>`);
      }
    }
  }
  svg.innerHTML = parts.join("");
  if (spot) spotlight(spot[0], spot[1]);

  const gu = state.units.filter(u => u.cat === "game").map(u => {
    const tot = u.functions.reduce((a, f) => a + f.s, 0), done = u.functions.filter(f => f.p >= 100).reduce((a, f) => a + f.s, 0);
    return {u, tot, done, p: pct(done, tot)};
  }).sort((a, b) => a.p - b.p || b.tot - a.tot);
  $("u-count").textContent = `${gu.filter(x => x.u.complete).length}/${gu.length} linked`;
  $("ulist").innerHTML = gu.map(x => `<div class="urow" data-unit="${esc(x.u.name)}">
      <span>${x.u.complete ? "✓ " : ""}${esc(x.u.name.replace(/^Kyojin\//, ""))} <span class="num">${fmtK(x.tot)}</span></span>
      <span class="num">${x.p.toFixed(1)}%</span>
      <div class="bar"><div style="width:${x.p}%;background:${x.u.complete ? "#3fb950" : "#d29922"}"></div></div></div>`).join("");

  const now = Date.now() / 1000;
  const active = state.agents.filter(a => now - a.ts < 1800).length;
  $("a-count").textContent = `${active}/${state.agents.length} active`;
  $("alist").innerHTML = state.agents.map(a => {
    const p = a.total ? 100 * a.matched / a.total : 0, age = now - a.ts;
    const dot = !a.ts ? "#6e7681" : age < 600 ? "#3fb950" : age < 3600 ? "#d29922" : "#6e7681";
    return `<div class="urow" data-unit="${esc(a.unit)}">
      <span><span style="color:${dot}">●</span> <b>${esc(a.agent)}</b> · ${esc(a.unit.replace(/^Kyojin\//, ""))} <span class="num">${a.ts ? ago(a.ts) : "idle"}</span></span>
      <span class="num">${a.matched}/${a.total}</span>
      <div class="bar"><div style="width:${p}%;background:${a.complete ? "#3fb950" : "#d29922"}"></div></div>
      <div class="num" style="grid-column:1/-1;font-size:11px">next: ${esc(a.next)}</div></div>`;
  }).join("");
  const day = Date.now() / 1000 - 86400;
  $("m-count").textContent = `${state.matches.filter(m => m.ts > day).length} in 24h`;
  $("feed").innerHTML = state.matches.length ? state.matches.map(m => `<div class="feed-item match" data-u="${esc(m.unit)}" data-f="${esc(m.n)}">
      <div class="msg">${esc(m.d)}</div>
      <div class="meta"><span>${esc(m.unit.replace(/^Kyojin\//, ""))} · ${m.s} bytes</span><span>${ago(m.ts)}</span></div></div>`).join("")
    : '<div class="feed-item"><div class="meta">No new matches yet</div></div>';
}

function ago(ts) {
  const s = Math.max(0, Date.now() / 1000 - ts);
  if (s < 60) return "just now";
  if (s < 3600) return Math.floor(s / 60) + "m ago";
  if (s < 86400) return Math.floor(s / 3600) + "h ago";
  return new Date(ts * 1000).toLocaleDateString();
}

function findFn(un, fn) {
  const u = state.units.find(x => x.name === un);
  return u ? [u, u.functions.find(f => f.n === fn)] : [null, null];
}

$("treemap").addEventListener("mousemove", ev => {
  const el = ev.target.closest(".cell"), tip = $("tip");
  if (!el) { tip.style.display = "none"; return; }
  const [u, f] = findFn(el.dataset.u, el.dataset.f);
  if (!f) return;
  tip.innerHTML = `<b>${esc(f.d)}</b><br><code>${esc(f.n)}</code><br>${esc(u.name)} · ${f.s} bytes · ${f.p >= 100 ? '<span style="color:#56d364">matched</span>' : f.p.toFixed(1) + "% fuzzy"}`;
  tip.style.display = "block";
  const x = Math.min(ev.clientX + 14, innerWidth - tip.offsetWidth - 8), y = Math.min(ev.clientY + 14, innerHeight - tip.offsetHeight - 8);
  tip.style.left = x + "px"; tip.style.top = y + "px";
});
$("treemap").addEventListener("mouseleave", () => $("tip").style.display = "none");
$("treemap").addEventListener("click", ev => {
  const el = ev.target.closest(".cell");
  if (el) openFn(el.dataset.u, el.dataset.f);
});
let spot = null;
function clearSpot() {
  const svg = $("treemap");
  svg.classList.remove("spot");
  svg.querySelectorAll(".cell.hit, .cell.unit").forEach(c => c.classList.remove("hit", "unit"));
  svg.querySelectorAll(".spot-mark").forEach(e => e.remove());
}
function spotlight(un, fn) {
  clearSpot();
  const svg = $("treemap");
  const cell = [...svg.querySelectorAll(".cell")].find(c => c.dataset.u === un && c.dataset.f === fn);
  if (!cell) return;
  svg.querySelectorAll(".cell").forEach(c => { if (c.dataset.u === un) c.classList.add("unit"); });
  cell.classList.add("hit");
  svg.classList.add("spot");
  const x = +cell.getAttribute("x"), y = +cell.getAttribute("y"), w = +cell.getAttribute("width"), h = +cell.getAttribute("height");
  const cx = x + w / 2, cy = y + h / 2, bw = Math.max(w, 14) + 6, bh = Math.max(h, 14) + 6;
  const [W, H] = svg.getAttribute("viewBox").split(" ").slice(2).map(Number);
  const ns = "http://www.w3.org/2000/svg", mk = (tag, attrs) => { const e = document.createElementNS(ns, tag); for (const k in attrs) e.setAttribute(k, attrs[k]); e.classList.add("spot-mark"); svg.appendChild(e); };
  mk("line", {x1: 0, y1: cy, x2: W, y2: cy, class: "spot-line"});
  mk("line", {x1: cx, y1: 0, x2: cx, y2: H, class: "spot-line"});
  mk("rect", {x: cx - bw / 2, y: cy - bh / 2, width: bw, height: bh, rx: 2, class: "spot-box"});
}
$("feed").addEventListener("mouseover", ev => {
  const el = ev.target.closest(".feed-item[data-u]");
  if (!el) return;
  if (spot && spot[0] === el.dataset.u && spot[1] === el.dataset.f) return;
  spot = [el.dataset.u, el.dataset.f];
  spotlight(spot[0], spot[1]);
});
$("feed").addEventListener("mouseleave", () => { spot = null; clearSpot(); });
$("feed").addEventListener("click", ev => {
  const el = ev.target.closest(".feed-item[data-u]");
  if (el) openFn(el.dataset.u, el.dataset.f);
});
async function openFn(un, fn) {
  const [u, f] = findFn(un, fn);
  if (!f) return;
  $("m-title").textContent = `${f.d}  ·  ${u.name}  ·  ${f.s} bytes  ·  ${f.p >= 100 ? "matched" : f.p.toFixed(1) + "%"}`;
  $("m-asm").textContent = "Loading…"; $("m-src").textContent = "";
  $("modal-bg").classList.add("open");
  try {
    const r = await fetch(`/api/func?unit=${encodeURIComponent(u.name)}&func=${encodeURIComponent(f.n)}`);
    const d = await r.json();
    $("m-asm").textContent = d.asm || "(not found)";
    $("m-src-head").textContent = d.src_path ? "Source: " + d.src_path : "Source";
    if (d.src) {
      const short = f.n.split("__")[0];
      const lines = d.src.split("\n");
      const idx = lines.findIndex(l => l.includes(short + "(") && !/;\s*$/.test(l));
      $("m-src").innerHTML = lines.map((l, i) => i === idx ? `<span class="hl" id="m-hit">${esc(l)}</span>` : esc(l)).join("\n");
      const hit = $("m-hit"); if (hit) hit.scrollIntoView({block: "center"});
    } else $("m-src").textContent = "(no source yet)";
  } catch (e) { $("m-asm").textContent = "Error: " + e; }
}
$("alist").addEventListener("click", ev => {
  const row = ev.target.closest(".urow"); if (!row) return;
  focus = focus === row.dataset.unit ? null : row.dataset.unit;
  if (focus) $("view").value = "game";
  render();
});
$("ulist").addEventListener("click", ev => {
  const row = ev.target.closest(".urow"); if (!row) return;
  focus = focus === row.dataset.unit ? null : row.dataset.unit;
  if (focus) $("view").value = "game";
  render();
});
$("m-close").onclick = () => $("modal-bg").classList.remove("open");
$("modal-bg").onclick = ev => { if (ev.target === $("modal-bg")) $("modal-bg").classList.remove("open"); };
document.addEventListener("keydown", ev => { if (ev.key === "Escape") { $("modal-bg").classList.remove("open"); focus = null; render(); } });
$("view").onchange = () => { focus = null; render(); };
addEventListener("resize", render);

let soundOn = localStorage.getItem("doshin-sound") === "1", actx = null, lastMatched = null;
function sndLabel() { $("snd").textContent = soundOn ? "🔔 Sound on" : "🔕 Sound off"; }
function chime() {
  if (!soundOn) return;
  actx = actx || new AudioContext();
  if (actx.state === "suspended") actx.resume();
  const t0 = actx.currentTime;
  [659.25, 830.61, 987.77, 1318.5].forEach((f, i) => {
    const o = actx.createOscillator(), g = actx.createGain(), t = t0 + i * 0.09;
    o.type = "triangle"; o.frequency.value = f;
    g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(0.18, t + 0.01); g.gain.exponentialRampToValueAtTime(0.001, t + 0.5);
    o.connect(g).connect(actx.destination); o.start(t); o.stop(t + 0.55);
  });
}
$("snd").onclick = () => { soundOn = !soundOn; localStorage.setItem("doshin-sound", soundOn ? "1" : "0"); sndLabel(); chime(); };
document.addEventListener("pointerdown", () => { if (soundOn && !actx) { actx = new AudioContext(); } }, {once: true});
sndLabel();
let lastSse = 0;
function apply(text) {
  state = JSON.parse(text);
  const m = state.categories.find(c => c.id === "game").matched_functions;
  if (lastMatched !== null && m > lastMatched) chime();
  lastMatched = m;
  render();
}
async function poll() {
  try { const r = await fetch("/api/state", {cache: "no-store"}); apply(await r.text()); } catch (e) {}
}
function connect() {
  const es = new EventSource("/events");
  es.onmessage = ev => { lastSse = Date.now(); $("live-dot").className = "dot"; $("live-txt").textContent = "Live"; apply(ev.data); };
  es.onerror = () => { $("live-dot").className = "dot off"; $("live-txt").textContent = "Polling"; };
}
$("live-dot").className = "dot off"; $("live-txt").textContent = "Connecting";
poll().then(connect);
setInterval(() => { if (Date.now() - lastSse > 20000) { $("live-dot").className = "dot off"; $("live-txt").textContent = "Polling"; poll(); } }, 5000);
</script>
</body>
</html>
"""


def make_handler(cache):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, fmt, *args):
            return

        def send_body(self, body, ctype):
            self.send_response(200)
            self.send_header("Content-Type", ctype)
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            parsed = urlparse(self.path)
            path = parsed.path
            if path in ("/", "/index.html"):
                self.send_body(HTML_PAGE.encode("utf-8"), "text/html; charset=utf-8")
            elif path == "/api/state":
                self.send_body(cache.get()[1], "application/json")
            elif path == "/api/func":
                qs = parse_qs(parsed.query)
                info = function_detail(cache, (qs.get("unit") or [""])[0], (qs.get("func") or [""])[0])
                if info is None:
                    self.send_error(404)
                    return
                self.send_body(json.dumps(info).encode("utf-8"), "application/json")
            elif path == "/events":
                self.send_response(200)
                self.send_header("Content-Type", "text/event-stream")
                self.send_header("Cache-Control", "no-cache, no-transform")
                self.send_header("Content-Encoding", "identity")
                self.send_header("X-Accel-Buffering", "no")
                self.end_headers()
                last, payload = cache.get()
                try:
                    self.wfile.write(b"data: " + payload + b"\n\n")
                    self.wfile.flush()
                    while True:
                        ver, payload = cache.wait_for_update(last)
                        if ver != last:
                            last = ver
                            self.wfile.write(b"data: " + payload + b"\n\n")
                        else:
                            self.wfile.write(b": keepalive\n\n")
                        self.wfile.flush()
                except OSError:
                    return
            else:
                self.send_error(404)

    return Handler


def start_watcher(cache, interval):
    def loop():
        while True:
            time.sleep(interval)
            try:
                cache.refresh()
            except Exception:
                pass

    threading.Thread(target=loop, daemon=True).start()


def start_cloudflared(port, tunnel_name=None):
    exe = shutil.which("cloudflared")
    if not exe:
        raise SystemExit("cloudflared not found on PATH (brew install cloudflared)")
    cmd = (
        [exe, "tunnel", "run", tunnel_name]
        if tunnel_name
        else [exe, "tunnel", "--no-autoupdate", "--url", f"http://127.0.0.1:{port}"]
    )
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)

    def pump():
        announced = False
        for line in proc.stdout:
            if not announced:
                m = TRYCLOUDFLARE_RE.search(line)
                if m:
                    print(f"Public URL: {m.group(0)}", flush=True)
                    announced = True

    threading.Thread(target=pump, daemon=True).start()
    return proc


def main():
    parser = argparse.ArgumentParser(description="Serve the live progress dashboard (optionally via Cloudflare Tunnel).")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8766)
    parser.add_argument("--version", default="GKDP01")
    parser.add_argument("--interval", type=float, default=2.0, help="report.json poll interval (s)")
    parser.add_argument("--tunnel", action="store_true", help="Expose via a cloudflared quick tunnel (trycloudflare.com)")
    parser.add_argument("--tunnel-name", help="Run a named cloudflared tunnel instead of a quick tunnel")
    args = parser.parse_args()

    report = ROOT / "build" / args.version / "report.json"
    if not report.is_file():
        raise SystemExit(f"{report} not found; run ninja first")
    cache = StateCache(report)
    cache.refresh(force=True)
    start_watcher(cache, args.interval)

    server = ThreadingHTTPServer((args.host, args.port), make_handler(cache))
    server.daemon_threads = True
    print(f"Local URL:  http://{args.host}:{args.port}", flush=True)
    tunnel = start_cloudflared(args.port, args.tunnel_name) if args.tunnel or args.tunnel_name else None
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
        if tunnel is not None:
            tunnel.terminate()
            try:
                tunnel.wait(timeout=3)
            except subprocess.TimeoutExpired:
                tunnel.kill()


if __name__ == "__main__":
    main()
