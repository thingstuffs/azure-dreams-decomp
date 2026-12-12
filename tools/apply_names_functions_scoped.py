"""Stage bank-specific function aliases without replacing earlier bank identities.

New-name scope keys and explicit {row, symbol} identities distinguish functions
that share a runtime address. The compiler already canonicalizes each readable
name independently. This path stages only; complete-TU and image proof remain
the caller's responsibility, just as for scoped data aliases.

An identity may also give "previous", a readable alias used by two
different module members. Split only the selected module's definition,
local references and private declarations. "previous_row" identifies
the one surviving definition so both names have an explicit location.
"""
import json
import re
import time
from pathlib import Path
import atomic_io

from apply_names_data import identifiers, inline_plan, rewrite
from source_layout import own_source, row_path, row_ids_for_paths
from layout_dependencies import consumer_paths


def definition(symbol, text):
    return re.search(r'^[ \t]*[A-Za-z_][A-Za-z0-9_ \t*]*?\b' +
                     re.escape(symbol) + r'\s*\([^;{]*\)\s*\{', text, re.M)


def member_location(modules, row, source, old, new):
    """Tie the readable definition to its canonical module member, including any entry prefix."""
    from name_scope import Location

    owners = [(m, r) for m in modules for r in m['members'] if r['id'] == row['id']]
    if len(owners) != 1:
        raise ValueError('need one module member: ' + new)
    module, member = owners[0]
    offset = member.get('body_offset', 0)
    if (module['source'] != source or member['source'] != source or member['function'] != old
            or member['vma'] + offset != int(old[5:], 16) or not 0 <= offset < member['size']
            or module['container'] != row.get('container') or row.get('foff') != member['foff']
            or row.get('source_row')):
        raise ValueError('module identity mismatch: ' + new)
    return module, Location(module['container'], member['foff'] + offset)


def variant_scope(root, modules, row, source, texts, selected, previous, old, new, names, survivor):
    from headers import cscan
    from name_scope import parse_scope
    from rename_precheck import CalleeSweep

    module, location = member_location(modules, row, source, old, new)
    prior = [r for r in names if r[2] == previous]
    if len(prior) != 1 or prior[0][1] != old or prior[0][3].startswith('copy_of=') or new == previous:
        raise ValueError('ambiguous previous alias: ' + new)
    spelling = new if any(r[2] == new for r in names) else previous
    required = {root / source}
    for header in module.get('headers', ()):
        if spelling in identifiers(texts[root / header]):
            required.add(root / header)
    if required != set(selected):
        raise ValueError('scope must cover exactly the module declarations: ' + new)
    remaining = {p for p, text in texts.items() if p not in selected and p.suffix == '.c'
                 and previous in text and definition(previous, cscan.mask(text))}
    if not remaining:
        raise ValueError('no other definition retains ' + previous)
    if not survivor or remaining != {row_path(survivor, root)} or not definition(
            previous, cscan.mask(own_source(survivor, root)[0])):
        raise ValueError('need exactly one retained definition: ' + previous)
    _, retained = member_location(modules, survivor, next(iter(remaining)).relative_to(root).as_posix(), old, previous)
    if retained == location:
        raise ValueError('shared module location: ' + previous)
    # The normal precheck examines changed references. An unchanged caller can
    # still select the other module at the very same virtual address.
    sweep = None
    for path, text in texts.items():
        if path in selected or path.suffix != '.c' or (previous not in text and new not in text):
            continue
        tokens = set(identifiers(text))
        for name, owner in ((previous, retained), (new, location)):
            if name not in tokens or (name == previous and path in remaining):
                continue
            sweep = sweep or CalleeSweep(root)
            file = path.relative_to(root).as_posix()
            if {loc for _, loc in sweep.targets(file, int(old[5:], 16))} != {owner}:
                raise ValueError(f'unresolved or conflicting caller of {name}: {file}')
    for _, symbol, name, _, scope in names:
        if name in (new, previous):
            want = location if name == new else retained
            if symbol != old or ((scope or name == new) and scope != str(want)):
                raise ValueError('module scope conflict: ' + name)
        elif scope and {location, retained}.intersection(parse_scope(scope)):
            raise ValueError('location already named: ' + name)
    return str(location), str(retained), prior[0]


def scope_retained(data, edits):
    """Edit only exact unscoped rows, preserving unrelated concurrent appends."""
    lines = data.splitlines(keepends=True)
    for before, after in edits.values():
        if lines.count(before) != 1:
            raise ValueError('retained alias changed before writing')
        lines[lines.index(before)] = after
    return b''.join(lines)


def main(a, N, complete, scopes):
    if not a.defer_verification or not a.identity_map:
        raise ValueError('bank function scopes require --defer-verification and --identity-map')
    if a.rename_existing or a.reference_map or a.hold_unproven_references:
        raise ValueError('bank function scopes append independent aliases; incompatible batch option')
    if set(scopes) != {r[2] for r in complete}:
        raise ValueError('bank function scopes must cover exactly the proposed new names')
    if len(scopes) != len(complete):
        raise ValueError('duplicate proposed function name')
    identities = json.loads(a.identity_map.read_text())
    if not isinstance(identities, dict):
        raise ValueError('identity map must be an object')
    paths = [p for folder in ('src', 'include') for p in (N.ROOT/folder).rglob('*')
             if p.suffix in ('.c', '.h') and p.is_file()]
    if any(p.is_symlink() or p.stat().st_size > 4*1024*1024 for p in paths):
        raise ValueError('source symlink or oversized source')
    texts = {p: p.read_text() for p in paths}
    names = N.read_names()
    configured = {(r[1], r[2]) for r in names}
    aliases = {new: old for old, new in configured}
    idents = {i for t in texts.values() for i in identifiers(t)}
    by_id = {r['id']: r for r in N.rows()}
    per_path, additions, seen = {}, [], set()
    previous_names, locations, retained_edits = {}, {}, {}
    modules = None
    # Validate the complete cohort before --only/--limit, so filtering cannot
    # conceal ambiguous scopes. No mutation happens until every guard passes.
    for addr, old, new, evidence in complete:
        if not re.fullmatch(r'func_[0-9A-Fa-f]{8}', old) or addr.lower() != '0x'+old[5:].lower():
            raise ValueError('function address mismatch: ' + old)
        if not re.fullmatch(r'[a-z][a-z0-9_]*', new) or not evidence:
            raise ValueError('invalid snake_case function name/evidence: ' + new)
        if new in seen:
            raise ValueError('duplicate proposed function name: ' + new)
        seen.add(new)
        if (old, new) not in configured and (new in aliases or new in idents):
            raise ValueError('identifier collision: ' + new)
        if new in aliases and aliases[new] != old:
            raise ValueError('configured name has a different identity: ' + new)
        rels = scopes[new]
        if not isinstance(rels, list) or not rels or not all(isinstance(p, str) for p in rels):
            raise ValueError('bank scope needs nonempty path lists: ' + new)
        selected = {}
        for rel in rels:
            p = Path(rel)
            if (p.is_absolute() or '..' in p.parts or not p.parts or
                    p.parts[0] not in ('src', 'include') or p.as_posix() != rel or
                    N.ROOT/p not in texts):
                raise ValueError('unknown or noncanonical bank scope path: ' + rel)
            selected[N.ROOT/p] = texts[N.ROOT/p]
        if a.path_prefix and set(selected) - set(N.scoped_texts(selected, a.path_prefix, N.ROOT)):
            raise ValueError('path prefix excludes a bank scope: ' + new)
        identity = identities.get(new)
        if not isinstance(identity, dict) or identity.get('symbol') != old:
            raise ValueError('bank scope needs a new-name definition identity: ' + new)
        row = by_id.get(identity.get('row'))
        source = row_path(row, N.ROOT) if row else None
        if source not in selected:
            raise ValueError('bank scope omits the defining source: ' + new)
        own = own_source(row, N.ROOT)[0]
        spelling = old
        if 'previous' in identity:
            from headers import cscan
            spelling = identity['previous']
            if not isinstance(spelling, str) or not re.fullmatch(r'[a-z][a-z0-9_]*', spelling):
                raise ValueError('invalid previous spelling: ' + new)
            if previous_names.setdefault(old, spelling) != spelling:
                raise ValueError('conflicting previous spellings: ' + old)
            if modules is None:
                modules = json.loads((N.ROOT/'config/overlays/modules.json').read_text())['modules']
            locations[new], retained, prior = variant_scope(
                N.ROOT, modules, row, source.relative_to(N.ROOT).as_posix(), texts, selected, spelling,
                old, new, names, by_id.get(identity.get('previous_row')))
            if not prior[4]:
                retained_edits[new] = (N.names_line(*prior).encode(), N.names_line(*prior[:4], retained).encode())
            own = cscan.mask(own)
        if not (definition(spelling, own) or ((old, new) in configured and definition(new, own))):
            raise ValueError('identity does not name a current definition: ' + new)
        for p in selected:
            local = per_path.setdefault(p, {})
            if spelling in local and local[spelling] != new:
                raise ValueError('overlapping bank scopes: ' + spelling + ': ' + p.relative_to(N.ROOT).as_posix())
            local[spelling] = new
        if (old, new) not in configured:
            additions.append((addr, old, new, evidence))
    proposed = complete
    if a.only:
        proposed = [r for r in proposed if r[1] in set(a.only.split(',')) or r[2] in set(a.only.split(','))]
    if a.limit:
        proposed = proposed[:a.limit]
    selected_names = {r[2] for r in proposed}
    additions = [r for r in additions if r[2] in selected_names]
    retained_edits = {k: v for k, v in retained_edits.items() if k in selected_names}
    if retained_edits:
        scope_retained(N.NAMES.read_bytes(), retained_edits)
    per_path = {p: {o:n for o,n in local.items() if n in selected_names} for p,local in per_path.items()}
    per_path = {p:local for p,local in per_path.items() if local}
    changed = {}
    for p, local in per_path.items():
        pat = re.compile(r'\b(?:'+'|'.join(map(re.escape,local))+r')\b')
        fresh = rewrite(texts[p], pat, local)
        if fresh != texts[p]:
            changed[p] = fresh
    from rename_precheck import validate_plan
    validate_plan(N.ROOT, proposed, texts, changed, identities=identities, previous_names=previous_names,
                  restored=getattr(a, 'restored_uses', None))
    metadata, rebases = inline_plan(N.ROOT, texts, changed, None, {}, path_mappings=per_path)
    affected = consumer_paths(N.ROOT, {p.relative_to(N.ROOT).as_posix() for p in changed})
    touched = sorted(row_ids_for_paths(affected, N.ROOT))
    receipt = dict(status='UNVERIFIED', new_aliases=len(additions), retained_scopes=len(retained_edits),
                   files=sorted(p.relative_to(N.ROOT).as_posix() for p in changed),
                   rows=touched, map=None, aliases={r[2]:r[1] for r in proposed},
                   scopes={r[2]:scopes[r[2]] for r in proposed}, inline_rebases=rebases,
                   required='independent complete-TU object identity and final scoped image proof')
    print(f"bank function batch: {len(additions)} new aliases; {len(changed)} files; UNVERIFIED staging", flush=True)
    if retained_edits:
        print(f"retained aliases receiving a scope: {len(retained_edits)}", flush=True)
    if a.dry_run:
        return receipt
    journal = getattr(a, 'staging_journal', None) or N.JOURNAL
    journal_existed = journal.exists()
    own_names, own_journal = [], []   # exactly the rows this run adds: the undo removes these and nothing else (other tools may append meanwhile)
    try:
        if additions:
            rows = [N.names_line(*r, scope=locations.get(r[2], '')).encode() for r in additions]
            atomic_io.append_rows(N.NAMES, rows); own_names = rows
        for p,t in changed.items():
            p.write_text(t)
        for p,pair in metadata.items():
            p.write_bytes(pair[1])
        for addr,old,new,evidence in additions:
            rec = dict(addr=addr, old=old, new=new,
                identity_row=identities[new]['row'], rewrite_paths=scopes[new],
                outcome='staged-unverified', batch=True,
                at=time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()))
            N.append_jsonl(journal, rec); own_journal.append((json.dumps(rec, separators=(",", ":")) + "\n").encode())
        if a.proof_log:
            a.proof_log.write_text(json.dumps(receipt,indent=2)+'\n')
        if retained_edits:
            atomic_io.update_bytes(N.NAMES, lambda data: scope_retained(data, retained_edits))
    except BaseException:
        atomic_io.remove_rows(N.NAMES, own_names)
        for p in changed:
            p.write_text(texts[p])
        for p,pair in metadata.items():
            p.write_bytes(pair[0])
        atomic_io.remove_rows(journal, own_journal)
        if not journal_existed and journal.exists() and journal.stat().st_size == 0:
            journal.unlink(missing_ok=True)
        raise
    return receipt
