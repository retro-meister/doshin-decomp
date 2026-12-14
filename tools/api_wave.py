"""Run matching workers on the Claude Messages API (key from .env), one worker per game unit.

usage: uv run --with anthropic tools/api_wave.py --total 29 [--jobs 3] [--model claude-opus-5-5]
                                                 [--units Kyojin/a,Kyojin/b] [--dry-run]
"""
import argparse
import json
import os
import re
import shlex
import subprocess
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build" / "api_wave"
PRICE = {"claude-opus-5-5": (4.0, 20.0, 5.0, 0.20), "claude-sonnet-5-5": (2.0, 10.0, 2.5, 0.10)}
ALLOWED_CMDS = ("python3 tools/fmatch.py", "python3 tools/vtables.py")
MAX_OUT = 14000

TASK = """You are a matching-decompilation worker for the unit {unit} of doshin-decomp, a GameCube decomp of
Doshin the Giant (PAL, GKDP01). The game is C++ built with Metrowerks CodeWarrior GC/1.2.5
(-lang=c++ -O4,p -inline deferred -RTTI on -Cpp_exceptions on -fp_contract on -str reuse,readonly).

Goal: write build/match/{name}/draft.cpp, a C++ source for the whole unit, whose functions compile
byte-identical to the original. Target functions (address order, mangled names, sizes in bytes):
{funcs}

Check with:
  python3 tools/fmatch.py {unit} --all --c build/match/{name}/draft.cpp       (score every function)
  python3 tools/fmatch.py {unit} <symbol> --c build/match/{name}/draft.cpp    (diff one function)
  python3 tools/fmatch.py {unit} <symbol> --asm                               (target disassembly with relocations)
  python3 tools/vtables.py <Class>                                             (exact vtable slot order of a class)
The mangled names must come out exactly (CodeWarrior mangling: method__5ClassFargs).
Data relocations are compared by section+offset, so string literals and tables must be the real ones in the
real order (read them with `--asm` relocations and the unit's data). Declare virtual functions in exactly
the order tools/vtables.py prints.

Context you can read:
- config/GKDP01/symbols.txt has the official names of every symbol (from the retail debug ELF), including
  other methods, vtables (__vt__), RTTI and globals. Mangled method names give you parameter types.
- include/Kyojin/*.hpp and src/Kyojin/*.cpp are matched code with the project's style (node.cpp, stream.cpp).
  libs/dolphin/include has the Dolphin SDK headers (#include <dolphin.h> style as used by the matched files).
- Virtual calls (lwz r12,0(r3); lwz r12,N(r12); mtlr; blrl) use vtable slot N; derive class layouts from offsets.

Rules (strict):
- Declare the classes you need inside draft.cpp (or #include existing include/Kyojin headers). Keep it plausible
  C++ that a 2001 developer would write.
- No comments in the code. No asm. No #pragma. No volatile except for real hardware/interrupt data.
- Under -inline deferred, functions are emitted in REVERSE source order: write the functions in reverse
  address order (highest address first) so the unit could later link as-is.
- You can only write files in build/match/{name}/.
- Budget: about ${cap:.2f}. Work efficiently, prefer many functions at 100% over one perfect hard one.
  Small/simple functions first. Save draft.cpp after each improvement.
- {start}
- Before stopping, write build/match/{name}/notes.md (per-function status, class layouts you inferred, blockers).
  End your final reply with a line: RESULT {unit} <matched>/<total>
"""

TOOLS = [
    {"name": "read_file", "description": "Read a text file from the repo (path relative to repo root). Optional 1-based start line and line count.",
     "input_schema": {"type": "object", "properties": {"path": {"type": "string"}, "start": {"type": "integer"}, "count": {"type": "integer"}},
                      "required": ["path"], "additionalProperties": False}},
    {"name": "grep", "description": "Search the repo with a regex (grep -rnE). Optional path(s) relative to repo root, default: include src config/GKDP01/symbols.txt.",
     "input_schema": {"type": "object", "properties": {"pattern": {"type": "string"}, "path": {"type": "string"}},
                      "required": ["pattern"], "additionalProperties": False}},
    {"name": "write_file", "description": "Write a whole file in build/match/<unit>/ (give just the file name, e.g. draft.cpp or notes.md).",
     "input_schema": {"type": "object", "properties": {"name": {"type": "string"}, "content": {"type": "string"}},
                      "required": ["name", "content"], "additionalProperties": False}},
    {"name": "edit_file", "description": "Replace an exact, unique snippet in a file in build/match/<unit>/.",
     "input_schema": {"type": "object", "properties": {"name": {"type": "string"}, "old": {"type": "string"}, "new": {"type": "string"}},
                      "required": ["name", "old", "new"], "additionalProperties": False}},
    {"name": "run", "description": "Run a matching tool. Allowed prefixes: " + ", ".join(ALLOWED_CMDS) + ". No shell pipes/redirects.",
     "input_schema": {"type": "object", "properties": {"cmd": {"type": "string"}}, "required": ["cmd"], "additionalProperties": False}},
]


def load_env():
    env = dict(os.environ)
    for line in (ROOT / ".env").read_text().splitlines():
        line = line.strip()
        if line and not line.startswith("#") and "=" in line:
            k, v = line.split("=", 1)
            env[k.strip()] = v.strip().strip('"').strip("'")
    return env


def unit_funcs():
    r = json.loads((ROOT / "build/GKDP01/report.json").read_text())
    units = {}
    for u in r["units"]:
        if "/Kyojin/" not in u["name"]:
            continue
        name = u["name"].split("/", 1)[1]
        fs = [f for f in u.get("functions", []) if f.get("fuzzy_match_percent", 0) < 100]
        if fs:
            units[name] = sorted(((int(f.get("metadata", {}).get("virtual_address", 0) or 0), f["name"], int(f.get("size", 0))) for f in fs))
    return units


def cap_for(size):
    return max(2.0, min(6.0, size / 300.0))


def clip(s):
    return s if len(s) <= MAX_OUT else s[:MAX_OUT // 2] + f"\n... [{len(s) - MAX_OUT} chars cut] ...\n" + s[-MAX_OUT // 2:]


class Worker:
    def __init__(self, unit, cap, model, client, log):
        self.unit, self.cap, self.model, self.client, self.log = unit, cap, model, client, log
        self.name = unit.replace("/", "_")
        self.dir = ROOT / "build/match" / self.name
        self.cost = 0.0

    def own(self, name):
        p = (self.dir / name).resolve()
        if p.parent != self.dir.resolve():
            raise ValueError("can only write directly inside build/match/%s/" % self.name)
        return p

    def tool(self, name, a):
        try:
            if name == "read_file":
                p = (ROOT / a["path"]).resolve()
                if ROOT.resolve() not in p.parents or ".env" in p.name or ".git" in p.parts:
                    return "not allowed"
                lines = p.read_text(errors="replace").split("\n")
                s = max(1, a.get("start", 1))
                n = a.get("count", 600)
                return clip("\n".join(f"{i}\t{l}" for i, l in enumerate(lines[s - 1:s - 1 + n], s)))
            if name == "grep":
                paths = shlex.split(a.get("path") or "include src config/GKDP01/symbols.txt")
                for q in paths:
                    if ".." in q or q.startswith("/") or ".env" in q or ".git" in q:
                        return "not allowed"
                r = subprocess.run(["grep", "-rnE", "--exclude=.env", "--exclude-dir=.git", a["pattern"], *paths], cwd=ROOT,
                                   capture_output=True, text=True, timeout=60)
                return clip(r.stdout or r.stderr or "(no matches)")
            if name == "write_file":
                self.own(a["name"]).write_text(a["content"])
                return "written"
            if name == "edit_file":
                p = self.own(a["name"])
                t = p.read_text()
                if t.count(a["old"]) != 1:
                    return f"old snippet found {t.count(a['old'])} times; must be exactly once"
                p.write_text(t.replace(a["old"], a["new"]))
                return "edited"
            if name == "run":
                cmd = a["cmd"].strip()
                if not cmd.startswith(ALLOWED_CMDS) or re.search(r"[;&|<>`$]", cmd):
                    return "not allowed; use one of: " + ", ".join(ALLOWED_CMDS)
                r = subprocess.run(shlex.split(cmd), cwd=ROOT, capture_output=True, text=True, timeout=600)
                return clip((r.stdout + r.stderr).strip() or f"(exit {r.returncode})")
            return "unknown tool"
        except Exception as e:
            return f"error: {e}"

    def price(self, u):
        pi, po, pw, pr = PRICE.get(self.model, PRICE["claude-opus-5-5"])
        return ((u.input_tokens or 0) * pi + (u.output_tokens or 0) * po
                + (u.cache_creation_input_tokens or 0) * pw + (u.cache_read_input_tokens or 0) * pr) / 1e6

    def run(self, prompt):
        msgs = [{"role": "user", "content": prompt}]
        warned = False
        final = ""
        for turn in range(300):
            with self.client.messages.stream(
                model=self.model, max_tokens=32000, tools=TOOLS, messages=msgs,
                output_config={"effort": "high"}, cache_control={"type": "ephemeral"},
            ) as st:
                resp = st.get_final_message()
            self.cost += self.price(resp.usage)
            self.log.write(f"=== turn {turn} cost ${self.cost:.3f}\n")
            msgs.append({"role": "assistant", "content": resp.content})
            texts = [b.text for b in resp.content if b.type == "text"]
            if texts:
                final = texts[-1]
            if resp.stop_reason in ("end_turn", "refusal", "max_tokens") and not any(b.type == "tool_use" for b in resp.content):
                break
            results = []
            for b in resp.content:
                if b.type == "tool_use":
                    out = self.tool(b.name, b.input)
                    self.log.write(f"--- {b.name} {json.dumps(b.input)[:300]}\n{out[:2000]}\n")
                    results.append({"type": "tool_result", "tool_use_id": b.id, "content": out})
            self.log.flush()
            if self.cost >= self.cap:
                break
            if not warned and self.cost >= self.cap * 0.8:
                warned = True
                results.append({"type": "text", "text": "Budget nearly used up: save your best draft.cpp now, write notes.md, then give the RESULT line."})
            msgs.append({"role": "user", "content": results})
        return final


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--total", type=float, required=True)
    ap.add_argument("--jobs", type=int, default=3)
    ap.add_argument("--model", default="claude-opus-5-5")
    ap.add_argument("--units", default="")
    ap.add_argument("--cap", type=float, default=0)
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    ledger = OUT / "ledger.jsonl"
    rows = [json.loads(l) for l in ledger.read_text().splitlines()] if ledger.exists() else []
    spent = sum(r.get("cost", 0) for r in rows)
    done = {r["unit"] for r in rows}

    units = unit_funcs()
    if a.units:
        queue = [u for u in a.units.split(",") if u in units]
    else:
        queue = sorted((u for u in units if u not in done), key=lambda u: sum(s for _, _, s in units[u]))
    capf = (lambda s: a.cap) if a.cap else cap_for
    print(f"spent so far ${spent:.2f}; queue {len(queue)}", flush=True)
    if a.dry_run:
        for u in queue:
            size = sum(s for _, _, s in units[u])
            print(u, len(units[u]), size, f"cap ${capf(size):.2f}")
        return

    import anthropic
    env = load_env()
    client = anthropic.Anthropic(api_key=env["ANTHROPIC_API_KEY"])
    lock = threading.Lock()
    state = {"spent": spent, "reserved": 0.0, "stop": False}

    def work(unit):
        funcs = units[unit]
        size = sum(s for _, _, s in funcs)
        cap = capf(size)
        with lock:
            if state["stop"] or state["spent"] + state["reserved"] + cap > a.total:
                return
            state["reserved"] += cap
        w = Worker(unit, cap, a.model, client, (OUT / f"{unit.replace('/', '_')}.log").open("a"))
        w.dir.mkdir(parents=True, exist_ok=True)
        draft = w.dir / "draft.cpp"
        start = ("A previous attempt is in draft.cpp with notes.md: read the notes first and improve on it."
                 if draft.exists() else "No draft yet: start from the target disassembly (--asm) of the smallest functions.")
        listing = "\n".join(f"  {n}  ({s} bytes)" for _, n, s in funcs)
        t0 = time.time()
        err = ""
        try:
            final = w.run(TASK.format(unit=unit, name=w.name, funcs=listing, cap=cap, start=start))
        except anthropic.APIStatusError as e:
            final, err = "", f"{e.status_code} {e.message}"
        except Exception as e:
            final, err = "", repr(e)
        line = "no draft"
        if draft.exists():
            m = subprocess.run(["python3", "tools/fmatch.py", unit, "--all", "--c", str(draft)], cwd=ROOT, capture_output=True, text=True)
            line = next((l for l in (m.stdout + m.stderr).splitlines()[::-1] if "functions match" in l or "ERROR" in l), "no result")
        rec = {"unit": unit, "cost": round(w.cost, 4), "cap": cap, "secs": int(time.time() - t0), "match": line,
               "error": err, "final": final[-400:]}
        with lock:
            state["reserved"] -= cap
            state["spent"] += w.cost
            with ledger.open("a") as fh:
                fh.write(json.dumps(rec) + "\n")
            print(f"[${state['spent']:.2f}] {unit}: {line} (${w.cost:.2f}, {rec['secs']}s){' ERROR ' + err if err else ''}", flush=True)
            if err and ("credit" in err.lower() or err.startswith(("401", "403"))):
                state["stop"] = True
                print("STOP: " + err, flush=True)

    with ThreadPoolExecutor(max_workers=a.jobs) as ex:
        list(ex.map(work, queue))
    print(f"done; total spent ${state['spent']:.2f}", flush=True)


if __name__ == "__main__":
    main()
