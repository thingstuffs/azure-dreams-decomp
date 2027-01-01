#!/usr/bin/env python3
"""callback_names.py [--root DIR] [--disc FILE] [--need-disc] [--base REV] [--list] [--table OUT.tsv] [--write-known]: the names of the callbacks of the monsters.

Every monster has a table of callbacks, and the index in it is the role: enum ActorState of include/dungeon/actor/state_ids.h has one meaning for all monsters.  So the name
of a callback follows from the table (FORM): index 0x10 is update_X_hop_to_tile, 0xA update_pushed_X.  The routine that runs the table each frame is update_X_motion_and_facing.
The tables are read from the disc in every slot, so a further place is asked by its own name.  A routine that serves several monsters may say monster, actor,
hovering_monster ... in the place of X, and any name may say more behind the role.  From 0x17 on an index belongs to the state enum of the monster, and only the monster has to be named.
A shared routine at several indices follows when it follows at one of them.

tools/lint/callback_names_known.tsv lists the names that stay (monster, index, name, count, reason).  It only gets shorter, as that of bound_names.py.  Its line `# places: N` is
the number of callbacks that were asked in all slots.  The disc does not change, so a smaller number means that a table is no longer read: refused, as is a table that cannot be
read (a call must be written table[x->action_id](...)), and with --base an N below that of the revision.
The disc (work/disc/containers, or --disc) is not published: without it nothing can be asked.  Then the last line begins with
NOT ASKED, which a caller counts apart from passed, and the exit is 0, or 3 with --need-disc.  Exit 0 clean, 1 refused, 2 usage."""
import argparse, collections, json, re, struct, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from bound_names import Names, lines, load, verdict

KNOWN, DISC = 'tools/lint/callback_names_known.tsv', 'work/disc/containers/DUNGEON_DUNGEON.BIN'
RESIDENT = 0x7FFE5760                                                                               # address - offset in the file, for the program that stays in memory
FORM = {0: 'update_X_arrival', 1: 'update_X_recall', 2: 'update_X_removal', 3: 'settle_X_on_free_tile', 4: 'update_X_random_warp', 5: 'wait_X_mp_recovery', 7: 'update_X_recoil|update_X_knock_back_recoil',
        8: 'update_X_defeat|remove_defeated_X', 0xA: 'update_pushed_X', 0xB: 'update_carried_X', 0xC: 'update_thrown_X', 0xD: 'update_sleeping_X', 0xE: 'noop_X', 0xF: 'walk_X_to_tile',
        0x10: 'update_X_hop_to_tile|walk_X_to_tile', 0x11: 'update_X_attack', 0x12: 'update_X_spell_cast', 0x13: 'update_X_fade_in', 0x14: 'fade_out_X|fade_out_and_remove_X', 0x15: 'update_X_floor_trap', 0x16: 'finish_X_fall'}
FRAME, OWN = 'update_X_motion_and_facing', 0x17
SHARED = r'(?:grounded_|hovering_)?(?:monster|actor)'
SECOND_HALF = {'pulunpa': 0x18}                                                                     # its table holds the roles twice
NAMED = {'manoeva': 'manoeva_item_disguise'}                                                        # the resident table in the folder of Manoeva is that of its disguise


def follows(role, monster, name):
    """does a name fit the role of an index (-1: runs the table each frame)"""
    name = re.sub(r'_[b-z]$', '', name)
    if name.startswith('noop_'): return True
    monster = '%s|%s' % (monster, re.sub('_(uncached|large)$', '', monster))                       # the second program of Kewne and the large Beldo share routines with the first
    if role >= OWN: return bool(re.search(r'(?:^|_)(?:%s|%s)(?:_|$)' % (monster, SHARED), name))
    forms = FRAME if role < 0 else FORM.get(role)
    if forms is None: return True
    for f in forms.split('|'):
        f = f.replace('attack', r'(?:\w+_)?attack').replace('X', '(?:%s|%s)' % (monster, SHARED))
        if re.match(f + r'(?:_\w+)?$', name): return True
    return False


def refs(b):
    """(offset, address) of every address that the words of a routine build with lui and addiu or lw"""
    out, hi = [], {}
    for i in range(0, len(b) & ~3, 4):
        x = struct.unpack_from('<I', b, i)[0]; op, rs, rt = x >> 26, x >> 21 & 31, x >> 16 & 31
        if op == 15: hi[rt] = (x & 0xFFFF) << 16
        elif op in (9, 0x23) and rs in hi: lo = x & 0xFFFF; out.append((i, (hi[rs] + (lo - 0x10000 if lo & 0x8000 else lo)) & 0xFFFFFFFF))
    return out


# a table is called at the action of the actor: table[actor->action_id](...), or its entry is put in a variable first, which is called after it
CALL = re.compile(r'(?:\b(?P<var>\w+)\s*=\s*)?(?:\([^();]*\)\s*)?\(?\s*\b(?P<table>\w+)\s*\)?\s*\[\s*\w+->action_id\s*\]\s*(?:\(|(?P<read>;))')

def called_tables(text):
    """the matches of CALL whose entry is called in the same routine"""
    return [m for m in CALL.finditer(text) if not m['read'] or m['var'] and re.search(r'\b%s\s*\)?\s*\(' % m['var'], text[m.end():].split('\n}', 1)[0])]


def tables(root, disc):
    """[(monster, slot, index or -1, name, source)] of every callback table, and what could not be read"""
    sys.path[:0] = [str(root/'tools/lint')]; import slot_copies as S
    N = Names(root, load(root)); kinds = S.species(root); by = {}; out, unread = [], []
    for e in N.at['dungeon'].values(): by.setdefault((e['tu'], N.home(e)) if e['row'] == e['home'] else None, e)
    members = {}
    for m in json.loads((root/'config/overlays/modules.json').read_text())['modules'] if (root/'config/overlays/modules.json').is_file() else []:
        if m['container'] == 'dungeon':
            for x in m['members']: members[x['foff'] + x.get('body_offset', 0)] = (x['source'], x['function'], x['size'] - x.get('body_offset', 0), x['id'])
    size = {}
    for l in lines(root/'ledger/rows.jsonl'): d = json.loads(l); size[d['id']] = d.get('size') or 0
    sym = collections.defaultdict(list)
    for a, rows in N.rows.items():
        for c in rows: sym[c[1]].append(c[2])
    def name(foff):
        """name of the routine that starts at a position of the disc: of the place itself, else of its source"""
        if foff in members: s, f, _, _ = members[foff]; return next((n for n in sym[f] if s in N.files[n]), f), s
        e = N.at['dungeon'].get(foff)
        if not e: return None
        o = N.own(e) if e['home'] != e['row'] else []; return (o[0][2] if o else N.home(e)), e['tu']
    where = {(s, next((n for n in sym[f] if s in N.files[n]), f)): (o, z, i) for o, (s, f, z, i) in members.items()}
    for (e_key, e) in by.items():
        if e_key: where.setdefault(e_key, (e['foff'], size.get(e['row'], 0), e['row']))
    kids = collections.defaultdict(list)
    for e in N.E.values(): kids[e['home']].append(e)
    for p in sorted((root/'src/dungeon').rglob('*.c')):
        t = p.read_text(errors='replace'); q = str(p.relative_to(root))
        for m in called_tables(t):
            fn = [x for x in re.finditer(r'^(?![ \t#/*}])[^\n;={}]*?\b(\w+)\s*\([^;{}]*\)\s*\{', t[:m.start()], re.M)][-1][1]
            table = {a for a, rows in N.rows.items() for c in rows if c[2] == m['table']}; h = where.get((q, fn))
            if not table or not h: unread.append('%s: %s' % (q, 'no address of ' + (m['table'] if not table else fn))); continue
            f, n, row = h; body = refs(disc[f:f + n]); k = [i for i, (_, x) in enumerate(body) if x in table]
            if not k: unread.append('%s: %s does not name %s' % (q, fn, m['table'])); continue
            vma = next((a for a, rows in N.rows.items() for c in rows if c[2] == fn), 0); folder = q.split('/')[-2] if '/monster/' in q else ''; got = []
            for pf, pv in [(e['foff'], e['vma']) for e in kids.get(row, ())] or [(f, vma)]:
                r = refs(disc[pf:pf + n]); s = S.place(pf); monster = str(kinds.get(s[0], s[0])) if s else NAMED.get(folder, folder) if pf < 0x100000 else folder
                got.append((monster, s[1] if s else '-', -1, *(name(pf) or (fn, q))))
                base = r[k[0]][1] - pv + pf if len(r) > k[0] else -1
                for i in range(48):
                    w = struct.unpack_from('<I', disc, base + 4 * i)[0] if 0 <= base + 4 * i < len(disc) - 4 else 1
                    if w and (w & 3 or not 0x80010000 <= w < 0x80200000): break
                    if not w: continue
                    z = name(w - pv + pf) if w >= 0x80100000 or abs(w - pv) < 0x20000 else None; z = z or name(w - RESIDENT) if 0x80060000 <= w < 0x80100000 else z
                    got.append((monster, s[1] if s else '-', i, *(z or ('func_%08X' % w, '-'))))
            out += got if folder else [g for g in got if g[0]]                                       # the player, the walls and the rock have tables of their own kind
    return out, unread


def scan(root, disc):
    """rows (monster, index, name, source, slots, follows) of all tables, what could not be read, the number of callbacks in all slots"""
    rows, unread = tables(root, disc); by = collections.defaultdict(set); indices = collections.defaultdict(set); out = []
    for m, slot, i, n, f in rows:
        r = i - SECOND_HALF.get(m, 99) if i >= SECOND_HALF.get(m, 99) else i; by[m, i, r, n, f].add(slot); indices[n].add((r, m))
    for (m, i, r, n, f), slots in sorted(by.items()): out.append((m, 'frame' if i < 0 else '0x%02X' % i, n, f, ''.join(sorted(slots)), follows(r, m, n) or any(follows(x, y, n) and x != r and x < OWN for x, y in indices[n])))
    return out, unread, len(rows)


def places(text): m = re.search(r'^# places: (\d+)$', text or '', re.M); return int(m[1]) if m else None


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); ap.add_argument('--root', type=Path, default='.'); ap.add_argument('--disc', type=Path); ap.add_argument('--need-disc', action='store_true', help='exit 3 when the disc is not here')
    ap.add_argument('--base', metavar='REV'); ap.add_argument('--list', action='store_true'); ap.add_argument('--table', type=Path); ap.add_argument('--write-known', action='store_true')
    a = ap.parse_args(argv); root = a.root.resolve(); disc = a.disc or root/DISC
    if not (root/'config/names.tsv').is_file(): print('%s holds no config/names.tsv' % root, file=sys.stderr); return 2
    if not disc.is_file(): print('NOT ASKED callback names: the dungeon container %s is missing; tools/setup.sh extracts it from your own disc image (docs/BUILD.md)' % disc); return 3 if a.need_disc else 0
    rows, unread, n = scan(root, disc.read_bytes()); p = root/KNOWN; asked = places(p.read_text()) if p.is_file() else None; more = ['not read: ' + u for u in unread]
    if a.table: a.table.write_text('monster\tindex\tname\tsource\tslots\tfollows\n' + ''.join('\t'.join((*r[:5], 'yes' if r[5] else 'no')) + '\n' for r in rows))
    bad = [((r[0], r[1], r[2]), '%s: index %s of %s is %s: the form is %s' % (r[3], r[1], r[0], r[2], FRAME if r[1] == 'frame' else FORM.get(int(r[1], 16) - (SECOND_HALF.get(r[0], 0) if int(r[1], 16) >= SECOND_HALF.get(r[0], 99) else 0), 'a name with the monster'))) for r in rows if not r[5]]
    rc, out, new, listed = verdict(root, bad, KNOWN, 3, 'monster\tindex\tname\tcount\treason', a.base, a.write_known, a.list, 2)
    if asked is None and p.is_file(): more.append('%s has no line `# places: %d`' % (KNOWN, n))
    if asked and n < asked: more.append('%d callbacks were asked, now %d: a table is no longer read' % (asked, n))
    if a.base:
        from bare_ids import text_at
        before = places(text_at(root, a.base, KNOWN))
        if before and (asked or 0) < before: more.append('%s: `# places: %d` was %d in the base' % (KNOWN, asked or 0, before))
    print('\n'.join(out + more + ['callback names: %d callbacks in all slots, %d places in the tables of %d monsters, %d do not follow, %d listed, %d new' % (n, len(rows), len({r[0] for r in rows}), len(bad), listed, new)])); return 1 if more else rc


if __name__ == '__main__': sys.exit(main())
