#!/usr/bin/env python3
"""bound_names.py [--root DIR] [--base REV] [--list] [--write-known]: the name of a further place of a shared source must fit what that place binds.

A shared source is compiled once; the link lists (config/link) say for each further place which addresses it takes instead of those of the home place.  A place can so take
another ROUTINE than the C text names: the source of set_current_entry_script_flag sets a flag, and at 46 of its places it clears one.  A row of config/names.tsv for
such a place that repeats the name of the source (alone or with a letter) is false, and it is refused here.
Two bound routines count as one when they are places of one source or when their names differ only in the monster or in the words that tell shared forms apart (role()).
Not seen: a place that takes other DATA only, and a name of its own that is false in another way.  The second is asked for the callback tables by callback_names.py.

tools/lint/bound_names_known.tsv lists the names that stay (name, address, count, reason).  It only gets shorter: a row that is no longer needed is refused too (--write-known
takes it out), and with --base a row that the list of that revision did not have.  Exit 0 clean, 1 refused, 2 usage."""
import argparse, collections, json, re, sys
from pathlib import Path

KNOWN = 'tools/lint/bound_names_known.tsv'


def lines(p): return [l for l in p.read_text(errors='replace').split('\n') if l]


def load(root):
    sys.path[:0] = [str(root/'tools/gate'), str(root/'tools'), str(root/'tools/lint')]
    import linklist as L
    num = lambda v: v if isinstance(v, int) else int(v, 16)
    E = {}
    for r, e in L.load(root)[2].items(): E[e['row']] = dict(e, foff=num(e['foff']), vma=num(e['vma']), bind={num(k): num(v) for k, v in (e.get('bindings') or {}).items()})
    return E


OLD_BELDO = {'bank_%x' % b for b in range(0x129B000, 0x12C5000, 0x6000)}                                 # these banks were linked against an older build of the resident programs
SHIFT = [(0x80030000, 0x3E8), (0x8003D000, 0x418), (0x8003EE00, 0x400), (0x8003F900, 0x40C), (0x80042400, 0x43C), (0x80044400, 0x464), (0x80048000, None),     # from an address of the old build to
         (0x80098D00, 0x1200), (0x80098F00, 0x1210), (0x800A0900, 0x1330), (0x800A3700, 0x1348), (0x800AC700, None)]                                             # the same routine in the released one


def released(image, a):
    """the address in the released build of a resident ROUTINE that an old bank names; other addresses as they are"""
    if image.split('/')[-1] not in OLD_BELDO: return a
    d = next((d for b, d in reversed(SHIFT) if a >= b), None); return a + d if d else a


class Names:
    def __init__(self, root, E):
        self.E = E; self.at = collections.defaultdict(dict); self.rows = collections.defaultdict(list); self.root = root; self.files = collections.defaultdict(set)
        for e in E.values(): self.at[e['row'].split('/')[0]][e['foff']] = e

        path = {}                                                                                  # the routines that stand once are in the ledger only: the row has the place, the layout the source
        for f in ('ledger/layout_inline.jsonl', 'ledger/layout.jsonl'):
            for l in lines(root/f): d = json.loads(l); path[d.get('id') or d.get('member_id')] = d.get('path') or d.get('tu_new') or ''
        self.unlinked, self.text, self.by = {}, {}, collections.defaultdict(list)
        for l in lines(root/'ledger/rows.jsonl'):
            d = json.loads(l); m = re.search(r'([0-9A-F]{8})$', d.get('true_name') or d.get('func') or d['id'])
            if d['id'] in E or d.get('foff') is None or not m: continue
            z = {'row': d['id'], 'home': d.get('source_row') or d['id'], 'tu': path.get(d['id'], ''), 'image': '', 'foff': d['foff'], 'vma': int(m[1], 16), 'bind': {}}
            self.by[z['vma']].append(z); self.unlinked[d['id']] = z; self.at[d['container']].setdefault(z['foff'], z)
        for e in E.values(): self.by[e['vma']].append(e)
        for l in lines(root/'config/names.tsv'):
            c = l.rstrip('\n').split('\t')
            if l[0] != '#' and len(c) > 3: self.rows[int(c[0], 16)].append(c)
        for p in (root/'src').rglob('*.c'):
            for m in re.finditer(r'^[A-Za-z][^\n;=]*?\b(\w+)\s*\([^;{]*\{', p.read_text(errors='replace'), re.M): self.files[m[1]].add(str(p.relative_to(root)))
        self.delta = {'dungeon': 0x7FFE5760, 'town': 0x8007D760}                                   # resident part: address - offset in the file

    def home(self, e):
        h = self.E.get(e['home']) or self.unlinked.get(e['home'], e); return next((c[2] for c in self.rows[h['vma']] if h['tu'] in self.files[c[2]]), Path(h['tu']).stem)

    def own(self, e):
        """rows of config/names.tsv of this further place.  A name that a source defines belongs to that source.  Of the others: the row that says where it stands (column 5), that
        names the source by its path or its routine, or that is alone at an address where one place stands"""
        out = []; box = e['row'].split('/')[0]; h = self.home(e)
        for c in self.rows[e['vma']]:
            if not c[1].startswith('func_') or self.files[c[2]]: continue
            if len(c) > 4 and c[4].strip():
                if '%s:0x%X' % (box, e['foff']) in c[4].upper().replace(box.upper(), box).replace('0X', '0x').split(','): out.append(c)
                continue
            said = re.findall(r'(?<![\w/.-])(src/[\w./-]+\.c)\b', c[3])
            if e['tu'] in said or len({x['home'] for x in self.by[e['vma']]}) == 1 or not said and re.search(r'\b%s\b' % re.escape(h), c[3]): out.append(c)
        return out

    def words(self, h):
        """the words of the routine at a home place: its own body, or the whole file when the body is not found"""
        if h['row'] not in self.text:
            t = (self.root/h['tu']).read_text(errors='replace') if h['tu'] and (self.root/h['tu']).is_file() else ''; n = self.home(h)
            t = re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"', ' ', t, flags=re.S)
            m = re.search(r'^[A-Za-z][^\n;=]*?\b%s\s*\([^;{]*\{' % re.escape(n), t, re.M); end = t.find('\n}', m.end()) if m else -1
            self.text[h['row']] = set(re.findall(r'[A-Za-z_]\w*', t[m.start():end] if m else t))
        return self.text[h['row']]

    def said(self, h, k):
        """the routine that the text of the home place means by the address k, which can stand in another image than the home; False when the text does not use that symbol: a
        link entry lists what its whole image binds"""
        t = self.words(h); rows = [c for c in self.rows[k] if c[1].startswith('func_')]
        for c in rows:
            if c[2] in t:
                z = next((z for z in self.by.get(k, ()) if z['tu'] in self.files[c[2]]), None); return (z['home'] if z else (k, (c[2],))), c[2]
        if rows and not {c[1] for c in rows} & t: return False
        return self.bound(h, k)

    def bound(self, e, a):
        """(key of the source, name of its own or of the source, exact?) of the routine at address a as seen from the place e; None when it is data or unknown"""
        box = e['row'].split('/')[0]; a = released(e['image'], a)
        for z in (self.at[box].get(e['foff'] + a - e['vma']), self.at[box].get(a - self.delta.get(box, 0))):
            if z: o = self.own(z) if z['home'] != z['row'] else []; return z['home'], o[0][2] if o else self.home(z), z['row']
        if 0x80140000 <= a or 0x80010000 <= a < 0x80026000 or a >= 0x80200000: return None                 # an address of the image itself, and no entry starts there: data
        f = [c[2] for c in self.rows[a] if c[1].startswith('func_')]
        mine = [n for n in f if any(p.startswith(('src/engine/', 'src/slus/', 'src/%s/' % box)) for p in self.files[n])] or f
        return ((a, tuple(mine)), '/'.join(mine[:3]) + ('?' if len(mine) > 1 else '')) if mine else None

    def word(self, a):
        return '/'.join([c[2] for c in self.rows[a]][:2]) or '0x%08X' % a


TURN = re.compile(r'(dispatch_\w*actions\w*|update_\w*(behavior|turn_action|_turn|turn_and_action|animation_and_dispatch))$')
MOTION = re.compile(r'update_\w*(motion_and_facing|callbacks_and_floor|callbacks_and_floor_motion|facing_and_contact|facing_and_ground|facing_motion_and_ground|movement_and_ground|movement_and_terrain|movement_and_contact|animation_and_ground|callbacks_and_motion)$')


ALIKE = dict.fromkeys(('find_eligible_entry', 'find_first_eligible_entry', 'find_first_eligible_entry_b'), 'find the entry')     # they differ in the rescan flag only


def role(name, mon):
    """what is left of a name without the monster, the slot and the words that only tell shared forms apart; the turn callback and the motion routine are one role each"""
    s = re.sub(r'^beldo_old_', '', name.rstrip('?')).split('/')[0]
    if TURN.match(s): return 'turn'
    if s in ALIKE: return ALIKE[s]
    if MOTION.match(s): return 'motion and facing'
    for m in mon: s = re.sub(r'(^|_)%s(?=_|$)' % m, r'\1', s)
    s = re.sub('_+', '_', s)
    s = re.sub(r'(^|_)(monster|actor|entity|hovering|grounded|slot_[a-g]|second|third|uncached|large|stored|own)(?=_|$)', r'\1', s)
    s = re.sub(r'^(begin|try|try_begin)_.*attack.*', 'begin attack', s); s = re.sub(r'^(choose|select)_.*(move|movement).*', 'choose a move', s)
    s = re.sub(r'^(begin|advance)_.*(path|hop_to_tile).*', 'path', s)
    s = re.sub('_+', '_', s); s = re.sub(r'carried.*', 'carried', s); s = re.sub(r'^(update_)?parent_motion$', 'update_carried', s); s = re.sub(r'replacement_(?=sprite_chain)', '', s); s = re.sub(r'^resolve_.*choice$', 'resolve choice', s)
    return re.sub('_+', '_', s).strip('_')


def survey(root, T=None):
    """(Names, {row of a further place: dict(rout, unk, data)}): what each place takes that differs from its home.  rout: routines of another role.  A bound copy that itself takes
    another role than its source (set_current_entry_script_flag, whose copy clears) counts as another routine; its difference stands in brackets."""
    T = T or {}; E = load(root); N = Names(root, E); D = {}
    mon = sorted({p.name for p in (root/'src/dungeon/monster').iterdir() if p.is_dir()} - {'common'}, key=len, reverse=True)
    plain = lambda n: role(T.get(n.rstrip('?'), n), mon)
    for e in sorted(E.values(), key=lambda e: (e['tu'], e['row'])):
        h = E.get(e['home'])
        if h is None or h['row'] == e['row']: continue
        d = D[e['row']] = dict(rout=[], unk=[], data=[], same=[])
        for k, v in sorted(e['bind'].items()):
            if k == v: continue
            a, b = N.said(h, k), N.bound(e, v)
            if a is False: continue
            if b and (not a or a[0] != b[0]) and any(z['vma'] == k or z['row'].endswith('%08X' % k) for z in (E.get(b[0]) or N.unlinked.get(b[0]),) if z): a = b      # the symbol of the home text stands at the source of the routine bound here
            if not a and not b: d['data'].append((N.word(k), N.word(v)))
            elif a and b and a[0] == b[0]: d['same'].append((a[1], b))
            elif not b: d['unk'].append((a[1], '0x%08X' % v))
            elif a and a[1] == 'init_town_map_sets_building_and_doors': d['data'].append((a[1], b[1]))                       # the routine of each scene that init_object_set_runtime_pointers calls
            elif not a or plain(a[1]) != plain(b[1]): d['rout'].append((a[1] if a else '0x%08X' % k, b[1]))
    first = {r: list(d['rout']) for r, d in D.items()}
    for r, d in D.items():
        for a, b in d['same']:
            if len(b) > 2 and first.get(b[2]) and b[2] != r and plain(a) not in ('turn', 'motion and facing'): d['rout'].append((a, '%s [%s]' % (b[1], '; '.join('%s -> %s' % x for x in first[b[2]][:3]))))
    return N, D


def letterless(n): return re.sub(r'_[b-z]$', '', n)


def scan(root):
    """[(name, address, place, source, [(routine at home, routine here)])] of the names that say the role of the source at a place with another role"""
    N, D = survey(root); scan.unsaid = unsaid(N, D); mon = sorted({p.name for p in (root/'src/dungeon/monster').iterdir() if p.is_dir()} - {'common'}, key=len, reverse=True) if (root/'src/dungeon/monster').is_dir() else []
    out = []
    for r, d in D.items():
        if not d['rout']: continue
        e = N.E[r]; h = N.home(e)
        for c in N.own(e) + [c for c in N.rows[e['vma']] if c[2] == h and N.E[e['home']]['vma'] != e['vma']]:
            if letterless(c[2]) == letterless(h) or role(letterless(c[2]), mon) == role(letterless(h), mon): out.append((c[2], '0x%08X' % e['vma'], r, e['tu'], d['rout']))
    return sorted(set((a, b, p, s, tuple(x)) for a, b, p, s, x in out)), len(D)


def unsaid(N, D):
    """names at the address of a further place that binds another role, whose row does not say of which source the place is: they are not asked"""
    out = set()
    for r, d in D.items():
        e = N.E[r]; own = {id(c) for c in N.own(e)}
        if d['rout']: out |= {(c[2], c[0]) for c in N.rows[e['vma']] if c[1].startswith('func_') and id(c) not in own and not N.files[c[2]] and not re.search(r'(?<![\w/.-])src/[\w./-]+\.c\b', c[3]) and not (len(c) > 4 and c[4].strip())}
    return sorted(out)


def known_rows(text):
    return [(n, a, int(k), why) for n, a, k, why in (l.split('\t') for l in text.splitlines() if l and not l.startswith(('#', 'name\t')))]


def verdict(root, found, known, keys, head, base, write, show, name):
    """the known list with a falling number, as one_form.py has it: (exit, lines).  found: [(key, line)]; name: the column of the routine, whose row follows when it is renamed"""
    sys.path.insert(0, str(root/'tools/lint')); from bare_ids import grown, list_faults, renamed, text_at
    p = root/known; text = p.read_text() if p.is_file() else ''; split = lambda t: [(*c[:keys], int(c[keys]), c[keys + 1]) for c in (l.split('\t') for l in t.splitlines() if l and not l.startswith('#') and l != head)]
    rows = split(text); out = list_faults(rows, keys)
    at = lambda t, n: {tuple(c[:2]) for c in (l.split('\t') for l in t.splitlines()) if len(c) > 2 and c[2] == n}
    if base:
        before = text_at(root, base, known); was = text_at(root, base, 'config/names.tsv'); now = (root/'config/names.tsv').read_text(); same = renamed(root, None, name, base)
        out += grown(rows, split(before), keys, lambda old, new: same(old, new) and bool(at(was, old[name]) & at(now, new[name]))) if before else []    # the same address: not one routine put right and another one made wrong
    have = collections.Counter(k for k, _ in found); allowed = {r[:keys]: r[keys] for r in rows}; new = [x for x in found if have[x[0]] > allowed.get(x[0], 0)]; gone = [r for r in rows if have[r[:keys]] < r[keys]]
    if write and gone:
        p.write_text('\n'.join([l for l in text.splitlines() if l.startswith('#') or l == head] + ['\t'.join((*r[:keys], str(min(r[keys], have[r[:keys]])), r[-1])) for r in rows if have[r[:keys]]]) + '\n'); gone = []
    out += [x[1] for x in (found if show else new)] + ['%s is listed and no longer found: run --write-known' % ' | '.join(r[:keys]) for r in gone]
    return 1 if new or gone or len(out) > len(found if show else new) else 0, out, len(new), len(rows)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); ap.add_argument('--root', type=Path, default='.'); ap.add_argument('--base', metavar='REV')
    ap.add_argument('--list', action='store_true'); ap.add_argument('--write-known', action='store_true'); a = ap.parse_args(argv); root = a.root.resolve()
    if not (root/'config/names.tsv').is_file(): print('%s holds no config/names.tsv' % root, file=sys.stderr); return 2
    found, n = scan(root)
    rc, out, new, listed = verdict(root, [((x[0], x[1]), '%s at %s (%s): the source is %s, and here %s: the name says the role of the source' % (x[0], x[1], x[2], x[3], '; '.join('%s is %s' % y for y in x[4][:3]))) for x in found], KNOWN, 2, 'name\taddress\tcount\treason', a.base, a.write_known, a.list, 0)
    if a.list: out += ['%s at %s: the row does not say of which source the place is: not asked' % x for x in scan.unsaid]
    print('\n'.join(out + ['bound names: %d further places, %d names of another role, %d listed, %d new; %d names not asked, their rows name no source' % (n, len(found), listed, new, len(scan.unsaid))])); return rc


if __name__ == '__main__': sys.exit(main())
