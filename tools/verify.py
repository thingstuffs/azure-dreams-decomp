#!/usr/bin/env python3
"""Verify one candidate C file for one row, or build the whole baseline.

overlay rows : the per-row scorer (tools/gate/aligned_score.py, run in the build_ovl/ view root)
               against the retail slice (exact / aligned distance / residue class), through this
               tree's toolchain, compiled in a temp dir.
slus rows    : compile the TU through the same three-step pipeline cc.sh uses (gcc -S ->
               ccproc -> maspsx+as) with the pinned include root (raw/include) and compare the
               object hash with the pinned TU's object (bit-reproducible).  SLUS is byte-exact by
               its SHA-1 gate (tools/build/build_slus.sh), so the pinned object is the reference.

    python3 tools/verify.py town/func_800A0284 cand.c [--regions]
    python3 tools/verify.py --baseline [--workers 6] [--container town] [--limit 50]
    python3 tools/verify.py --rebaseline-slus slus/w_8005A1D0[,slus/...] [--dry-run]

slus re-baseline (fidelity step 4, 2026-09-24): the slus reference (ledger/cache/slus_obj.json +
slus_dis/<tu>.txt) is built ONCE from raw/ at the registered recipe, so it goes stale when a slus row's
text or recipe changes on purpose (slus/w_8005A1D0: a .word paste landed as C at 2.7.2-cdk reads
`length-drift` although the SLUS SHA-1 gate matches; every change of a slus row's recipe
does the same).  `rebaseline_slus(ids)` re-derives the reference of the NAMED rows only, from the LANDED
src/slus text at the LANDED recipe, and only when the SLUS gate has proven exactly that object:
  1. the last ledger/gate_slus.jsonl record is MATCH, built the pinned recipe (`recipe_vs_pinned`
     identical and its recipe_sha256 = sha256 of ledger/splits/slus.build.ninja);
  2. build_slus/build.ninja is the pinned recipe and its cc edge for the TU carries the row's cell/flags;
  3. the gated object build_slus/build/src/<tu>.o is older than the image's sha1 stamp (.ok): the
     sha1 check ran on an image linked from it;
  4. the object compiled now from src/ at the row's recipe (compile_slus, include/) has the same
     disassembly (objdump -d -r lines) as the gated object - so the reference is what the gate linked.
Any failed check refuses that row and writes nothing for it.  The cache entry keeps `src_sha` (the
raw text's, as --baseline writes it) and gains `rebaselined` {at, cfg, clean_sha, gate_at}; the
object sha stored is compile_slus's (what verify_slus compares candidates against).  ledger/baseline.jsonl
is not touched (it records raw/).  Existing callers see no change unless a row is re-baselined.
"""
import argparse, json, os, re, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from common import ROOT, RAW, LEDGER, CACHE, NICE, rows, read_jsonl, append_jsonl, write_jsonl, sha_file, raw_path

MASPSX = ROOT / "tools/maspsx/maspsx.py"
VENV_PY = ROOT / ".venv/bin/python"
CCPROC = ROOT / "tools/build/ccproc.py"
COMPILERS = ROOT / "toolchain/compilers"

execute = subprocess.run          # tools/typing/compile_memo.py puts its remembered steps here


def _env():
    env = dict(os.environ)
    env.pop("AZURE_MASPSX", None); env.pop("AZURE_MASPSX_COMPANION", None)
    return env

# ---------------------------------------------------------------- overlay rows
# `\)` may be followed by K&R parameter declarations (`u8 key; s8 *out;`) before the body (round 93, town/func_800BAE88)
KR_DECLS = r"(?:\s*[A-Za-z_][^;{}()]*(?:\([^;{}]*\)[^;{}()]*)?;)*"
DEF_SYM = re.compile(r"^[ \t]*[A-Za-z_][A-Za-z0-9_ \*]*?\b\**(func_[0-9A-F]{8})\s*\([^;{]*\)" + KR_DECLS + r"\s*\{", re.M)

def normalise_definition(row, cfile):
    """A few upstream rows define their function under a stale rowbase name (e.g. the true-space
    name before a base correction).  The scorer is keyed on the row symbol, and an identifier
    rename is byte-neutral, so score a copy whose definition carries the row symbol."""
    text = Path(cfile).read_text(errors="replace")
    defs = DEF_SYM.findall(text)
    # A carved row may retain an unbound BODY token, or a true-name definition
    # outside a proven rowbase region. The scorer requests the stable row symbol.
    # This changes a temporary C copy only; placement remains independently gated.
    symbol = row.get("func") or ""
    placeholder = "FUNC_" + symbol[5:].upper() + "_BODY" if symbol.startswith("func_") else ""
    body_def = re.search(r"^[ \t]*[A-Za-z_][A-Za-z0-9_ \t*]*?\b" + re.escape(placeholder) + r"\s*\([^;{]*\)" + KR_DECLS + r"\s*\{", text, re.M) if placeholder else None
    other = None
    if body_def and not defs and not re.search(r"^\s*#\s*define\s+" + re.escape(placeholder) + r"\b", text, re.M):
        other = placeholder
    elif row.get("placement") == "unproven" and len(set(defs)) == 1 and row.get("true_name") in defs:
        other = row["true_name"]
    if other and not re.search(r"\b" + re.escape(symbol) + r"\b", text):
        tokens = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\b' + re.escape(other) + r'\b', re.S)
        tmp = Path(tempfile.mkdtemp()) / Path(cfile).name
        tmp.write_text(tokens.sub(lambda m: symbol if m[0] == other else m[0], text))
        return tmp
    if not defs or row["func"] in defs or (row.get("true_name") and row["true_name"] in defs):
        return cfile
    # a data row (`const T func_X __attribute__((section(".text.func_X")))`) or a row that names
    # itself in an asm string already carries its symbol: renaming the file's helper function onto
    # it would only manufacture "redeclared as different kind of symbol"
    if re.search(r"\b" + re.escape(row["func"]) + r"\b", text) or (row.get("true_name") and re.search(r"\b" + re.escape(row["true_name"]) + r"\b", text)):
        return cfile
    if len(set(defs)) != 1:
        return cfile
    other = defs[0]
    tmp = Path(tempfile.mkdtemp()) / Path(cfile).name
    tmp.write_text(re.sub(r"\b" + re.escape(other) + r"\b", row["func"], text))
    return tmp

_CANON = None; _CANON_MTIME = None
def canonical_spelling(cfile):
    """Names are an alias layer (config/names.tsv, applied by tools/apply_names.py).  The scorer is
    keyed on func_<addr> symbols, so a file whose DEFINITION carries a readable name is scored from a
    temporary copy that spells that one identifier as its func_<addr> original.  References to other
    renamed functions are left as written: the pipeline canonicalises them (tools/ccproc.py in the
    gate, match.py in the scorer), which is what makes the rename byte-neutral for real."""
    global _CANON, _CANON_MTIME
    p = ROOT / "config" / "names.tsv"
    stamp = (p.stat().st_mtime_ns, p.stat().st_size) if p.exists() else None
    if _CANON is None or stamp != _CANON_MTIME:       # the table grows while tools/apply_names.py runs
        table = {}
        if p.exists():
            for raw in p.read_text(errors="replace").splitlines():
                cols = raw.split("#", 1)[0].rstrip().split("\t")
                if len(cols) >= 3 and cols[1].strip() and cols[2].strip() and cols[2].strip() != cols[1].strip():
                    if len(cols) > 3 and cols[3].strip().startswith('copy_of='):
                        continue  # placed copy: its canonical row binds the name
                    table[cols[2].strip()] = cols[1].strip()
        _CANON, _CANON_MTIME = table, stamp           # one atomic swap: verify runs in worker threads
    canon = _CANON
    if not canon:
        return cfile
    text = Path(cfile).read_text(errors="replace")
    # only the identifiers this file DEFINES: references stay renamed and are canonicalised inside the
    # pipeline (tools/ccproc.py in the gate, match.py in the scorer), so the scorer proves what the gate links
    hit = [n for n in canon if n in text and re.search(r"^[ \t]*[A-Za-z_][A-Za-z0-9_ \*]*?\b\**" + re.escape(n) + r"\s*\([^;{]*\)" + KR_DECLS + r"\s*\{", text, re.M)]
    if not hit:
        return cfile
    pat = re.compile(r"\b(" + "|".join(re.escape(n) for n in hit) + r")\b")
    new = pat.sub(lambda m: canon[m.group(1)], text)
    if new == text:
        return cfile
    tmp = Path(tempfile.mkdtemp()) / Path(cfile).name
    tmp.write_text(new)
    return tmp

def verify_overlay(row, cfile, regions=False, include_root=None, diff=False, *, scorer_root=None):
    env = _env()
    # the include root is passed as a USER include directory (-I), exactly as the window gate's
    # cc.sh does; C_INCLUDE_PATH would make it a system header and GCC then tolerates
    # redefinitions the gate rejects
    # match.py puts its ROOT/include before config flags as -I.  Mark that same
    # directory -isystem so GCC drops the earlier -I occurrence; the explicit
    # tree then wins for both quoted and angle includes.  -iquote also puts it
    # ahead of the fallback for quoted project headers.
    inc = Path(include_root).resolve() if include_root is not None else None
    # A caller proving shared-header overlays can supply a private exported
    # view whose include/ is exactly its snapshot. Older CDK preprocessors do
    # not consistently demote an earlier -I when it is repeated as -isystem.
    scorer_root = Path(scorer_root).resolve() if scorer_root is not None else gate_root(False)
    cfg = row["cfg"] + (f" -isystem{scorer_root / 'include'} -iquote{inc} -I{inc}" if inc is not None else "")
    cfile = normalise_definition(row, canonical_spelling(cfile))   # a renamed DEFINITION is scored under its func_ symbol; references are canonicalised inside the pipeline
    cmd = NICE + ["python3", "tools/aligned_score.py", "--func", row["func"],
                  "--overlay", row["container"], "--configs", cfg]
    cmd += ["--diff", str(cfile)] if diff else ["--regions", str(cfile)] if regions else ["--summary-json", str(cfile)]
    t0 = time.time()
    try:
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=900, cwd=scorer_root, env=env)
    except subprocess.TimeoutExpired:
        return {"status": "TIMEOUT", "exact": False, "secs": round(time.time() - t0, 2)}
    secs = round(time.time() - t0, 2)
    if regions or diff:
        return {"status": "diff" if diff else "regions", "text": r.stdout, "secs": secs}
    rec = None
    for line in reversed(r.stdout.splitlines()):
        try: j = json.loads(line)
        except json.JSONDecodeError: continue
        if str(j.get("schema", "")).endswith("aligned-score.v1"): rec = j; break
    if rec is None:
        return {"status": "HARNESS-ERROR", "exact": False, "secs": secs, "err": (r.stderr or r.stdout)[-300:]}
    best = (rec["results"][0] or {}).get("best") or {}
    if not best:
        return {"status": "NO-BEST", "exact": False, "secs": secs, "err": json.dumps(rec["results"][0])[:300]}
    al = best.get("aligned") or {}; lw = best.get("length_words") or {}; rs = best.get("residue") or {}
    return {"status": best.get("build_status") or "ok", "exact": bool(best.get("exact")),
            "subs": al.get("substitutions"), "indels": al.get("indels"), "total": al.get("total"),
            "gen_words": lw.get("generated"), "tgt_words": lw.get("target"),
            "class": rs.get("class"), "signals": rs.get("signals"), "secs": secs,
            "err": (best.get("error") or None)}

# ---------------------------------------------------------------- data/composite object baseline
# Use the production compiler and rodata mini-link, not the instruction scorer.
def verify_data(row, cfile, include_root=None):
    from overlay_data_baseline import measure_object_row
    if include_root is not None and Path(include_root).resolve() != ROOT / "include":
        return {"status": "failed", "exact": False, "err": "data baseline requires production headers"}
    return measure_object_row(row, cfile, gate_root(False, measure_switch=row.get('data_kind') == 'jump_table'))

# ---------------------------------------------------------------- window-gate fallback
# The per-row scorer compiles one function in isolation and slices the row's extent; a few row
# shapes it cannot measure are still proven by the window gate (the only compile authority):
# rows whose .text carries a data prefix under the true-name symbol, and data rows written as C.
# For a text that lives in raw/ (baseline) or src/ (reverify) the row's window can be gated
# directly through a view root over that tree.
_ROOTS = {}
_GATE_CACHE = {}
def gate_root(raw: bool, *, measure_switch=False) -> Path:
    """build_ovl/ (over src/) or build_ovl_raw/ (over raw/).  Created when missing; never rebuilt
    here, because verify runs concurrently (campaign workers, gates) and mk_ovl_root.sh replaces
    the tools copy.  Rebuild explicitly: `bash tools/build/mk_ovl_root.sh` / `RAW=1 bash ...`."""
    if raw:
        raise ValueError("raw baseline gate retired; use the release archive in an isolated historical checkout")
    b = ROOT / "build_ovl"
    if raw not in _ROOTS:
        if not (b / "tools/aligned_score.py").exists() or not (b / "overlays/dungeon/overlay_first_pass_results.json").exists():
            env = dict(os.environ); env["RAW"] = "1" if raw else "0"
            cmd = ["bash", str(ROOT / "tools/build/mk_ovl_root.sh")]
            if measure_switch:
                cmd.append("--for-switch-measurement")
            subprocess.run(cmd, env=env, capture_output=True, text=True, check=True)
        _ROOTS[raw] = b
    return b

def gate_window(row, raw: bool):
    """Run the row's window gate over raw/ (raw=True) or src/ -> ('MATCH'|'NO MATCH'|'ERROR', detail)."""
    yaml = row.get("gate_config")
    if not yaml or row["kind"] != "overlay":
        return "ERROR", "row has no gate window"
    key = (raw, Path(yaml).name)
    if key in _GATE_CACHE:
        return _GATE_CACHE[key]
    b = gate_root(raw)
    res = ("ERROR", "")
    for attempt in range(2):
        r = subprocess.run(NICE + ["python3", "tools/overlay_local_gate.py", "--config", "config/overlays/" + Path(yaml).name, "--clean"],
                           cwd=b, capture_output=True, text=True, timeout=3600)
        out = (r.stdout + r.stderr).strip().splitlines()
        last = next((l for l in reversed(out) if l.startswith(("MATCH", "NO MATCH"))), None)
        if last is not None:
            res = ("MATCH" if last.startswith("MATCH") else "NO MATCH", last[:200]); break
        res = ("ERROR", (out[-1] if out else "")[:200].replace(str(ROOT), "<repo>"))
    _GATE_CACHE[key] = res
    return res

def window_lock(yaml_name, raw=False):
    """A cross-process lock for one window's build dir (fcntl.flock on build_ovl/work/<window>.lock): the
    campaign workers, the sweeps, promote.py and gate_all all compile the same window from src/."""
    import fcntl
    class _L:
        def __init__(self, p): self.p = p; self.f = None
        def __enter__(self):
            self.p.parent.mkdir(parents=True, exist_ok=True); self.f = open(self.p, "w"); fcntl.flock(self.f, fcntl.LOCK_EX); return self
        def __exit__(self, *a):
            fcntl.flock(self.f, fcntl.LOCK_UN); self.f.close()
    return _L(gate_root(raw) / "work" / f"{yaml_name}.lock")

def run_window_gate(yaml_name, raw=False):
    """One uncached run of the window gate -> ('MATCH'|'NO MATCH'|'ERROR', detail). Caller holds the lock."""
    b = gate_root(raw)
    r = subprocess.run(NICE + ["python3", "tools/overlay_local_gate.py", "--config", "config/overlays/" + yaml_name, "--clean"],
                       cwd=b, capture_output=True, text=True, timeout=3600)
    out = (r.stdout + r.stderr).strip().splitlines()
    last = next((l for l in reversed(out) if l.startswith(("MATCH", "NO MATCH"))), None)
    if last is None:
        return "ERROR", (out[-1] if out else "")[:200].replace(str(ROOT), "<repo>")
    return ("MATCH" if last.startswith("MATCH") else "NO MATCH"), last[:200]

_ROWBASE = None
def _rowbase():
    """The build_ovl copy of rowbase.py, loaded BY PATH: tools/gate's copy resolves its own ROOT to
    tools/, so its config/overlays lookup silently finds nothing.  Loaded lazily so importing this module stays cheap."""
    global _ROWBASE
    if _ROWBASE is None:
        import importlib.util
        spec = importlib.util.spec_from_file_location("azure_rowbase_verify", ROOT / "build_ovl/tools/rowbase.py")
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        _ROWBASE = mod
    return _ROWBASE

def needs_gate(row):
    """Does landing this row have to pay for a window gate?

    The per-row scorer links every row at its true base whenever a rowbase record covers it, of ANY
    confidence (rowbase.link_vram, owner decision C).  The window gate is stricter: it links at the
    true base only when the row has a registered `true_name` AND its rowbase region is `proven`
    (overlay_local_gate._rowbase_proven_delta); otherwise it links the row at its synthetic address.
    So the two agree only when BOTH hold, and any row where they disagree can be scorer-exact and
    wrong in the window -- its own internal `j` words resolve against a different base.

    The old test was `not true_name` alone.  That was right while every recorded region was proven,
    and wrong the moment a row was landed against a `solved` one: on 2026-09-22 fifteen rows landed
    that way (true_name registered, region still `solved`), the gate kept linking them synthetic,
    and four dungeon windows went NO MATCH -- the same failure mode `needs_gate` exists to catch,
    displaced by one step.  Promoting the regions fixed all four, but the landing should have
    refused to be cheap about it.

    A mismatched `true_name` inside a proven region is the gate's WINDOW-LINK DIVERGENCE abort;
    gate it too, so it is caught at landing rather than by the next unrelated run.  Unknown family,
    missing foff or an unreadable rowbase table all fall through to True: a whole-overlay window
    such as town_scene takes minutes, but never as long as a wrong landing.

    Single source of truth for this predicate: promote.needs_gate and verify.gate_candidate both
    call this function (promote.py imports it from here) so the landing check and the ad-hoc
    `verify.py --gate` check can never drift apart again (2026-09-22: they did, briefly -- see
    tools/tests/test_verify_gate_candidate.py)."""
    if row["kind"] != "overlay":
        return False
    true_name = row.get("true_name")
    if not true_name or row.get("foff") is None:
        return True
    try:
        delta = _rowbase().delta_for(row["container"], int(row["foff"]), proven_only=True)
    except Exception:
        return True
    if delta is None:
        return True                                   # region absent or only `solved`: gate links synthetic
    return true_name != "func_%08X" % (int(row["foff"]) + delta)

def gate_candidate(row, cfile):
    """Prove a candidate through the row's window(s): the candidate replaces the row's src/ text under the
    window lock, the gate runs, the text is restored.  The per-row scorer links every row at its true base
    whenever ANY rowbase record covers it; the window gate links there only when the row ALSO has a
    registered `true_name` AND its region is `proven` (needs_gate above -- the same predicate promote.py
    uses to decide whether landing pays for this gate).  Skipping on `true_name` alone was stale: a row
    landed against a `solved` region is scorer-exact at its true base while the window still links it
    synthetic, so its own internal `j` words resolve against the wrong address (2026-09-22).  Returns
    {"gate": ..., "windows": [...], "detail": ...}."""
    from common import covering_windows, clean_path
    if row["kind"] != "overlay" or not row.get("gate_config"):
        return {"gate": "n/a"}
    if not needs_gate(row):
        # the scorer links this row where the gate does (true_name registered AND region proven): the window adds nothing but minutes
        return {"gate": "not needed: true_name registered AND rowbase region proven (scorer and gate agree)"}
    wins = {Path(row["gate_config"]).name}
    for w in covering_windows(row["container"], row["foff"], row["size"]):
        n = Path(w[0]).name
        if n.endswith(".yaml"): wins.add(n)
    wins = sorted(wins)
    cp = clean_path(row); before = cp.read_text(errors="replace") if cp.exists() else raw_path(row).read_text(errors="replace")
    cand = Path(cfile).read_text(errors="replace")
    locks = [window_lock(w) for w in wins]
    for l in locks: l.__enter__()
    try:
        cp.parent.mkdir(parents=True, exist_ok=True); cp.write_text(cand)
        try:
            for w in wins:
                res, detail = run_window_gate(w)
                if res != "MATCH":
                    return {"gate": res, "window": w, "windows": wins, "detail": detail}
        finally:
            # restore only what WE put there: a landing that runs while this lane gates
            # (LAND_ISOLATED=1, docs/LANE_KIT.md) can have written a newer text into this row
            # through apply_candidates/sweep, and blindly restoring `before` would revert it
            if cp.read_text(errors="replace") == cand:
                cp.write_text(before)
    finally:
        for l in reversed(locks): l.__exit__(None, None, None)
    return {"gate": "MATCH", "windows": wins}

def gate_fallback(row, rec, raw: bool):
    """Scorer said not exact: consult the window gate; a MATCH proves the row's current text."""
    if rec.get("exact") is True or row["kind"] != "overlay" or not row.get("gate_config"):
        return rec
    res, detail = gate_window(row, raw)
    rec = dict(rec, scorer_exact=rec.get("exact"), scorer_class=rec.get("class"), scorer_total=rec.get("total"),
               gate=res, window=Path(row["gate_config"]).stem.replace(".overlay", ""))
    if res == "MATCH":
        rec.update(exact=True, proof="window-gate", err=None)
    return rec

# ---------------------------------------------------------------- slus rows
def postprocess_slus(assembly, names_only=False, root=None):
    """Use the same canonical names as the exported production ccproc entry point."""
    cmd = [sys.executable, str(CCPROC), "--names-tsv", str(Path(ROOT if root is None else root) / "config/names.tsv")]
    if names_only:
        cmd.append("--names-only")
    r = execute(cmd, input=assembly, capture_output=True, text=True, env=_env())
    if r.returncode:
        raise ValueError("ccproc: " + (r.stderr or r.stdout)[-300:])
    return r.stdout


def compile_slus(row, cfile, outdir, include_root=None):
    inc = Path(include_root).resolve() if include_root else ROOT / "include"
    # round 78: a CURRENT text (anything but the frozen raw/ file) compiles against the live include/, as the SLUS
    # build does.  The raw/include default made 182 SLUS rows fail to compile at all (m2c_compat.h and the
    # include/shared/ type headers are not in the frozen snapshot); measured over all 884 SLUS rows: live include
    # 884 exact, frozen include 702, no row exact only with the frozen one.
    if include_root is None and Path(cfile).resolve() != raw_path(row).resolve():
        inc = ROOT / "include"
    # compile from the source's own directory by basename: the ELF FILE symbol records the path
    # as given, and the object hash must not depend on where the candidate lives
    from slus_module_context import compilation_source, membership
    try:
        historical = Path(cfile).resolve() == raw_path(row).resolve()
        module = None if historical else membership(row)
        if include_root is None and Path(cfile).resolve() != raw_path(row).resolve() and membership(row):
            inc = ROOT / "include"
        cfile = compilation_source(row, cfile, outdir)
    except (OSError, ValueError) as exc:
        return None, "module context: " + str(exc)
    obj, error = _compile_slus_source(row, cfile, outdir, inc)
    if not error and module and module.get("data_pieces"):
        from slus_data_pieces import apply_data_pieces
        try:
            apply_data_pieces(obj, module)
        except (OSError, ValueError) as exc:
            return None, "data pieces: " + str(exc)
    return obj, error


def _compile_slus_source(row, cfile, outdir, inc, root=ROOT):
    """Compile one already-selected physical source, without context recursion."""
    root = Path(root)
    cfile = Path(cfile)
    outdir = Path(outdir).resolve()
    outdir.mkdir(parents=True, exist_ok=True)
    cc_dir = COMPILERS / f"gcc-{row['cell']}"
    s_path = outdir / "a.s"; o_path = outdir / "a.o"
    gcc = [str(cc_dir / "gcc"), f"-B{cc_dir}/", "-S", "-O2", "-I", str(inc)] + row["flags"].split() + ["-w", cfile.name, "-o", str(s_path)]
    r = execute(NICE + gcc, capture_output=True, text=True, cwd=cfile.parent, env=_env())
    if r.returncode != 0:
        return None, "gcc: " + (r.stderr or r.stdout)[-300:]
    asflags = (row.get("row_asflags") or "").split()
    try:
        processed = postprocess_slus(s_path.read_text(), root=root)
    except ValueError as exc:
        return None, str(exc)
    (Path(outdir) / "a.proc.s").write_text(processed)
    command = [str(VENV_PY), str(MASPSX), "--aspsx-version=2.79", "--dont-force-G0",
               "--run-assembler", "--gnu-as-path=mipsel-linux-gnu-as", f"-I{root / 'include'}", f"-I{inc}",
               "-EL", "-march=r3000", "-G8", *asflags, "-o", str(o_path)]
    r = execute(command, input=processed, capture_output=True, text=True, cwd=root, env=_env())
    if r.returncode != 0 or not o_path.exists():
        return None, "as: " + (r.stderr or r.stdout)[-300:]
    return o_path, None


def compile_slus_units(row, cfile, outdir, include_root=None, root=ROOT):
    """Compile every physical stream of a logical row and check full TU coverage.

    Each result retains the row's function subset and the owner's recipe. This
    establishes emitted ownership only; genuine-ASPSX and linked retail gates
    remain separate requirements. No caller may infer byte equality from this.
    """
    from slus_module_context import compilation_sources, fingerprint, modules
    from slus_partitions import check_emitted, read_aliases
    from fidelity.objread import read_elf
    root = Path(root).resolve()
    outdir = Path(outdir).resolve()
    raw = root / "raw/slus" / Path(row["c_path"]).name
    historical = Path(cfile).resolve() == raw.resolve()
    try:
        before = None if historical else fingerprint(row, root)
        candidate_sha = sha_file(cfile)
        units = compilation_sources(row, cfile, outdir, root)
        context = any(unit["role"] in ("module", "remainder") for unit in units)
        if context and include_root is not None and Path(include_root).resolve() != root / "include":
            raise ValueError("module compilation requires current shared headers")
        inc = Path(include_root).resolve() if include_root else root / "include"
        aliases = read_aliases(root / "config/names.tsv") if context else {}
        results, expected, emitted = [], {}, {}
        owners = {owner["source"]: owner for owner in modules(root)} if not historical else {}
        for i, unit in enumerate(units):
            recipe = unit["recipe"]
            physical_row = dict(row, cell=recipe["ccver"], flags=recipe["ccflags"], row_asflags=recipe["asflags"])
            obj, error = _compile_slus_source(physical_row, unit["cfile"], outdir / str(i), inc, root)
            if error:
                return None, unit["source"] + ": " + error
            owner = owners.get(unit["source"])
            if owner and owner.get("data_pieces"):
                from slus_data_pieces import apply_data_pieces
                apply_data_pieces(obj, owner)
                unit = dict(unit, data_piece_module=owner)
            if unit["expected_functions"] is not None:
                parsed = read_elf(obj.read_bytes())
                expected[unit["source"]] = unit["expected_functions"]
                emitted[unit["source"]] = [aliases.get(name, name) for name, symbol in parsed.symbols.items()
                    if symbol[2] == "func" and symbol[0] and (symbol[0] == ".text" or symbol[0].startswith(".text."))]
            results.append(dict(unit, object=obj, module_fingerprint=before))
        if expected:
            check_emitted(expected, emitted)
        if sha_file(cfile) != candidate_sha or (not historical and fingerprint(row, root) != before):
            raise ValueError("compilation inputs changed during verification")
        return results, None
    except (OSError, ValueError) as exc:
        return None, "module context: " + str(exc)

def disasm(obj):
    r = subprocess.run(["mipsel-linux-gnu-objdump", "-d", "-r", str(obj)], capture_output=True, text=True)
    return [l for l in r.stdout.splitlines() if re.match(r"^\s+[0-9a-f]+:\s", l)]

def slus_regions(got, tgt, mask):
    """The overlay `--regions` view, rendered for a SLUS row from the two disassembly streams.

    `--regions`/`--diff` used to be dropped silently for `kind == "slus"`, so every SLUS residue a
    lane pack carried was empty and both the lanes and the mechanical sweep worked blind on them.
    The two streams are already computed here; this only renders them.
    """
    import difflib
    g, t = mask(got), mask(tgt)
    out = []
    for op, a1, a2, b1, b2 in difflib.SequenceMatcher(None, g, t, autojunk=False).get_opcodes():
        if op == "equal":
            continue
        out.append(f"--- {op} got[{a1}:{a2}] tgt[{b1}:{b2}]")
        for k in range(max(a2 - a1, b2 - b1)):
            L = got[a1 + k].strip() if a1 + k < a2 else ""
            R = tgt[b1 + k].strip() if b1 + k < b2 else ""
            out.append(f"   {L:<52} | {R}")
    return "\n".join(out)


def verify_slus(row, cfile, include_root=None, regions=False, diff=False):
    t0 = time.time()
    from slus_module_context import membership, partition_context
    try:
        if Path(cfile).resolve() != raw_path(row).resolve() and partition_context(row)[0]:
            return verify_slus_partition(row, cfile, include_root=include_root, regions=regions, diff=diff)
        module = membership(row) if Path(cfile).resolve() != raw_path(row).resolve() else None
    except (OSError, ValueError) as exc:
        return {"status": "failed", "exact": False, "err": "module context: " + str(exc)}
    if module:
        if include_root is not None and Path(include_root).resolve() != (ROOT / "include").resolve():
            return {"status": "failed", "exact": False, "err": "module gate requires current shared headers"}
        return verify_slus_module(row, cfile, regions=regions, diff=diff)
    ref = (read_baseline_slus() or {}).get(row["id"])
    with tempfile.TemporaryDirectory() as td:
        obj, err = compile_slus(row, cfile, td, include_root)
        if obj is None:
            return {"status": "failed", "exact": False, "err": err, "secs": round(time.time() - t0, 2)}
        h = sha_file(obj)
        if ref is None:
            return {"status": "ok", "exact": None, "obj_sha": h, "err": "no pinned object cached", "secs": round(time.time() - t0, 2)}
        if h == ref["obj_sha"]:
            if regions or diff:
                return {"status": "regions", "text": "*** MATCH *** (object identical to the pinned TU)", "secs": round(time.time() - t0, 2)}
            return {"status": "ok", "exact": True, "obj_sha": h, "secs": round(time.time() - t0, 2)}
        # crude residue for slus: disassembly diff vs cached pinned disassembly
        got = disasm(obj)
        tgt = (CACHE / "slus_dis" / (row["id"].split("/")[1] + ".txt")).read_text().splitlines()
        # symbol NAMES are not bytes: the SLUS link resolves them by address, and the name table
        # (config/names.tsv) can spell a symbol differently from when the pinned object was cached
        # (e.g. a self-call `jal func_X` vs `jal trueName`).  Identical instruction streams with
        # only <symbol> spellings apart are exact; the SLUS SHA-1 gate is the proof of record.
        mask = lambda ls: [re.sub(r"(R_MIPS_\w+)\s+\S+", r"\1 <>", re.sub(r"<[^>]*>", "<>", re.sub(r"^\s*[0-9a-f]+:\s*", "", l))) for l in ls]
        if len(got) == len(tgt) and mask(got) == mask(tgt):
            return {"status": "ok", "exact": True, "obj_sha": h, "proof": "text-identical (symbol names differ from the cached object)", "secs": round(time.time() - t0, 2)}
        if regions or diff:
            head = f"len {len(got)}/{len(tgt)}  (SLUS row: scored by object identity against the pinned TU)\n"
            return {"status": "regions", "text": head + "--- aligned regions ---\n" + slus_regions(got, tgt, mask), "secs": round(time.time() - t0, 2)}
        ndiff = sum(1 for a, b in zip(got, tgt) if a.split(None, 2)[-1] != b.split(None, 2)[-1]) + abs(len(got) - len(tgt))
        return {"status": "ok", "exact": False, "obj_sha": h, "gen_words": len(got), "tgt_words": len(tgt),
                "total": ndiff, "class": "length-drift" if len(got) != len(tgt) else "slus-diff", "secs": round(time.time() - t0, 2)}

def verify_slus_partition(row, cfile, include_root=None, regions=False, diff=False, root=ROOT, build_root=None):
    """Gate one canonical row edit through every declared physical partition."""
    from fidelity.slus_iso import SlusView
    from slus_module_context import partition_context, fingerprint, source_path, modules
    import slus_partitions as partitions
    root = Path(root).resolve()
    t0 = time.time()
    try:
        parents, owners, aliases = partition_context(row, root)
        if not parents:
            raise ValueError("row has no partition context")
        if include_root is not None and Path(include_root).resolve() != root / "include":
            raise ValueError("partition gate requires current shared headers")
        parent = next((p for p in parents if p["id"] == row["id"]), None)
        if parent:
            recipe = parent["recipe"]
        else:
            recipe = next(m["recipe"] for m in owners if any(x["id"] == row["id"] for x in m["members"]))
        if (row.get("row_asflags") or "") != recipe["asflags"]:
            raise ValueError("partition gate does not support logical-row assembler-flag trials")
        before = fingerprint(row, root)
        candidate = Path(cfile).read_text()
        with tempfile.TemporaryDirectory(prefix="slus_partition_") as td:
            view = SlusView(Path(td) / "build", source=build_root or root / "build_slus")
            if view.partitions != partitions.load_plan(root / "config/slus_partitions.json") or view.modules != modules(root):
                raise ValueError("partition build context differs from the current manifest")
            sources = {p["source"] for p in parents if not partitions.retired(p)} | {m["source"] for m in owners}
            sources.update(member["source"] for m in owners for member in m["members"])
            for source in sources:
                if (view.dest / source).read_bytes() != source_path(source, root).read_bytes():
                    raise ValueError("partition build source differs from canonical input: " + source)
            for header in {h for m in owners for h in m["headers"]}:
                if (view.dest / header).read_bytes() != (root / header).read_bytes():
                    raise ValueError("partition build header differs from canonical input: " + header)
            if partitions.read_aliases(view.dest / "config/names.tsv") != aliases:
                raise ValueError("partition build names differ from current aliases")
            calibration = view.calibrate()
            if calibration["result"] != "MATCH":
                raise ValueError("partition gate baseline: " + str(calibration))
            result = view.gate({Path(row["c_path"]).stem: (candidate, row["cell"], row["flags"])})
        if fingerprint(row, root) != before or Path(cfile).read_text() != candidate:
            raise ValueError("partition inputs changed during verification")
        exact = result["result"] == "MATCH"
        if regions or diff:
            return {"status": "regions", "text": "*** MATCH *** (whole SLUS image, partition context)" if exact else json.dumps(result, indent=2),
                    "secs": round(time.time() - t0, 2)}
        return {"status": "failed" if result["result"] == "ERROR" else "ok", "exact": exact,
                "proof": "whole SLUS image, partition context", "module_fingerprint": before,
                "physical_units": partitions.row_units(row["id"], parents, owners),
                "total": result.get("residue", result.get("words_diff")),
                "err": result.get("detail") or None, "secs": round(time.time() - t0, 2)}
    except (OSError, ValueError, RuntimeError) as exc:
        return {"status": "failed", "exact": False, "err": "partition gate: " + str(exc),
                "secs": round(time.time() - t0, 2)}


def verify_slus_module(row, cfile, regions=False, diff=False):
    """A row edit must preserve the complete image, including its module siblings."""
    from fidelity.slus_iso import SlusView
    from slus_module_context import membership, fingerprint
    t0 = time.time()
    module = membership(row)
    if (row.get("row_asflags") or "") != module["recipe"]["asflags"]:
        return {"status": "failed", "exact": False, "err": "module gate does not support member assembler-flag trials"}
    before = fingerprint(row)
    with tempfile.TemporaryDirectory(prefix="slus_module_") as td:
        view = SlusView(Path(td) / "build")
        calibration = view.calibrate()
        if calibration["result"] != "MATCH":
            return {"status": "failed", "exact": False, "err": "module gate baseline: " + str(calibration)}
        stem = Path(row["c_path"]).stem
        result = view.gate({stem: (Path(cfile).read_text(), row["cell"], row["flags"])})
    if fingerprint(row) != before:
        return {"status": "failed", "exact": False, "err": "module inputs changed during verification"}
    exact = result["result"] == "MATCH"
    if regions or diff:
        return {"status": "regions", "text": "*** MATCH *** (whole SLUS image, module context)" if exact else json.dumps(result, indent=2),
                "secs": round(time.time() - t0, 2)}
    return {"status": "failed" if result["result"] == "ERROR" else "ok", "exact": exact,
            "proof": "whole SLUS image, module context", "module_fingerprint": before,
            "total": result.get("residue", result.get("words_diff")),
            "err": result.get("detail") or None, "secs": round(time.time() - t0, 2)}


_slus_base = None
def read_baseline_slus():
    global _slus_base
    if _slus_base is None:
        p = CACHE / "slus_obj.json"
        _slus_base = json.load(open(p)) if p.exists() else {}
    return _slus_base

def baseline_slus(row):
    t0 = time.time()
    (CACHE / "slus_dis").mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        obj, err = compile_slus(row, raw_path(row), td)
        if obj is None:
            return {"id": row["id"], "status": "failed", "exact": False, "err": err, "secs": round(time.time() - t0, 2)}
        h = sha_file(obj)
        (CACHE / "slus_dis" / (row["id"].split("/")[1] + ".txt")).write_text("\n".join(disasm(obj)) + "\n")
        return {"id": row["id"], "status": "ok", "exact": None, "obj_sha": h, "secs": round(time.time() - t0, 2)}

# ---------------------------------------------------------------- slus re-baseline (fidelity step 4)
def _slus_gate_evidence(gate_log=None, pinned=None):
    """(ok, detail, record): the last SLUS gate record proves the pinned recipe's image."""
    gate_log = Path(gate_log) if gate_log else LEDGER / "gate_slus.jsonl"
    pinned = Path(pinned) if pinned else LEDGER / "splits" / "slus.build.ninja"
    recs = read_jsonl(gate_log)
    if not recs:
        return False, "no SLUS gate record", None
    g = recs[-1]
    if g.get("result") != "MATCH":
        return False, "last SLUS gate is %s" % g.get("result"), g
    if g.get("recipe_vs_pinned") != "identical":
        return False, "last SLUS gate built a recipe that %s the pinned copy" % g.get("recipe_vs_pinned"), g
    if not pinned.exists() or sha_file(pinned) != g.get("recipe_sha256"):
        return False, "the pinned recipe changed after the last SLUS gate (recipe sha differs)", g
    return True, "SLUS gate MATCH at %s" % g.get("at"), g


def _obj_lines(obj):
    """objdump -d -r instruction and relocation lines, per section (the comparison rebaseline makes), with
    readable symbol names spelled as their func_<addr> originals: the gate's ccproc renames through
    config/names.tsv (build_slus/config), compile_slus's does not, and the link resolves both to one address."""
    r = subprocess.run(["mipsel-linux-gnu-objdump", "-d", "-r", str(obj)], capture_output=True, text=True)
    canon = _names_to_func()
    def fix(l):
        m = re.match(r"^(\s+[0-9a-f]+:\s+R_MIPS_\w+\s+)(\S+)$", l)
        return m.group(1) + canon.get(m.group(2), m.group(2)) if m else re.sub(r"<([^>+]+)", lambda q: "<" + canon.get(q.group(1), q.group(1)), l)
    return [fix(l) for l in r.stdout.splitlines() if re.match(r"^\s+[0-9a-f]+:\s", l) or l.startswith("Disassembly of section")]


def _names_to_func():
    """{readable name: func_<addr>} from config/names.tsv (the alias layer canonical_spelling reads)."""
    p = ROOT / "config" / "names.tsv"; table = {}
    if p.exists():
        for raw in p.read_text(errors="replace").splitlines():
            cols = raw.split("#", 1)[0].rstrip().split("\t")
            if len(cols) >= 3 and cols[1].strip() and cols[2].strip() and cols[2].strip() != cols[1].strip():
                if len(cols) > 3 and cols[3].strip().startswith('copy_of='):
                    continue  # placed copy: its canonical row binds the name
                table[cols[2].strip()] = cols[1].strip()
    return table


def rebaseline_slus(ids, dry_run=False, cache=None, build_root=None, gate_log=None, pinned=None, include_root=None):
    """Re-derive the slus reference of the named rows from the landed src at the landed recipe, gated on
    the SLUS SHA-1 gate having linked exactly that object (module docstring).  -> [{id, outcome, detail}].
    `cache`/`build_root`/`gate_log`/`pinned` default to ledger/cache, build_slus/, ledger/gate_slus.jsonl
    and ledger/splits/slus.build.ninja (tests point them at copies)."""
    global _slus_base
    from common import clean_path, sha_text
    cache = Path(cache) if cache else CACHE
    build_root = Path(build_root) if build_root else ROOT / "build_slus"
    pinned = Path(pinned) if pinned else LEDGER / "splits" / "slus.build.ninja"
    inc = Path(include_root) if include_root else ROOT / "include"
    by = {r["id"]: r for r in rows()}
    ok, why, g = _slus_gate_evidence(gate_log, pinned)
    out = []
    recipe = (build_root / "build.ninja").read_text() if (build_root / "build.ninja").exists() else ""
    stamp = build_root / "build" / "slus_006.14.ok"
    objp = cache / "slus_obj.json"
    table = json.loads(objp.read_text()) if objp.exists() else {}
    changed = {}
    for rid in ids:
        row = by.get(rid)
        if row is None or row["kind"] != "slus":
            out.append({"id": rid, "outcome": "refused", "detail": "not a slus row"}); continue
        from slus_module_context import membership
        if membership(row):
            out.append({"id": rid, "outcome": "refused", "detail": "grouped rows use the whole-image module gate; individual object rebaseline is unsupported"}); continue
        if not ok:
            out.append({"id": rid, "outcome": "refused", "detail": why}); continue
        if not pinned.exists() or recipe != pinned.read_text():
            out.append({"id": rid, "outcome": "refused", "detail": "build_slus/build.ninja is not the pinned recipe"}); continue
        stem = Path(row["c_path"]).stem
        m = re.search(r"^build build/src/%s\.o: cc src/%s\.c[^\n]*\n  ccver = ([^\n]*)\n  ccflags = ([^\n]*)\n"
                      % (re.escape(stem), re.escape(stem)), recipe, re.M)
        if not m or m.group(1).strip() != row["cell"] or m.group(2).strip() != (row["flags"] or "").strip():
            out.append({"id": rid, "outcome": "refused", "detail": "the gated recipe's edge for %s is %s, the row says %s %s"
                        % (stem, m.groups() if m else None, row["cell"], row["flags"])}); continue
        gobj = build_root / "build" / "src" / f"{stem}.o"
        if not gobj.exists() or not stamp.exists() or stamp.stat().st_mtime < gobj.stat().st_mtime:
            out.append({"id": rid, "outcome": "refused", "detail": "the gated object is missing or newer than the image's sha1 stamp"}); continue
        src = clean_path(row)
        with tempfile.TemporaryDirectory() as td:
            obj, err = compile_slus(row, src, td, inc)
            if obj is None:
                out.append({"id": rid, "outcome": "refused", "detail": "landed src does not compile: " + (err or "")[:200]}); continue
            if _obj_lines(obj) != _obj_lines(gobj):
                out.append({"id": rid, "outcome": "refused", "detail": "the landed src at the landed recipe is not the object the gate linked"}); continue
            h = sha_file(obj); dis = "\n".join(disasm(obj)) + "\n"
        prev = table.get(rid) or {}
        ent = {"obj_sha": h, "src_sha": prev.get("src_sha", row.get("src_sha")),
               "rebaselined": {"at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()), "cfg": row["cfg"],
                               "clean_sha": sha_text(src.read_text(errors="replace")), "gate_at": g.get("at"),
                               "obj_sha_was": prev.get("obj_sha")}}
        changed[rid] = (ent, stem, dis)
        out.append({"id": rid, "outcome": "dry-run" if dry_run else "rebaselined", "detail": "%s; obj %s -> %s"
                    % (why, (prev.get("obj_sha") or "none")[:12], h[:12])})
    if changed and not dry_run:
        (cache / "slus_dis").mkdir(parents=True, exist_ok=True)
        for rid, (ent, stem, dis) in changed.items():
            tmp = cache / "slus_dis" / (stem + ".txt.tmp"); tmp.write_text(dis); os.replace(tmp, cache / "slus_dis" / (stem + ".txt"))
            table[rid] = ent
        tmp = cache / "slus_obj.json.tmp"                      # atomic: verify workers read it concurrently
        with open(tmp, "w") as f:
            json.dump(table, f, indent=0)
        os.replace(tmp, objp)
        _slus_base = None
    return out

def _is_absent(path):
    """Whether no entry of this name exists. A broken link is an entry. A path that cannot be examined raises OSError,
    and so does one that leads through a broken link: what stands behind it is not known to be absent."""
    try:
        os.lstat(path)
    except FileNotFoundError:
        for parent in Path(path).parents:
            if os.path.islink(parent) and not os.path.exists(parent):
                raise OSError("broken link on the way: %s" % parent)
        return True
    return False

def rebaseline_overlay_objects(ids, dry_run=False):
    """Append exact storage measurements; historical baseline entries survive.

    A data row uses its pinned raw text where that file is there. raw/ is
    retired, so a data row without one uses its current source, like the former
    composite text rows, which always use their current source and current
    registered carve. The receipt says which (baseline_source). Only the absence
    of the raw file selects the current source: a raw file that cannot be
    examined, read or measured is refused. No failed measurement writes a
    replacement baseline.
    """
    from common import clean_path
    from overlay_data_baseline import measure_object_row
    by = {r["id"]: r for r in rows()}
    out = []
    for rid in dict.fromkeys(ids):
        row = by.get(rid)
        if row is None or row["kind"] != "overlay" or not row.get("stock"):
            out.append({"id": rid, "outcome": "refused", "err": "requires a registered stock overlay row"})
            continue
        data = row.get("row_kind") == "data"
        try:
            pinned = data and not _is_absent(raw_path(row))
        except OSError as error:
            out.append({"id": rid, "outcome": "refused", "err": "raw source cannot be examined: %s" % error})
            continue
        source = raw_path(row) if pinned else clean_path(row)
        rec = measure_object_row(row, source, gate_root(False, measure_switch=row.get('data_kind') == 'jump_table'))
        rec.update(id=rid, at=time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
                   baseline_source="pinned-raw" if pinned else "current-src-current-carve")
        if rec.get("exact") is True and not dry_run:
            append_jsonl(LEDGER / "baseline.jsonl", rec)
        out.append(dict(rec, outcome="dry-run" if rec.get("exact") and dry_run else
                        "rebaselined" if rec.get("exact") else "refused"))
    return out

# ---------------------------------------------------------------- entry points
def verify(row, cfile, regions=False, include_root=None, diff=False):
    if row["kind"] == "slus":
        return verify_slus(row, cfile, include_root, regions=regions, diff=diff)
    if row.get("row_kind") == "data":
        rec = verify_data(row, cfile, include_root)
        if regions or diff:
            rec["text"] = json.dumps(rec, indent=1)
        return rec
    rec = verify_overlay(row, cfile, regions, include_root, diff)
    if not regions and not diff and rec.get("exact") is not True:
        from verify_overlay_native import verify_member
        try:
            native = verify_member(row, cfile, ROOT, gate_root(False), include_root)
            if native is not None:
                native["isolated_status"] = rec.get("status")
                native["isolated_class"] = rec.get("class")
                return native
        except (OSError, ValueError, RuntimeError) as exc:
            rec["native_error"] = str(exc)[-800:]
    return rec

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--proof-receipt",type=Path,help="export a diagnostic hash-bound score of the current canonical overlay source")
    ap.add_argument("row_id", nargs="?"); ap.add_argument("cfile", nargs="?")
    ap.add_argument("--regions", action="store_true"); ap.add_argument("--include-root")
    ap.add_argument("--diff", action="store_true", help="print the scorer's positional disasm diff (overlay rows; free iteration for reader lanes)")
    ap.add_argument("--gate", action="store_true", help="after a scorer-exact verdict, also prove the candidate through the row's window gate (the proof of record; slower)")
    ap.add_argument("--baseline", action="store_true"); ap.add_argument("--workers", type=int, default=6)
    ap.add_argument("--container"); ap.add_argument("--limit", type=int); ap.add_argument("--all", action="store_true", help="include non-stock rows")
    ap.add_argument("--rebaseline-slus", metavar="IDS", help="comma-separated slus row ids: re-derive their cached reference from the "
                    "landed src at the landed recipe, gated on the SLUS SHA-1 gate (module docstring)")
    ap.add_argument("--rebaseline-overlay-objects", metavar="IDS", help="comma-separated overlay ids: append exact baselines; "
                    "data rows measure their raw/ file, or their current source where none exists, text rows their current source "
                    "and carve; preserves historical records")
    ap.add_argument("--data-only", action="store_true", help="--baseline: select only registered overlay data rows")
    ap.add_argument("--dry-run", action="store_true", help="rebaseline modes: check and report, write nothing")
    a = ap.parse_args()
    if a.baseline:
        ap.error("--baseline is retired with raw/; first-pass metrics and hashes are in ledger/baseline.jsonl")
    if a.rebaseline_slus:
        res = rebaseline_slus([x for x in a.rebaseline_slus.split(",") if x], dry_run=a.dry_run)
        for r in res: print(json.dumps(r))
        sys.exit(0 if all(r["outcome"] in ("rebaselined", "dry-run") for r in res) else 1)
    if a.rebaseline_overlay_objects:
        res = rebaseline_overlay_objects([x for x in a.rebaseline_overlay_objects.split(",") if x], dry_run=a.dry_run)
        for r in res: print(json.dumps(r))
        sys.exit(0 if all(r["outcome"] in ("rebaselined", "dry-run") for r in res) else 1)
    if a.data_only and not a.baseline:
        ap.error("--data-only requires --baseline")
    if a.dry_run and not a.rebaseline_slus:
        ap.error("--dry-run requires a rebaseline mode")
    by = {r["id"]: r for r in rows()}
    if a.baseline:
        rs = [r for r in by.values() if r["exists"] and (a.all or r["stock"]) and (not a.container or r["container"] == a.container) and (not a.data_only or r.get("row_kind") == "data")]
        if a.limit: rs = rs[:a.limit]
        out = LEDGER / "baseline.jsonl"
        done = {r["id"] for r in read_jsonl(out)}
        rs = [r for r in rs if r["id"] not in done]
        print(f"baseline: {len(rs)} rows to verify ({len(done)} already done)", flush=True)
        CACHE.mkdir(parents=True, exist_ok=True)
        slus_cache = read_baseline_slus()
        def one(r):
            if r["kind"] == "slus": return baseline_slus(r)
            if r.get("row_kind") == "data":
                return dict(verify_data(r, raw_path(r)), id=r["id"])
            return gate_fallback(r, dict(verify_overlay(r, raw_path(r)), id=r["id"]), raw=True)
        n = 0; t0 = time.time()
        with ThreadPoolExecutor(max_workers=a.workers) as ex:
            for rec in ex.map(one, rs):
                rec.setdefault("src_sha", by[rec["id"]]["src_sha"]); rec["at"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())
                append_jsonl(out, rec); n += 1
                if rec.get("obj_sha") and by[rec["id"]]["kind"] == "slus":
                    slus_cache[rec["id"]] = {"obj_sha": rec["obj_sha"], "src_sha": rec["src_sha"]}
                if n % 200 == 0:
                    json.dump(slus_cache, open(CACHE / "slus_obj.json", "w"))
                    el = time.time() - t0; print(f"{n}/{len(rs)} {el:.0f}s eta {el/n*(len(rs)-n):.0f}s", flush=True)
        json.dump(slus_cache, open(CACHE / "slus_obj.json", "w"), indent=0)
        print(f"done {n} in {time.time()-t0:.0f}s")
        # gate pass: overlay records the scorer left not exact and no gate verdict yet
        recs = read_jsonl(out); todo = [b for b in recs if not a.data_only and b.get("exact") is not True and "gate" not in b and by.get(b["id"], {}).get("kind") == "overlay" and by[b["id"]].get("gate_config") and by[b["id"]].get("row_kind") != "data"]
        if todo:
            print(f"gate pass: {len(todo)} not-exact overlay rows -> window gate over raw/", flush=True)
            upd = {}
            with ThreadPoolExecutor(max_workers=min(a.workers, 4)) as ex:
                for rec in ex.map(lambda b: gate_fallback(by[b["id"]], dict(verify_overlay(by[b["id"]], raw_path(by[b["id"]])), id=b["id"], src_sha=b.get("src_sha")), raw=True), todo):
                    rec["at"] = time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()); upd[rec["id"]] = rec
            write_jsonl(out, [upd.get(b["id"], b) for b in recs])
            print(f"gate pass: {sum(1 for r in upd.values() if r.get('exact') is True and r.get('proof') != 'window-gate')} exact on re-score, "
                  f"{sum(1 for r in upd.values() if r.get('proof') == 'window-gate')} proven by the window gate, "
                  f"{sum(1 for r in upd.values() if r.get('exact') is not True)} still not exact")
        return
    row = by[a.row_id]
    proof_before=None
    if a.proof_receipt:
        if a.regions or a.diff or a.include_root:ap.error('receipt requires canonical includes and exact score mode')
        source=ROOT/'src'/row['container']/Path(row['c_path']).name
        if Path(a.cfile).read_bytes()!=source.read_bytes():ap.error('row receipt requires the current canonical source')
        sys.path.insert(0,str(ROOT/'tools/lanes'))
        import proof_receipts as P
        P.validate_view(ROOT,gate_root(False),row['gate_config'])
        proof_before=P.inputs(ROOT,'row-score',row['id'])
    v = verify(row, Path(a.cfile).resolve(), a.regions, a.include_root, a.diff)
    if a.diff:
        print(v.get("text", "")); return
    if a.gate:
        v.update(gate_candidate(row, Path(a.cfile).resolve()) if v.get("exact") else {"gate": "skipped: not exact in isolation"})
    if a.proof_receipt:
        if not v.get('exact'):raise ValueError('cannot receipt an inexact row')
        a.proof_receipt.mkdir(parents=True,exist_ok=False)
        (a.proof_receipt/'score.json').write_text(json.dumps(v,sort_keys=True)+'\n')
        P.publish(a.proof_receipt,'row-score',row['id'],proof_before,P.inputs(ROOT,'row-score',row['id']),'MATCH')
    print(json.dumps(v, indent=1))

if __name__ == "__main__":
    main()
