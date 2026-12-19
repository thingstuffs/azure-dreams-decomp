#!/usr/bin/env python3
"""Review module copy calls, preserving import addresses and recertifying whole modules.

Input is address_names.py's copy_holds.tsv. Only module_caller pairs qualify.
The same-image copy rule must hold in every caller image. Existing bindings of
the canonical home symbol, prototype floors and ambiguous families are held.
The source edit uses address_names.py's declaration and compiler screen rules.
An applied module must pass its normal retail and genuine-assembler gates.
Run module_member_rekey.py on the application before the full image proof: ordinary
placements of individual members retain their own reviewed import bindings.
"""
from __future__ import annotations

import argparse
import collections
import copy
import csv
import json
from pathlib import Path
import re
import sqlite3
import subprocess
import sys


def revised_imports(module, pairs, undefined):
    """Change only reviewed X -> H symbols; preserve all imported addresses."""
    original = {entry['symbol']: entry for entry in module['imports']}
    additions = {}
    old_symbols = set()
    for pair in pairs:
        home, target = pair['link'].split('>')
        old = original.get(target)
        if old is None or old['kind'] != 'function' or old['vma'] != int(target[-8:], 16):
            raise ValueError('old import is not a function at the reviewed address')
        if any(member['function'] == home for member in module['members']):
            raise ValueError('home symbol is defined in the module')
        previous = original.get(home) or additions.get(home)
        if previous and (previous['kind'] != 'function' or previous['vma'] != old['vma']):
            raise ValueError('home symbol is already bound elsewhere')
        if home not in undefined:
            raise ValueError('respelled home symbol is not imported')
        entry = dict(old, symbol=home)
        entry['basis'] = ('same-image copy of %s: home %s, original import %s at 0x%08X; '
                          'whole-module recertification preserves this address' %
                          (pair['new'], home, target, old['vma']))
        additions[home] = entry
        old_symbols.add(target)
    allowed = set(original) | set(additions)
    if undefined - allowed or set(original) - undefined - old_symbols:
        raise ValueError('unexpected import inventory change')
    result = []
    added = set()
    for entry in module['imports']:
        symbol = entry['symbol']
        if symbol in undefined:
            result.append(copy.deepcopy(entry))
            added.add(symbol)
        if symbol in old_symbols:
            for home, replacement in additions.items():
                if replacement['vma'] == entry['vma'] and home not in added:
                    result.append(replacement)
                    added.add(home)
    if {entry['symbol'] for entry in result} != undefined:
        raise ValueError('incomplete reviewed inventory')
    before = {entry['vma'] for entry in module['imports'] if entry['kind'] == 'function'}
    after = {entry['vma'] for entry in result if entry['kind'] == 'function'}
    if before != after:
        raise ValueError('function import address set changed')
    return result


def local_prototype(text, name):
    """A call statement is not a file-scope declaration that can be renamed."""
    import foreign_imports
    found, _scan = foreign_imports.local_sites(text, {name})
    return bool(found.get(name))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument('--pairs', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--workers', type=int, default=4)
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    root = args.root.resolve()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    sys.path[:0] = [str(root/'tools/headers'), str(root/'tools/gate')]
    import address_names as names
    import linklist
    import overlay_module_gate as gate
    tables = linklist.load(str(root))
    canonical = names.names_table(root)
    db = sqlite3.connect('file:'+str(root/'build/codemap.db')+'?mode=ro', uri=True)
    manifest_path = root/'config/overlays/modules.json'
    manifest_text = manifest_path.read_text()
    modules = {module['key']: module for module in gate.load_modules(root)}
    placement_path = root/'config/overlays/module_placements.json'
    placed_modules = {item['module'] for item in json.loads(placement_path.read_text())['placements']} if placement_path.exists() else set()
    floors = set()
    for line in (root/'ledger/prototype_floors.jsonl').read_text().splitlines():
        record = json.loads(line)
        floors.update((block['path'], record['name']) for block in record.get('blocking', []))
    reviews, candidates = [], []
    for pair in csv.DictReader(args.pairs.open(), delimiter='\t'):
        pair = dict(pair)
        why = None
        if pair.get('evidence') != 'module_caller':
            why = 'not_module_caller'
        home, target = pair['link'].split('>')
        if canonical.get(pair['old'], pair['old']) != target or canonical.get(pair['new'], pair['new']) != home:
            why = 'name_mapping_changed'
        owners = [module for module in modules.values() if pair['file'] in
                  {module['source'], *(member['source'] for member in module['members'])}]
        if len(owners) != 1:
            why = 'module_owner_not_unique'
        elif owners[0]['key'] in placed_modules:
            why = 'module_placement_inventory_requires_review'
        if (pair['file'], pair['old']) in floors or (pair['file'], pair['new']) in floors:
            why = 'prototype_floor'
        if why is None:
            module = owners[0]
            pair['module'] = module['key']
            try:
                revised_imports(module, [pair], {entry['symbol'] for entry in module['imports']} | {home})
                recipes = [r for r, in db.execute('select id from recipe where source=?', (pair['file'],))]
                images = {image for recipe in recipes for image, in
                          db.execute('select image from image_unit where recipe=?', (recipe,))}
                if not images:
                    raise ValueError('no production images')
                pair['images_reviewed'] = sorted(images)
                for image in images:
                    if linklist.copy_link_target(tables, image, int(home[-8:], 16)) != int(target[-8:], 16):
                        raise ValueError('copy is elsewhere in a caller image')
            except ValueError as error:
                why = str(error)
        if why is None:
            text = (root/pair['file']).read_text()
            visible = names.visible_declares(root, pair['file'], pair['new'], text)
            local = local_prototype(text, pair['old'])
            if not visible and not local:
                why = 'no_visible_prototype'
        pair['status'] = why or 'candidate'
        reviews.append(pair)
        if why is None:
            candidates.append(pair)
    (out/'review.json').write_text(json.dumps(reviews, indent=1)+'\n')
    print('review:', dict(collections.Counter(pair['status'] for pair in reviews)), flush=True)
    if not args.apply or not candidates:
        return
    fields = list(candidates[0])
    with (out/'plan.tsv').open('w') as file:
        writer = csv.DictWriter(file, fields, delimiter='\t', extrasaction='ignore')
        writer.writeheader()
        writer.writerows(candidates)
    names.screen(root, root/'build/codemap.db', out/'plan.tsv', out/'screen', min(4, args.workers))
    passed = {(row['file'], row['old']) for row in csv.DictReader((out/'screen/screen.tsv').open(), delimiter='\t')
              if row['verdict'] == 'pass'}
    groups = collections.defaultdict(list)
    for pair in candidates:
        if (pair['file'], pair['old']) in passed:
            groups[pair['module']].append(pair)
    results = []
    for key, pairs in sorted(groups.items()):
        module = modules[key]
        before = {pair['file']: (root/pair['file']).read_text() for pair in pairs}
        previous_manifest = manifest_path.read_text()
        module_out = out/'modules'/key
        try:
            by_file = collections.defaultdict(list)
            for pair in pairs:
                by_file[pair['file']].append((pair['old'], pair['new'], pair['new_header']))
            for file, edits in by_file.items():
                log = []
                if not names.apply_one(root, file, edits, log):
                    raise ValueError('source edit was empty')
                if any(row[-1].startswith('hold:') for row in log):
                    raise ValueError('source editor held a screened pair')
            try:
                gate.build(module, module_out/'inventory', root)
            except ValueError as error:
                if not (str(error).startswith('import inventory differs:') or
                        str(error) == 'exact import inventory differs'):
                    raise
            else:
                raise ValueError('module inventory did not change')
            symbols = subprocess.check_output(['mipsel-linux-gnu-nm', str(module_out/'inventory/module.o')], text=True)
            undefined = {columns[1] for line in symbols.splitlines() if len(columns := line.split()) == 2 and columns[0] == 'U'}
            new_module = copy.deepcopy(module)
            new_module['imports'] = revised_imports(module, pairs, undefined)
            current = json.loads(previous_manifest)
            index = next(i for i, item in enumerate(current['modules']) if item['key'] == key)
            current['modules'][index]['imports'] = new_module['imports']
            indent = next((n for n in (1, 2, 4) if json.dumps(json.loads(previous_manifest), indent=n)+'\n' == previous_manifest), 2)
            manifest_path.write_text(json.dumps(current, indent=indent)+'\n')
            receipt, binary = gate.build(new_module, module_out/'certified', root)
            if receipt['gate']['result'] != 'MATCH' or receipt['genuine']['result'] != 'MATCH':
                raise ValueError('module recertification did not match')
            result = dict(module=key, status='applied', pairs=len(pairs), gate=receipt['gate'], genuine=receipt['genuine'])
        except Exception as error:
            for file, text in before.items():
                (root/file).write_text(text)
            manifest_path.write_text(previous_manifest)
            result = dict(module=key, status='held', pairs=len(pairs), reason=str(error))
        results.append(result)
        (out/'results.json').write_text(json.dumps(results, indent=1)+'\n')
        print(key, result['status'], result.get('reason', ''), flush=True)



# ---- copy_of convergence: retarget a module's import rows and every view that keys them ----
#
# A placed copy converges on its family's text when it spells the canonical copy's symbols.  The module object then
# references the canonical symbol (D_80158A28) where it referenced its own (D_8014CA28); the module's import row keeps
# its address, so the relocation resolves to the same word (module_object_views' `relocated` path).  Every record
# that keys the row by its symbol moves in the same edit, or the module gate fails (KeyError in validate_asset):
#   config/overlays/modules.json                     the module's import row (symbol only; vma, foff, map kept)
#   <import evidence>.json views                     the row's view, re-keyed, its `symbol` respelled
#   <membership evidence>.json cohesion              external_symbols respelled (sorted)
#   config/overlays/module_placements.json           every placement of the module: its import row, and the
#   <placement evidence>.json views/descriptor       placement evidence's view and placement_descriptor import row
#   ledger/clone_sources.jsonl                       symbol maps of the families whose donor or copy is a member

def _json_dump_like(text, value):
    indent = next((n for n in (1, 2, 4) if json.dumps(json.loads(text), indent=n) + '\n' == text), 2)
    return json.dumps(value, indent=indent) + '\n'


def _rekey(mapping, old, new):
    """Same dict order, key old renamed new."""
    return {(new if k == old else k): v for k, v in mapping.items()}


def _retarget_view(doc, old, new, path):
    views = doc.get('views')
    if not isinstance(views, dict) or old not in views:
        raise ValueError('%s: no view keyed %s' % (path, old))
    if new in views:
        raise ValueError('%s: a view keyed %s already exists' % (path, new))
    views[old] = dict(views[old], symbol=new)
    doc['views'] = _rekey(views, old, new)


def retarget_imports(root, renames):
    """renames: {module key: {old symbol: new symbol}}.  Returns {relative path: new text} (nothing written).

    Refuses (ValueError) when an old symbol is not an import of the module, when a new symbol is already imported or
    defined by the module, when the row is runtime storage, or when a keyed view is missing."""
    root = Path(root)
    texts, docs = {}, {}

    def load(rel):
        if rel not in docs:
            texts[rel] = (root / rel).read_text()
            docs[rel] = json.loads(texts[rel])
        return docs[rel]

    manifest = load('config/overlays/modules.json')
    modules = {m['key']: m for m in manifest['modules']}
    placements_rel = 'config/overlays/module_placements.json'
    placements = load(placements_rel)['placements'] if (root / placements_rel).exists() else []
    member_functions = {}
    for key, mapping in renames.items():
        if key not in modules:
            raise ValueError('unknown module ' + key)
        m = modules[key]
        if len(set(mapping.values())) != len(mapping):
            raise ValueError('%s: two symbols retarget to one' % key)
        symbols = [d['symbol'] for d in m['imports']]
        local = {a['function'] for a in m['members']} | {d['symbol'] for d in m.get('owned_data', []) if d.get('symbol')}
        member_functions[key] = {a['function'] for a in m['members']}
        after = [mapping.get(s, s) for s in symbols]
        if len(set(after)) != len(after):
            raise ValueError('%s: a retargeted symbol is already imported' % key)
        for old, new in mapping.items():
            if old not in symbols:
                raise ValueError('%s: %s is not an import' % (key, old))
            if new in local:
                raise ValueError('%s: %s is defined in the module' % (key, new))
        for d in m['imports']:
            old = d['symbol']
            if old not in mapping:
                continue
            new = mapping[old]
            if d['kind'] == 'runtime_data':
                raise ValueError('%s: %s is runtime storage (runtime_views are not per image)' % (key, old))
            d['symbol'] = new
            if d['kind'] == 'data' and 'asset' in d:
                _retarget_view(load(d['evidence']), old, new, d['evidence'])
        if m.get('membership_evidence'):
            ev = load(m['membership_evidence'])
            cohesion = ev.get('cohesion')
            if isinstance(cohesion, dict) and isinstance(cohesion.get('external_symbols'), list):
                cohesion['external_symbols'] = sorted(mapping.get(s, s) for s in cohesion['external_symbols'])
        for p in placements:
            if p['module'] != key:
                continue
            for d in p['imports']:
                old = d['symbol']
                if old not in mapping:
                    continue
                new = mapping[old]
                if d['kind'] == 'runtime_data':
                    raise ValueError('%s: %s is runtime storage' % (p['key'], old))
                d['symbol'] = new
                if d['kind'] == 'data' and d.get('evidence'):
                    pe = load(d['evidence'])
                    if 'views' in pe and old in pe['views']:
                        _retarget_view(pe, old, new, d['evidence'])
                    elif pe.get('module') == p['module'] and 'placement' not in pe:
                        pass        # the module's own import evidence, already re-keyed above
                    else:
                        raise ValueError('%s: no view keyed %s' % (d['evidence'], old))
                    desc = pe.get('placement_descriptor')
                    if isinstance(desc, dict):
                        for e in desc.get('imports', []):
                            if e['symbol'] == old:
                                e['symbol'] = new
    # clone_sources: a donor that is a retargeted member spells the new symbol (map keys); a copy that is one
    # spells it in its own text (map values).  Entries that become identities are dropped (the lint treats equal
    # tokens as agreeing).
    ledger_rel = 'ledger/clone_sources.jsonl'
    if (root / ledger_rel).exists():
        old_text = (root / ledger_rel).read_text()
        lines, changed = [], False
        by_function = {}
        for key, mapping in renames.items():
            for f in member_functions[key]:
                by_function[f] = mapping
        for line in old_text.splitlines():
            if not line.strip():
                lines.append(line)
                continue
            rec = json.loads(line)
            donor_map = by_function.get(rec.get('donor'), {})
            touched = False
            for c in rec.get('copies', []):
                copy_map = by_function.get(c.get('address'), {})
                if not donor_map and not copy_map:
                    continue
                new_map = {}
                for k, v in c.get('map', {}).items():
                    k2, v2 = donor_map.get(k, k), copy_map.get(v, v)
                    if k2 != v2:
                        new_map[k2] = v2
                if new_map != c.get('map', {}):
                    c['map'] = new_map
                    touched = True
            changed |= touched
            lines.append(json.dumps(rec) if touched else line)
        if changed:
            texts[ledger_rel] = old_text
            docs[ledger_rel] = '\n'.join(lines) + ('\n' if old_text.endswith('\n') else '')
    out = {}
    for rel, doc in docs.items():
        new_text = doc if isinstance(doc, str) else _json_dump_like(texts[rel], doc)
        if new_text != texts[rel]:
            out[rel] = new_text
    return out


def add_imports(root, adds):
    """adds: {module key: [(symbol, vma)]}.  A data import the module did not have: the row (and its keyed view in the
    module's import evidence) is cloned from the module's nearest lower data import in the same evidence map, with
    vma and foff (vma - the map's delta, inside the map's file range) recomputed; inserted after that row; the
    membership cohesion external_symbols and any placement rows follow.  Returns {relative path: new text}.

    Refuses (ValueError) when the symbol is already imported or defined, when no data import of the module lies in a
    map that contains the address, or when the module has placements (their descriptors are not derived here)."""
    root = Path(root)
    texts, docs = {}, {}

    def load(rel):
        if rel not in docs:
            texts[rel] = (root / rel).read_text()
            docs[rel] = json.loads(texts[rel])
        return docs[rel]
    manifest = load('config/overlays/modules.json')
    modules = {m['key']: m for m in manifest['modules']}
    placements_rel = 'config/overlays/module_placements.json'
    placements = (json.loads((root / placements_rel).read_text())['placements']
                  if (root / placements_rel).exists() else [])
    for key, rows in adds.items():
        if key not in modules:
            raise ValueError('unknown module ' + key)
        m = modules[key]
        if any(p['module'] == key for p in placements):
            raise ValueError('%s has placements: add the import by hand' % key)
        for symbol, vma in rows:
            have = {d['symbol'] for d in m['imports']} | {a['function'] for a in m['members']}
            if symbol in have:
                raise ValueError('%s: %s is already imported or defined' % (key, symbol))
            best = None
            for i, d in enumerate(m['imports']):
                if d.get('kind') != 'data' or 'map' not in d or 'evidence' not in d:
                    continue
                mp = load(d['evidence']).get('maps', {}).get(d['map'])
                if not mp:
                    continue
                foff = vma - mp['delta']
                if mp['file_start'] <= foff < mp['file_end'] and d['vma'] <= vma and (best is None or d['vma'] > best[1]['vma']):
                    best = (i, d, foff)
            if best is None:
                raise ValueError('%s: no data import in a map that holds %#x' % (key, vma))
            i, like, foff = best
            row = dict(like, symbol=symbol, vma=vma, foff=foff)
            m['imports'].insert(i + 1, row)
            ev = load(like['evidence'])
            if like['symbol'] not in ev.get('views', {}):
                raise ValueError('%s: no view keyed %s' % (like['evidence'], like['symbol']))
            view = dict(ev['views'][like['symbol']], symbol=symbol, vma=vma, foff=foff)
            ev['views'][symbol] = view
            ev['views'] = dict(sorted(ev['views'].items(), key=lambda kv: list(ev['views']).index(kv[0])
                                      if kv[0] != symbol else list(ev['views']).index(like['symbol']) + 0.5))
            if m.get('membership_evidence'):
                mev = load(m['membership_evidence'])
                cohesion = mev.get('cohesion')
                if isinstance(cohesion, dict) and isinstance(cohesion.get('external_symbols'), list):
                    cohesion['external_symbols'] = sorted(set(cohesion['external_symbols']) | {symbol})
    out = {}
    for rel, doc in docs.items():
        new_text = _json_dump_like(texts[rel], doc)
        if new_text != texts[rel]:
            out[rel] = new_text
    return out


def retarget_main(argv):
    """module_copy_respell.py retarget --module KEY --map OLD=NEW [--map ...] [--module KEY --map ...] [--dry-run]"""
    renames, key = {}, None
    dry = False
    root = Path(__file__).resolve().parents[2]
    it = iter(argv)
    for arg in it:
        if arg == '--module':
            key = next(it)
            renames.setdefault(key, {})
        elif arg == '--map':
            old, new = next(it).split('=', 1)
            if key is None:
                raise SystemExit('--map needs a --module before it')
            renames[key][old] = new
        elif arg == '--root':
            root = Path(next(it)).resolve()
        elif arg == '--dry-run':
            dry = True
        else:
            raise SystemExit(retarget_main.__doc__)
    try:
        out = retarget_imports(root, renames)
    except ValueError as error:
        print('retarget: refused: %s' % error)
        return 1
    for rel, text in sorted(out.items()):
        print('retarget: %s %s' % ('would write' if dry else 'wrote', rel))
        if not dry:
            (root / rel).write_text(text)
    return 0


if __name__ == '__main__':
    if sys.argv[1:2] == ['retarget']:
        sys.exit(retarget_main(sys.argv[2:]))
    main()
