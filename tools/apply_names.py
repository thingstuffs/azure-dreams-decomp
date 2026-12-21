#!/usr/bin/env python3
"""Apply evidence-backed function or data renames through the alias mechanism, verified.

    python3 tools/apply_names.py ledger/evidence/names_proposed.tsv [--limit N] [--only func_X,..] [--dry-run] [--workers 6]
    python3 tools/apply_names.py data_names.tsv --data [--rewrite]

Input rows have the config/names.tsv columns: addr, old (func_<addr>), new (readable identifier),
evidence.  For each row, in order:
  1. refuse when `old` is already renamed, `new` is already taken (names.tsv, any identifier in
     the tree), `old` has no defining row in the tree, or `new` is not a C identifier;
  2. append the row to config/names.tsv (tools/build/ccproc.py then keeps the defining TU's
     section `.text.func_<addr>` and emits the `func_<addr> = new` alias; the gate's linker
     script and the scorer resolve the readable name through the same table);
  3. rewrite every `\\bold\\b` in every src/ file that mentions it (definition, prototypes, calls,
     comments) - the per-row files each carry their own declarations, so every mention is a
     separate TU;
  4. verify every touched row through tools/verify.py (the per-row scorer; SLUS rows by object
     identity with symbol names masked).  Any failure reverts every file of the name and the
     names.tsv line; the outcome is journalled either way in ledger/names.jsonl.
Touched windows still need the window gate afterwards (tools/build/gate_all.py) and SLUS its
SHA-1 gate (tools/build/build_slus.sh); both are the proof of record.
In --data mode, old must be D_<addr>; the row is appended without a defining function row.
Source references are rewritten and verified only with --rewrite.

For a reviewed data batch use --batch --data --rewrite --defer-verification
--from-readers and either --dry-run or --apply. The tab-separated columns are
symbol, source, function, new_name, evidence and optionally slot_stem.
The cited function must use the object. A slot_stem instead of a new_name
derives the table role from the registration argument and its destination.
The batch records the reader's image scope and retains all placement checks.
Data batches also accept D_<addr>_<suffix> for a distinct C alias. Its full
spelling is preserved as the original symbol, including the suffix.
For a reader outside the production link views, region_scope may supply a
separately verified location. This requires a single reading file, complete
coverage by agreeing load regions and no conflicting header consumers.
With --image-data-header, a header containing only the extern is not a reader.
For a reader copied within one image, home_scope can pin the literal home
while each rebound address is checked against the same image and link family.
For deferred batches, --staging-journal may keep staged-unverified events
with the comparison receipts. This does not redirect verified outcomes.

    python3 tools/apply_names.py --reword-evidence SYMBOL --evidence-file FILE [--scope SCOPE] [--dry-run]

replaces the evidence text of exactly one existing row: SYMBOL is its old symbol (func_/D_<addr>), its new
name, or both as OLD:NEW (an address reused under another name whose name is also a placed copy's), --scope its
scope cell where one address and name stand for several objects.  Every other field of the row and every
other line stay byte-equal; a leading `copy_of=0x<addr>` marker (a build input, tools/build/name_inputs.py) is
kept in front of the new text.  The new text (whitespace runs made one space) is refused when it is empty, holds
a `#` (the table's comment mark), carries another copy_of marker, or quotes values by the table's evidence lint
(tools/lint/evidence_values.py).  Old and new text are printed.  Exit 0 written (or unchanged, or --dry-run),
2 refused.
"""
import argparse, json, re, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import ROOT, LEDGER, rows, append_jsonl, sha_text
import atomic_io  # noqa: E402
from source_layout import row_path as layout_row_path, source_files as layout_source_files, own_source
from verify import verify

NAMES = ROOT / "config" / "names.tsv"
INCLUDE = ROOT / "include"
JOURNAL = LEDGER / "names.jsonl"
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
DATA_NAME = re.compile(r"^D_[0-9A-Fa-f]{8}$")
CONTAINERS = ("slus", "main", "town", "dungeon", "ovmovie")

def scoped_texts(texts, prefixes, root):
    """Limit rewrites to named source/header paths; legacy aliases remain callable."""
    if not prefixes:
        return texts
    normalized = []
    for prefix in prefixes:
        p = Path(prefix)
        if p.is_absolute() or '..' in p.parts or not p.parts or p.parts[0] not in ('src', 'include'):
            raise ValueError('rewrite prefix must be a relative source/header path: ' + prefix)
        normalized.append(p.as_posix().rstrip('/'))
    return {p: t for p, t in texts.items()
            if any(p.relative_to(root).as_posix() == prefix or
                   p.relative_to(root).as_posix().startswith(prefix + '/')
                   for prefix in normalized)}

def read_names():
    """[addr, old, new, evidence, scope] per row; scope is the optional 5th column (tools/name_scope.py), else ''."""
    out = []
    for raw in NAMES.read_text().splitlines():
        line = raw.split("#", 1)[0].rstrip()
        cols = line.split("\t")
        if len(cols) >= 3 and cols[1].strip():
            out.append([c.strip() for c in cols[:5]] + [""] * (5 - len(cols)))
    return out

def names_line(addr, old, new, evidence, scope=""):
    """One config/names.tsv row, newline-ended; the scope column is written only when there is one."""
    return f"{addr}\t{old}\t{new}\t{evidence}" + (f"\t{scope}" if scope else "") + "\n"

def reword_evidence(symbol, text, scope=None, dry_run=False, out=print):
    """Replace the evidence column of the one names.tsv row of SYMBOL (old symbol or new name, narrowed by its
    scope cell); 0 written or unchanged, 2 refused.  See the module text for the rules."""
    from build.name_inputs import COPY_OF
    from lint.evidence_values import findings
    from name_scope import ScopeError, format_scope, parse_scope

    def refuse(why):
        out(f"refuse --reword-evidence {symbol}: {why}")
        return 2

    def cell(value):
        try:
            return format_scope(parse_scope(value))
        except ScopeError:
            return value

    new_text = " ".join(text.split())
    if not new_text:
        return refuse("the new evidence text is empty")
    if "#" in new_text:
        return refuse("the new text holds `#`, the table's comment mark (the rest of the row would be read as a comment)")
    lines = NAMES.read_text().splitlines(keepends=True)
    hits = []
    for index, raw in enumerate(lines):
        body = raw.rstrip("\n")
        if not body.strip() or body.lstrip().startswith("#"):
            continue
        cols = body.split("\t")
        if len(cols) < 4:
            continue
        if ":" in symbol:
            if symbol.split(":", 1) != [cols[1].strip(), cols[2].strip()]:
                continue
        elif symbol not in (cols[1].strip(), cols[2].strip()):
            continue
        if scope is not None and cell(cols[4].strip() if len(cols) > 4 else "") != cell(scope):
            continue
        hits.append((index, cols))
    if len(hits) != 1:
        shown = "; ".join(f"line {i + 1}: {c[1]} -> {c[2]} scope '{c[4] if len(c) > 4 else ''}'" for i, c in hits)
        return refuse(f"{len(hits)} rows match" + (f" ({shown}); name the row by OLD:NEW or --scope"
                                                     if hits else (" with that scope" if scope is not None else "")))
    index, cols = hits[0]
    old_text = cols[3]
    marker = COPY_OF.match(old_text.strip())
    lead = old_text.strip()[:marker.end()].rstrip(";").rstrip() if marker else None
    given = COPY_OF.match(new_text)
    if given:
        if lead is None or new_text[:given.end()].rstrip(";").rstrip() != lead:
            return refuse("the new text carries a copy_of marker the row does not have (the marker is a build input, "
                          "not evidence text)")
        new_text = new_text[given.end():].lstrip("; ").strip()
        if not new_text:
            return refuse("the new evidence text is empty")
    if "copy_of=" in new_text.split(" ", 1)[0]:
        return refuse("the new text starts with a malformed copy_of marker")
    kinds = sorted({finding.split(":")[0] for finding in findings(new_text)})
    if kinds:
        return refuse("the new text quotes values (" + ", ".join(kinds) + "; tools/lint/evidence_values.py)")
    evidence = f"{lead}; {new_text}" if lead else new_text
    out(f"row {index + 1}: {cols[0]} {cols[1]} -> {cols[2]}" + (f" scope {cols[4]}" if len(cols) > 4 and cols[4] else ""))
    out(f"old evidence: {old_text}")
    out(f"new evidence: {evidence}")
    if evidence == old_text:
        out("unchanged: nothing written")
        return 0
    if dry_run:
        out("dry run: nothing written")
        return 0
    expected = lines[index]

    def replace(data):
        current = data.decode().splitlines(keepends=True)
        if index >= len(current) or current[index] != expected:
            raise ValueError("config/names.tsv changed while rewording; run again")
        row = current[index].rstrip("\n").split("\t")
        row[3] = evidence
        current[index] = "\t".join(row) + ("\n" if current[index].endswith("\n") else "")
        return "".join(current).encode()

    atomic_io.update_bytes(NAMES, replace)
    out("written: config/names.tsv, one row's evidence column")
    return 0

def key_legacy_scope(pair, dry_run=False, out=print, sweep=None):
    """Write the scope cell of the one unscoped D_ data row OLD:NEW from its own verified placement, so a second
    object at the same address in another image can get its own scoped row.  The location is derived, never given:
    the row's evidence file must resolve the address to exactly one location (rename_precheck.CalleeSweep.expected,
    the same rule --from-readers uses), and every C file that spells NEW must resolve to that location too.
    0 written or unchanged, 2 refused."""
    from name_scope import format_scope

    def refuse(why):
        out(f"refuse --key-legacy-scope {pair}: {why}")
        return 2

    if ":" not in pair:
        return refuse("name the row as OLD:NEW")
    old, new = pair.split(":", 1)
    if not DATA_NAME.fullmatch(old):
        return refuse("only D_<addr> data rows are keyed by this path")
    lines = NAMES.read_text().splitlines(keepends=True)
    hits = [(i, raw.rstrip("\n").split("\t")) for i, raw in enumerate(lines)
            if raw.strip() and not raw.lstrip().startswith("#") and len(raw.split("\t")) >= 4
            and raw.split("\t")[1].strip() == old]
    mine = [(i, c) for i, c in hits if c[2].strip() == new]
    if len(mine) != 1:
        return refuse(f"{len(mine)} rows name {old} -> {new}")
    index, cols = mine[0]
    if len(cols) > 4 and cols[4].strip():
        return refuse(f"the row already has the scope {cols[4].strip()}")
    if cols[0].strip().lower() != "0x" + old[2:].lower():
        return refuse("row address and symbol differ")
    address = int(old[2:], 16)
    if sweep is None:
        from rename_precheck import CalleeSweep
        sweep = CalleeSweep(ROOT)
    expected = sweep.expected(address, old, "", cols[3], "", None)
    if not expected:
        return refuse("the row's evidence file does not resolve the address to one placement")
    users = sorted(p.relative_to(ROOT).as_posix() for p in (ROOT / "src").rglob("*.c")
                   if re.search(r"\b" + re.escape(new) + r"\b", p.read_text(errors="replace")))
    if not users:
        return refuse(f"no C file spells {new}")
    for rel in users:
        actual = {loc for _, loc in sweep.targets(rel, address)}
        if not actual or None in actual or not actual <= expected:
            return refuse(f"{rel} does not resolve {old} to the row's placement")
    scope = format_scope(expected)
    out(f"row {index + 1}: {old} -> {new} scope {scope} ({len(users)} C file(s) agree)")
    if dry_run:
        out("dry run: nothing written")
        return 0
    expected_line = lines[index]

    def replace(data):
        current = data.decode().splitlines(keepends=True)
        if index >= len(current) or current[index] != expected_line:
            raise ValueError("config/names.tsv changed while keying; run again")
        row = current[index].rstrip("\n").split("\t")[:4] + [scope]
        current[index] = "\t".join(row) + ("\n" if current[index].endswith("\n") else "")
        return "".join(current).encode()

    atomic_io.update_bytes(NAMES, replace)
    out("written: config/names.tsv, one row's scope cell")
    return 0

def load_tree():
    """{path: text} for every src/ file, and the set of identifiers the tree uses."""
    texts = {}
    for c in CONTAINERS:
        for p in layout_source_files(c, ROOT):
            texts[p] = p.read_text(errors="replace")
    idents = set()
    for t in texts.values():           # code only: a developer name quoted in a summary comment is not a collision
        code = re.sub(r"//[^\n]*", "", re.sub(r"/\*.*?\*/", "", t, flags=re.S))
        idents.update(re.findall(r"\b[A-Za-z_][A-Za-z0-9_]*\b", code))
    for p in (ROOT / "include").rglob("*.h"):
        code = re.sub(r"//[^\n]*", "", re.sub(r"/\*.*?\*/", "", p.read_text(errors="replace"), flags=re.S))
        idents.update(re.findall(r"\b[A-Za-z_][A-Za-z0-9_]*\b", code))
    return texts, idents

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--comments-only", action="store_true",
                    help="replace names in comments at the paths in --reference-map")
    ap.add_argument("--batch", action="store_true", help="stage an atomic function batch, gate SLUS once, verify the touched union")
    ap.add_argument("--hold-unproven-references", action="store_true", help="with --batch, retain call spellings in placement-unproven rows")
    ap.add_argument("--resume-proof", type=Path, help="resume exact receipts only when --resume-context matches all source/build inputs")
    ap.add_argument("--resume-context", type=Path)
    ap.add_argument("--holds-log", type=Path, help="write the explicitly held reference sites as JSON")
    ap.add_argument("--staging-journal", type=Path,
                    help="with deferred verification, append staging events to a JSONL proof file in build or work")
    ap.add_argument("--proof-log", type=Path, help="with --batch, write every per-row result as JSONL")
    ap.add_argument("--identity-map", type=Path, help="JSON new name (or proposal symbol) -> {row, symbol}; validate an explicit current C definition when row metadata is stale")
    ap.add_argument("--rename-existing", action="store_true", help="with --batch, accept a new name for an already-named symbol (renames the names.tsv row and rewrites every reference to the old spelling)")
    ap.add_argument("--bad-report", type=Path, help="with --batch, do not revert on non-exact rows: write them to this JSON for comparison against the base")
    ap.add_argument("--reword-evidence", metavar="SYMBOL", help="replace the evidence text of the one names.tsv row of SYMBOL (old symbol, new name, or OLD:NEW) with --evidence-file's text")
    ap.add_argument("--evidence-file", type=Path, help="with --reword-evidence, the new evidence text")
    ap.add_argument("--scope", help="with --reword-evidence, the row's scope cell (an address reused across images)")
    ap.add_argument("--key-legacy-scope", metavar="OLD:NEW", help="write the scope cell of the one unscoped D_ data row OLD:NEW from its own verified placement (its evidence file and every C user must resolve to one location); then a second object at that address can get its own scoped row")
    ap.add_argument("tsv", nargs="?"); ap.add_argument("--limit", type=int); ap.add_argument("--only")
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--dry-run", action="store_true")
    mode.add_argument("--apply", action="store_true", help="explicitly stage a deferred batch")
    ap.add_argument("--from-readers", action="store_true", help="derive data scopes from cited uses in a reviewed TSV")
    ap.add_argument("--workers", type=int, default=6)
    ap.add_argument("--data", action="store_true", help="accept D_<addr> data aliases without a defining function row")
    ap.add_argument("--rewrite", action="store_true", help="with --data, rewrite and verify source references")
    ap.add_argument("--defer-verification", action="store_true", help="with --batch, stage explicitly unverified aliases for independent complete-TU before/after proof and final gates; data also requires --rewrite")
    ap.add_argument("--path-prefix", action="append", default=[], help="with --batch, restrict source/header rewrites to these relative paths; retain legacy aliases elsewhere")
    ap.add_argument("--symbol-scope-map", type=Path, help="with --batch, JSON proposal symbol -> relative rewrite paths; new-name keys distinguish reused addresses (functions require explicit identities and deferred proof)")
    ap.add_argument("--scope-map", type=Path, help="explicit source/header scopes for deferred aliases; data keys may be new names")
    ap.add_argument("--reference-map", type=Path, help="explicit original-symbol reference sites for separately linked overlays")
    ap.add_argument("--image-data-header", action="store_true", help="with --data --scope-map: declare each new name in the reader image's data header include/<image>/data.h and include it from the rewritten sources; a shared header keeps the address declaration other images use")
    ap.add_argument("--restored-uses", type=Path, help="check address spellings restored in the named source files")
    a = ap.parse_args()
    if a.apply and not (a.batch and a.defer_verification):
        ap.error("--apply requires --batch --defer-verification")
    if a.from_readers and not (a.batch and a.data and a.rewrite and a.defer_verification
                               and (a.apply or a.dry_run) and not a.path_prefix):
        ap.error("--from-readers requires a deferred data rewrite batch, --dry-run or --apply, and no path prefix")
    if a.reword_evidence or a.evidence_file or a.scope is not None:
        if not (a.reword_evidence and a.evidence_file) or a.tsv or a.batch or a.data or a.comments_only:
            ap.error("--reword-evidence SYMBOL --evidence-file FILE [--scope SCOPE] [--dry-run] takes no proposal table")
        sys.exit(reword_evidence(a.reword_evidence, a.evidence_file.read_text(), a.scope, a.dry_run))
    if a.key_legacy_scope:
        if a.tsv or a.batch or a.data or a.comments_only or a.apply:
            ap.error("--key-legacy-scope OLD:NEW [--dry-run] takes no proposal table")
        sys.exit(key_legacy_scope(a.key_legacy_scope, a.dry_run))
    if not a.tsv:
        ap.error("the proposal table (tsv) is required")
    if a.comments_only:
        if not a.reference_map or a.batch or a.data or a.rewrite or a.symbol_scope_map or a.scope_map:
            ap.error("--comments-only requires --reference-map and a names.tsv-format input")
        from apply_names_comments import main as comments_main
        return comments_main(a, ROOT)
    if a.scope_map and (not a.batch or not a.defer_verification or (not a.data and not a.identity_map)):
        ap.error("--scope-map requires --batch --defer-verification (functions also require --identity-map) and independent complete-TU proof")
    if a.image_data_header and not (a.data and a.batch and (a.scope_map or a.symbol_scope_map)):
        ap.error("--image-data-header requires a --data --batch with a scope map")
    if a.scope_map and a.symbol_scope_map:
        ap.error("choose one scope map")
    if a.reference_map and (not a.batch or a.data):
        ap.error("--reference-map requires a function --batch")
    if a.reference_map and (a.scope_map or a.symbol_scope_map):
        ap.error("choose one scope map")
    if a.path_prefix and not a.batch:
        ap.error("--path-prefix requires --batch")
    if a.symbol_scope_map and not a.batch:
        ap.error("--symbol-scope-map requires --batch")
    if a.rewrite and not a.data:
        ap.error("--rewrite requires --data (function renames always rewrite)")
    if a.defer_verification and not (a.batch and (not a.data or a.rewrite)):
        ap.error("--defer-verification requires --batch (and --rewrite for data)")
    if a.staging_journal is not None:
        if not a.defer_verification:
            ap.error("--staging-journal requires --batch --defer-verification")
        dest = a.staging_journal.resolve()
        if (dest.suffix != ".jsonl" or not dest.parent.is_dir()
                or not any(dest.is_relative_to(ROOT.resolve() / d) for d in ("build", "work"))
                or dest == Path(a.tsv).resolve() or (a.proof_log and dest == a.proof_log.resolve())):
            ap.error("choose a separate staging JSONL file in an existing build or work directory")
        if dest.exists():
            if not dest.is_file() or dest.stat().st_nlink != 1:
                ap.error("expected a regular staging journal with a single link")
            with dest.open() as records:
                for line in records:
                    if not line.endswith("\n") or json.loads(line).get("outcome") != "staged-unverified":
                        ap.error("staging journal contains other records")
        a.staging_journal = dest
    if a.batch and a.data:
        from apply_names_data import main as data_main
        return data_main(a, sys.modules[__name__])
    if a.batch:
        from apply_names_batch import main as batch_main
        return batch_main(a, sys.modules[__name__])
    proposed = []
    proposed_scope = {}      # (old, new) -> the proposal row's optional 5th column, written through to names.tsv
    for raw in Path(a.tsv).read_text().splitlines():
        line = raw.split("#", 1)[0].rstrip()
        cols = [c.strip() for c in line.split("\t")]
        if len(cols) >= 4 and cols[1]:
            proposed.append(cols[:4])
            if len(cols) >= 5 and cols[4]:
                proposed_scope[(cols[1], cols[2])] = cols[4]
    if a.only:
        keep = set(a.only.split(",")); proposed = [p for p in proposed if p[1] in keep]
    if a.limit:
        proposed = proposed[:a.limit]
    identity_map = json.loads(a.identity_map.read_text()) if a.identity_map else {}
    if not isinstance(identity_map, dict):
        ap.error("identity map must be an object")
    applied = {r[1]: r[2] for r in read_names()}
    taken = set(applied.values())
    texts, idents = load_tree()
    by_file = {}
    for r in rows():
        if not r.get("source_row"):   # a link-list placement shares its home's file; the file is the home's
            by_file[layout_row_path(r, ROOT)] = r
    defined = {}
    for r in rows():
        for n in {r["func"], r.get("true_name")} | set(r.get("defs") or []):
            if n:
                defined.setdefault(n, r)
    done = {j["old"] for j in (json.loads(l) for l in JOURNAL.read_text().splitlines() if l.strip()) if j.get("outcome") == "applied"} if JOURNAL.exists() else set()
    from rename_precheck import validate_plan
    sweep = None
    print(f"{len(proposed)} proposed, {len(applied)} already in names.tsv", flush=True)
    tally = {}
    for addr, old, new, evidence in proposed:
        scope = proposed_scope.get((old, new), "")
        rec = {"addr": addr, "old": old, "new": new, "at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())}
        why = None
        explicit = identity_map.get(new) or identity_map.get(old)
        if explicit:
            row = next((r for r in rows() if r["id"] == explicit.get("row")), None)
            symbol = explicit.get("symbol", "")
            source = layout_row_path(row, ROOT) if row else None
            definition = applied.get(symbol, symbol)
            pattern = r"^[ \t]*[A-Za-z_][A-Za-z0-9_ \t*]*?\b" + re.escape(definition) + r"\s*\([^;{]*\)[^{;]*\{"
            if a.data or not re.fullmatch(r"func_[0-9A-Fa-f]{8}", symbol) or source not in texts or not re.search(pattern, own_source(row, ROOT)[0], re.M):
                raise ValueError("identity map does not name a current C definition: " + old)
            old = symbol; addr = "0x" + old[5:]
            rec.update({"old": old, "addr": addr, "identity_row": row["id"]})
        elif not a.data and old in defined:      # the C defines the function under its true-space symbol; the evidence may name the row
            drow = defined[old]; old = drow.get("true_name") or drow.get("func") or old; addr = "0x" + old[5:]
            rec.update({"old": old, "addr": addr})
        if old in applied or old in done:
            why = "already renamed to %s" % applied.get(old, new)
        elif not IDENT.match(new) or new.startswith("func_"):
            why = "not a readable identifier"
        elif new in taken or new in idents:
            why = "identifier already used in the tree"
        elif a.data and (not DATA_NAME.fullmatch(old) or addr.lower() != "0x" + old[2:].lower()):
            why = "data symbol and address must match (D_<addr>, 0x<addr>)"
        elif not a.data and old not in defined and not explicit:
            why = "no defining row in the tree"
        if why:
            tally["refused"] = tally.get("refused", 0) + 1
            if not a.dry_run: append_jsonl(JOURNAL, dict(rec, outcome="refused", reason=why))
            print(f"refuse {old} -> {new}: {why}"); continue
        pat = re.compile(r"\b" + re.escape(old) + r"\b")
        touched = {p: t for p, t in texts.items() if pat.search(t)} if not a.data or a.rewrite else {}
        if a.data and a.rewrite:     # the include/ declarations of the data symbol are renamed with its uses
            for h in sorted(INCLUDE.rglob("*.h")):
                ht = h.read_text(errors="replace")
                if pat.search(ht):
                    touched[h] = ht
        touched_rows = sorted({by_file[p]["id"] for p in touched if p in by_file})
        rec.update({"files": len(touched), "rows": touched_rows})
        new_texts = {p: pat.sub(new, t) for p, t in touched.items()}
        sweep = validate_plan(ROOT, [(addr, old, new, evidence, scope)], touched, new_texts,
                              identities=identity_map, restored=a.restored_uses, sweep=sweep)
        if a.dry_run:
            print(f"would rename {old} -> {new}: {len(touched)} files, {len(touched_rows)} rows"); continue
        # 2. names.tsv first: the scorer and the gate read the alias table when they compile
        atomic_io.write_text(NAMES, NAMES.read_text().rstrip("\n") + "\n" + names_line(addr, old, new, evidence, scope))
        # 3. rewrite
        for p, t in new_texts.items(): p.write_text(t)
        # 4. verify every touched row
        def one(rid):
            r = next(r for r in rows() if r["id"] == rid)
            p = layout_row_path(r, ROOT)
            v = verify(r, p, include_root=INCLUDE)
            return rid, v
        bad = []
        with ThreadPoolExecutor(max_workers=a.workers) as ex:
            for rid, v in ex.map(one, touched_rows):
                if not v.get("exact"):
                    bad.append((rid, v.get("status"), v.get("class"), v.get("total"), (v.get("err") or "")[-160:]))
        if bad:
            for p, t in touched.items(): p.write_text(t)
            atomic_io.write_text(NAMES, "".join(l for l in NAMES.read_text().splitlines(keepends=True) if not l.startswith(f"{addr}\t{old}\t{new}\t")))
            tally["reverted"] = tally.get("reverted", 0) + 1
            append_jsonl(JOURNAL, dict(rec, outcome="reverted", failures=bad[:5]))
            print(f"REVERT {old} -> {new}: {len(bad)} of {len(touched_rows)} rows not exact: {bad[:2]}", flush=True)
            continue
        texts.update(new_texts); idents.add(new); taken.add(new); applied[old] = new
        tally["applied"] = tally.get("applied", 0) + 1
        append_jsonl(JOURNAL, dict(rec, outcome="applied"))
        print(f"applied {old} -> {new}: {len(touched)} files, {len(touched_rows)} rows exact", flush=True)
    print("done:", tally)

if __name__ == "__main__":
    main()
