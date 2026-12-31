"""Shared geometry and retail-byte evidence for original translation-unit recovery.

Geometry comes only from committed accounting:
  * the one-link image set is tools/link/combined.py's selection (the town load
    views, every dungeon bank, both engines) plus the SLUS, MAIN and OVMOVIE
    file views;
  * each image's complete byte map (link/<container>/<image>.tsv, read through
    tools/byte_map_format.py) gives its extent, VMA and ordered code entries;
  * per image, psylink order is .rdata, .text, .data: the bytes before the first
    code entry are the image's .rdata, the bytes after the last code entry are
    its .data/.sdata (the maps do not distinguish the two) and .bss is not in
    the file;
  * SLUS sections come from config/slus_006.14.yaml (game rodata, game text,
    resident data) and the PS-X EXE header.

Evidence (all re-checkable byte facts):
  J1  two functions loading the same anonymous string literal are one TU, with
      every function between them (a TU's .text is contiguous);
  J2  a TU-private literal (a string, or a jump table that the compiled one confirms) inside
      the private-literal pool interval of a proven group belongs to that TU, and so do its
      users;
  B1  equal string contents at two addresses lie in two TUs;
  B2  a nonzero .rdata alignment fill ends an object's .rdata block; it maps to a
      text edge through TU-private literals only (strings and confirmed jump
      tables);
  JT  switch tables (table_signs): the compiler asks for every table on a multiple of 8,
      counted from the start of its file's .rdata.  A table with an odd number of words, one
      zero word and the next table point to one TU; the next table without the zero word
      points to the start of a new TU, wherever the first table stands.
      Start and length of a table are those the compiler writes for our source
      (switch_tables.py); the scan of the disc only finds the place and must agree.
      The sign rests on two assumptions about the linker: it sets an object's .rdata on the
      next multiple of 4, and it adds nothing beyond that.  A zero word that a linker adds
      between two objects would look like a join.  Reasons to believe them: the linkers
      tried set the objects so; at 5 places in the game the word is missing, so there a new
      object starts on the very next word; inside one routine, where the answer is known, the
      word follows the odd table in 82 of 82 pairs.  No pair of routines with a known answer has
      been found, so this is a sign, not a proof;
  GP  a variable reached through the small-data register (gp_joins): the compiler tried here
      does that only in a file that defines the variable, so its users point to one TU.  Two
      files may both define a variable without a value.  An access by a built address says
      nothing.  This too is a sign, not a proof;
  M   pool order equals text order (consistency check, never absorbed).

Images that cannot be read are named in the skipped list with the reason, never dropped.  Tables
and routines that a sign cannot judge are counted under the reason.
"""
from __future__ import annotations

import json
import os
import re
import struct
import sys
from collections import defaultdict
from pathlib import Path

CONTAINER_FILES = {
    'main': 'work/disc/containers/MAIN_MAIN.BIN',
    'town': 'work/disc/containers/TOWN_TOWN.BIN',
    'dungeon': 'work/disc/containers/DUNGEON_DUNGEON.BIN',
    'ovmovie': 'work/disc/containers/OVMOVIE.BIN',
    'slus': 'baserom/slus_006.14',
}
FILE_VIEWS = ('slus/slus_bin', 'main/main_bin', 'ovmovie/ovmovie_bin')
SLUS_DELTA = 0x8002D000 - 0x800
# MAIN is one file view holding several load images; analyse the children that
# carry their own VMA.  The 0x21968 run is a partial engine instance whose
# .rdata is not in the file.
MAIN_CHILDREN = ('main/image_25c800', 'main/ll34_269000_80400000')
JR_RA = 0x03E00008
FILE_NAME = re.compile(rb'^[A-Za-z0-9_./\\-]+\.[cChHsS]$')


def num(x):
    if x is None:
        return None
    return int(x, 16) if isinstance(x, str) else int(x)


def lines(path):
    """The filled lines of a text file; none when there is no such file."""
    return [x for x in path.read_text().split('\n') if x.strip()] if path.exists() else []


def unit_file(out, unit):
    """The file of one unit in a folder of tu_evidence.py."""
    return Path(out) / 'units' / (unit.replace('/', '__') + '.json')


def listed_units(evidence):
    """The units that the last sweep of an evidence folder lists; without a list nothing in it counts."""
    listed = Path(evidence) / 'summary.json'
    if not listed.exists():
        raise SystemExit('no finished sweep in %s: summary.json is missing' % evidence)
    return [s['unit'] for s in json.loads(listed.read_text())]


def load_unit(evidence, name):
    if name not in listed_units(evidence):
        raise SystemExit('%s is not in the last sweep in %s' % (name, evidence))
    return json.loads(unit_file(evidence, name).read_text())


def load_units(evidence):
    names = listed_units(evidence)
    if not names:
        raise SystemExit('the last sweep in %s read no image' % evidence)
    return {name: json.loads(unit_file(evidence, name).read_text()) for name in names}


# ----------------------------------------------------------------- repository

class Repo:
    """Read-only view of the committed accounting a sweep needs."""

    def __init__(self, root):
        self.root = Path(root).resolve()
        sys.path[:0] = [str(self.root / 'tools'), str(self.root / 'tools/link')]
        self._blobs = {}
        self.rows = {}
        for line in lines(self.root / 'ledger/rows.jsonl'):
            r = json.loads(line)
            self.rows[r['id']] = r
        self.layout = {}
        for line in lines(self.root / 'ledger/layout.jsonl'):
            r = json.loads(line)
            self.layout[r['id']] = r['path']
        self.path_ids = defaultdict(list)
        for i, p in self.layout.items():
            self.path_ids[p].append(i)
        self.inlined = set()
        p = self.root / 'ledger/layout_inline.jsonl'
        if p.exists():
            for line in open(p):
                if line.strip():
                    self.inlined.add(json.loads(line)['member_id'])
        self.module_of = {}
        p = self.root / 'config/overlays/modules.json'
        if p.exists():
            for m in json.loads(p.read_text())['modules']:
                for a in m['members'] + m.get('data_members', []):
                    self.module_of[a['id']] = m['key']
        self.rows_by_container = defaultdict(list)
        for r in self.rows.values():
            if isinstance(r.get('foff'), int) and r.get('row_kind') != 'data':
                self.rows_by_container[r['container']].append(r)
        for v in self.rows_by_container.values():
            v.sort(key=lambda r: r['foff'])
        self.data_rows = defaultdict(dict)
        for r in self.rows.values():
            if r.get('row_kind') == 'data' and isinstance(r.get('foff'), int):
                self.data_rows[r['container']][r['foff']] = r
        self.modules_placed = {}                    # row of a place -> registered module
        for m, k in self.module_of.items():
            self.modules_placed[m] = k
        p = self.root / 'config/overlays/module_placements.json'
        if p.exists():
            for m in json.loads(p.read_text())['placements']:
                for a in m['members']:
                    self.modules_placed[a['row']] = m['module']
        self.tables = {}
        self._data = self._slus_rows = None
        self.slus_symbols = {}
        p = self.root / 'config/slus_006.14.symbols.txt'
        if p.exists():
            for line in open(p):
                m = re.match(r'\s*([A-Za-z_][\w.$]*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;(.*)', line)
                if m:
                    self.slus_symbols[int(m[2], 16)] = (m[1], 'func' in m[3])

        # names of overlay data: by address (these files), and by place in the container (names.tsv, the note or
        # the last column).  A name with an address only does not say which of the images there is meant
        self.overlay_symbols, self.placed_names, self.unplaced_names = set(), defaultdict(set), {}
        for name in ('dungeon_engine.symbols.txt', 'abs_syms.txt'):
            p = self.root / 'config/overlays' / name
            text = p.read_text() if p.exists() else ''
            for m in re.finditer(r'(?m)^\s*[A-Za-z_][\w.$]*\s*=\s*(0x[0-9A-Fa-f]+)', text):
                self.overlay_symbols.add(int(m[1], 16))
        for line in lines(self.root / 'config/names.tsv'):
            c = line.split('\t')
            if len(c) > 2 and re.match(r'D_[0-9A-F]{8}', c[1]):
                places = re.findall(r'(?i)\b(dungeon|town|main|slus|ovmovie)(?::| \+)(0x[0-9A-F]+)', ' '.join(c[3:]))
                for container, at in places:
                    self.placed_names[container.lower()].add(int(at, 16))
                if not places:
                    self.unplaced_names.setdefault(int(c[1][2:10], 16), set()).add(c[2])

    def slus_rows_of(self, name):
        """The rows of the executable that list a routine, by its func_<ADDRESS> name."""
        if self._slus_rows is None:
            self._slus_rows = defaultdict(list)
            for r in self.rows.values():
                for x in {r.get('func'), *(r.get('defs') or [])} if r['container'] == 'slus' else ():
                    self._slus_rows[x].append(r['id'])
        return self._slus_rows.get(name, ())

    def blob(self, container):
        if container not in self._blobs:
            self._blobs[container] = (self.root / CONTAINER_FILES[container]).read_bytes()
        return self._blobs[container]

    def registered_data(self, container, lo, hi):
        """Does a registered data record cover any byte of lo..hi of the container?"""
        if self._data is None:
            self._data = defaultdict(list)
            for c, rows in self.data_rows.items():
                self._data[c] += [(f, f + r['size']) for f, r in rows.items()]
            for c in ('town', 'dungeon'):
                for kind, size in (('switch_tables', 'size'), ('rodata_owners', 'rodata_size')):
                    for line in lines(self.root / ('config/overlays/%s.%s.jsonl' % (c, kind))):
                        r = json.loads(line)
                        self._data[c].append((num(r['foff']), num(r['foff']) + num(r[size])))
            p = self.root / 'config/overlays/modules.json'
            for m in json.loads(p.read_text())['modules'] if p.exists() else ():
                self._data[m['container']] += [(r['foff'], r['foff'] + r['size'])
                                               for r in m.get('data_members', []) + m.get('owned_data', [])]
            p = self.root / 'config/slus_modules.json'
            for m in json.loads(p.read_text())['modules'] if p.exists() else ():
                self._data['slus'] += [(r['vram'] - SLUS_DELTA, r['vram'] - SLUS_DELTA + r['size'])
                                       for r in m.get('data', [])]
        return any(a < hi and lo < b for a, b in self._data[container])

    def maps(self):
        from byte_map_format import load_documents
        return {d['image']: d for d, _ in load_documents(self.root / 'link', self.root)}

    def one_link_images(self):
        from graph import Graph
        from combined import selected_images
        docs = Graph(self.root / 'config/link_graph').documents()
        return list(FILE_VIEWS) + selected_images(docs)

    def home_path(self, home):
        return self.layout.get(home) or (self.rows.get(home) or {}).get('c_path')


# ------------------------------------------------------------------- geometry

def slus_geometry(root):
    """Game .rdata/.text/.data extents from the splat layout and EXE header."""
    segs = []
    for line in open(Path(root) / 'config/slus_006.14.yaml'):
        m = re.match(r'\s*- \[(0x[0-9a-fA-F]+)(?:,\s*([\w]+))?(?:,\s*([^\]]+))?\]', line)
        if m:
            segs.append((int(m[1], 16), m[2] or '', (m[3] or '').strip()))
    head = (Path(root) / CONTAINER_FILES['slus']).read_bytes()[:0x800]
    load, tsize = struct.unpack_from('<II', head, 0x18)
    gp = None
    for line in open(Path(root) / 'config/slus_006.14.yaml'):
        m = re.match(r'\s*gp_value:\s*(0x[0-9a-fA-F]+)', line)
        if m:
            gp = int(m[1], 16)
    rd_lo = next(o for o, t, n in segs if o == 0x800)
    tx_lo = next(o for o, t, n in segs if t == 'c')
    # library data may stand between two parts of the game's: .rdata ends where its last part does
    last = max(k for k, (o, t, n) in enumerate(segs) if t == 'bin' and rd_lo <= o < tx_lo)
    rd_hi = segs[last + 1][0]
    tx_hi = next(o for o, t, n in segs if o > tx_lo and t == 'asm' and n.startswith('psyq/'))
    data_lo = next(o for o, t, n in segs if o > tx_hi and t == 'bin' and o >= 0x3e000)
    return dict(delta=load - 0x800, rdata=(rd_lo, rd_hi), text=(tx_lo, tx_hi), data=(data_lo, 0x800 + tsize),
                gp=gp)


NO_MAP = 'no complete byte map under link/: only single routines of it are placed'


class Unread(Exception):
    """An image that gives no unit; the text is the reason."""


def decoded_images(root):
    """Compressed programs: their code is C but stands in no container as it runs, so no unit covers it."""
    out = []
    folder = Path(root) / 'config/decoded'
    for name in sorted(os.listdir(folder)):         # raises when the folder cannot be listed; glob would not
        if not name.endswith('.json'):
            continue
        d = json.loads((folder / name).read_text())
        if 'units' in d:
            out.append(dict(image=d['image'], unit=d['image'], reason='compressed on the disc: not read here'))
    return out


def code_entry(e):
    return 'kind' not in e or e['kind'] == 'code_region'


def units(repo, maps, images=None):
    """Analysis units for the one-link images (MAIN split into its load images), and what is not read."""
    out, skipped = [], []
    todo = []           # (name of the unit, image it belongs to)
    for image in repo.one_link_images() if images is None else images:
        if image == 'main/main_bin':
            todo += [(child, image) for child in MAIN_CHILDREN]
            skipped.append(dict(image=image, unit='main/main_bin@21968',
                                reason='instance_partial engine slice: its .rdata is not in the file'))
        else:
            todo.append((image, image))
    for name, image in todo:
        try:
            if name not in maps:
                raise Unread(NO_MAP)
            d = maps[name]
            repo.blob('slus' if name == 'slus/slus_bin' else d['container'])
            out.append(slus_unit(repo, d) if name == 'slus/slus_bin' else overlay_unit(repo, d, parent=image))
        except Unread as e:
            skipped.append(dict(image=image, unit=name, reason=str(e)))
        except OSError as e:
            skipped.append(dict(image=image, unit=name, reason='container not readable: %s' % (e.strerror or e)))
    return out, skipped


def overlay_unit(repo, d, parent):
    container = d['container']
    lo, size = num(d['foff']), num(d['size'])
    hi = lo + size
    ents = sorted(d['entries'], key=lambda e: num(e['foff']))
    code = [e for e in ents if code_entry(e)]
    if not code:
        raise Unread('no code entries')
    vma = num(d.get('vma'))
    if vma is None:
        # file view: derive the delta from registered rows; require one constant
        deltas = set()
        for e in code:
            for r in rows_in(repo, container, num(e['foff']), num(e['foff']) + e['size']):
                tn = r.get('true_name') or ''
                if re.fullmatch(r'func_[0-9A-F]{8}', tn):
                    deltas.add(int(tn[5:], 16) - r['foff'])
        if len(deltas) != 1:
            raise Unread('no single address: the rows give %d' % len(deltas))
        delta = deltas.pop()
    else:
        delta = vma - lo
    tx_lo = num(code[0]['foff'])
    tx_hi = num(code[-1]['foff']) + code[-1]['size']
    gaps = []
    entries = []
    for e in ents:
        f = num(e['foff'])
        if tx_lo <= f < tx_hi:
            if code_entry(e):
                entries.append(dict(foff=f, size=e['size'], row=e.get('row'), home=e.get('home'),
                                    kind='tu' if 'kind' not in e else 'code_region'))
            else:
                gaps.append(dict(foff=f, size=e['size'], kind=e['kind']))
    post = [dict(foff=num(e['foff']), size=e['size'], kind=e['kind']) for e in ents
            if num(e['foff']) >= tx_hi and e.get('kind') in ('data', 'asset')]
    pre = [dict(foff=num(e['foff']), size=e['size'], kind=e['kind']) for e in ents
           if num(e['foff']) < tx_lo and e.get('kind') in ('data', 'asset')]
    # the image's first/last code entry is a TU edge only when the bytes outside
    # the text are fully classified as non-code next to it
    before = [e for e in ents if num(e['foff']) < tx_lo]
    after = [e for e in ents if num(e['foff']) >= tx_hi]
    start_edge = all(e.get('kind') in ('data', 'asset', 'padding') for e in before)
    end_edge = bool(after) and after[0].get('kind') in ('data', 'asset', 'padding') or not after
    return dict(unit=d['image'], image=parent, container=container, extent=(lo, hi), delta=delta,
                rdata=(lo, tx_lo), text=(tx_lo, tx_hi), data=(tx_hi, hi), gp=None, entries=entries,
                text_gaps=gaps, pre_data=pre, post_data=post, start_edge=start_edge, end_edge=end_edge,
                symbols={num(x) for pair in (d.get('symbols') or {}).items() for x in pair if str(x).startswith('0x')})


def slus_unit(repo, d):
    g = slus_geometry(repo.root)
    tx_lo, tx_hi = g['text']
    return dict(unit='slus/slus_bin', image='slus/slus_bin', container='slus', extent=(0, num(d['size'])),
                delta=g['delta'], rdata=g['rdata'], text=g['text'], data=g['data'], gp=g['gp'],
                entries=[], text_gaps=[], pre_data=[], post_data=[], slus=True, start_edge=True, end_edge=True)


def rows_in(repo, container, lo, hi):
    rs = repo.rows_by_container.get(container, [])
    import bisect
    keys = [r['foff'] for r in rs]
    i = bisect.bisect_left(keys, lo)
    out = []
    while i < len(rs) and rs[i]['foff'] < hi:
        out.append(rs[i])
        i += 1
    return out


def slus_function_rows(repo):
    """SLUS function vma -> (row id, source path) from the registered partitions."""
    out = {}
    for r in repo.rows.values():
        if r['container'] != 'slus':
            continue
        for name in [r.get('func')] + list(r.get('defs') or []):
            if name and re.fullmatch(r'func_[0-9A-F]{8}', name):
                out.setdefault(int(name[5:], 16), (r['id'], r['c_path']))
    return out


def functions(repo, u, data):
    """Ordered function list [(foff, end, row, home, origin)] over the unit's text."""
    tx_lo, tx_hi = u['text']
    starts = {}
    if u.get('slus'):
        frows = slus_function_rows(repo)
        for v, (rid, path) in frows.items():
            f = v - u['delta']
            if tx_lo <= f < tx_hi:
                starts[f] = (rid, rid, 'row')
        for v, (name, isfunc) in repo.slus_symbols.items():
            f = v - u['delta']
            if isfunc and tx_lo <= f < tx_hi and f not in starts:
                starts[f] = (None, None, 'symbol')
    else:
        for e in u['entries']:
            if e['kind'] == 'tu':
                starts[e['foff']] = (e['row'], e['home'], 'row')
            else:
                for r in rows_in(repo, u['container'], e['foff'], e['foff'] + e['size']):
                    if r['foff'] not in starts:
                        # a twin row's code is its source row's code (a placement of that home)
                        starts[r['foff']] = (r['id'], r.get('source_row') or r['id'], 'region_row')
                starts.setdefault(e['foff'], (None, None, 'region'))
    gap_set = [(g['foff'], g['foff'] + g['size']) for g in u['text_gaps']]
    off = tx_lo
    while off < tx_hi:
        if any(a <= off < b for a, b in gap_set):
            off += 4
            continue
        if struct.unpack_from('<I', data, off)[0] == JR_RA:
            nxt = off + 8
            while nxt < tx_hi and struct.unpack_from('<I', data, nxt)[0] == 0:
                nxt += 4
            if nxt < tx_hi and nxt not in starts and not any(a <= nxt < b for a, b in gap_set):
                starts[nxt] = (None, None, 'jr_ra')
            off += 8
        else:
            off += 4
    for a, b in gap_set:
        starts[a] = ('#gap', None, 'gap')
    keys = sorted(starts)
    out = []
    for i, a in enumerate(keys):
        b = keys[i + 1] if i + 1 < len(keys) else tx_hi
        row, home, origin = starts[a]
        if row == '#gap':
            continue
        out.append([a, b, row, home, origin])
    # unregistered starts inside a registered TU entry belong to that entry's source file
    owner = None
    for f in out:
        if f[4] == 'row' or f[4] == 'region_row':
            r = repo.rows.get(f[2]) or {}
            owner = (f[0], f[0] + (r.get('size') or (f[1] - f[0])), f[2], f[3])
        elif f[4] == 'jr_ra' and owner and owner[0] < f[0] < owner[1]:
            f[4] = 'inside:' + owner[2]
            f[3] = owner[3]
    return out


# ------------------------------------------------------------------ reference scan

LOADSTORE = {0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x32, 0x3A}


def _s16(x):
    return x - 0x10000 if x & 0x8000 else x


def _dest(w):
    op = w >> 26
    if op == 0:
        return (w >> 11) & 31
    if op in (0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F) or 0x20 <= op <= 0x26:
        return (w >> 16) & 31
    if op == 0x03:
        return 31
    if op == 0x12 and ((w >> 21) & 31) in (0, 2):
        return (w >> 16) & 31
    return None


def scan(data, foff, size, delta, gp=None):
    """Yield (inst_foff, kind, address): lui+addiu/ori/load/store pairs and gp refs.

    Linear, no control flow: a split across a branch join is missed (conservative).
    """
    hi = {}
    words = struct.unpack_from('<%dI' % (size // 4), data, foff)
    for k, w in enumerate(words):
        off = foff + 4 * k
        op = w >> 26
        rs = (w >> 21) & 31
        if op == 0x0F:
            hi[(w >> 16) & 31] = (w & 0xFFFF) << 16
            continue
        imm = w & 0xFFFF
        if op in (0x09, 0x0D) and rs in hi:
            yield off, 'addr', (hi[rs] + (_s16(imm) if op == 0x09 else imm)) & 0xFFFFFFFF
        elif op in LOADSTORE and rs in hi:
            yield off, 'mem', (hi[rs] + _s16(imm)) & 0xFFFFFFFF
        elif op in LOADSTORE and gp is not None and rs == 28:
            yield off, 'gp', (gp + _s16(imm)) & 0xFFFFFFFF
        elif op == 0x09 and gp is not None and rs == 28:
            yield off, 'gpaddr', (gp + _s16(imm)) & 0xFFFFFFFF
        d = _dest(w)
        if d is not None:
            hi.pop(d, None)
        if w == JR_RA:
            hi.clear()


def text_string(data, off, limit):
    """NUL-terminated ASCII/Shift-JIS text of >= 2 bytes, else None."""
    end = data.find(b'\0', off, min(limit, off + 512))
    if end - off < 2:
        return None
    s = data[off:end]
    i = 0
    while i < len(s):
        c = s[i]
        if 0x20 <= c < 0x7F or c in (9, 10):
            i += 1
        elif 0xA1 <= c <= 0xDF:
            i += 1
        elif (0x81 <= c <= 0x9F or 0xE0 <= c <= 0xEF) and i + 1 < len(s) and \
                (0x40 <= s[i + 1] <= 0x7E or 0x80 <= s[i + 1] <= 0xFC):
            i += 2
        else:
            return None
    return s


def dirty_fills(data, lo, hi):
    """(fill_foff, nbytes, bytes) for text runs whose alignment tail is nonzero.

    gcc/ASPSX fill .align gaps inside a section with zeros; a nonzero tail marks
    the end of an object's section contribution.
    """
    off = lo + ((-lo) % 4)
    while off < hi:
        s = text_string(data, off, hi)
        if s is None:
            off += 4
            continue
        end = off + len(s) + 1
        tail = (-end) % 4
        if tail and end + tail <= hi and any(data[end:end + tail]):
            yield end, tail, bytes(data[end:end + tail])
        off = end + tail


# The registered compiler of a routine (ledger/rows.jsonl, `cell`) is the one whose output the build
# compares with the disc.  The switch-table sign counts only for this one.  Every compiler of the
# family asks for the same multiple of 8, but all tables that a unit reads today come from this one,
# so for the others nothing on the disc confirms the sign.
TABLE_CELL = '2.7.2-cdk'


def fits(words, start, end, targets):
    """Are these words of the disc the table that the compiler writes?  start/end: the routine;
    targets: for each word the number of instructions before its target.  Only the order of the targets and
    which of them are equal is compared, not their distances: the assembler may still add instructions."""
    if len(words) != len(targets) or any(w % 4 or not start <= w < end for w in words):
        return False
    at = sorted(zip(targets, words))
    return all((w1 == w2) if n1 == n2 else (w1 < w2) for (n1, w1), (n2, w2) in zip(at, at[1:]))


def read_tables(path, layout):
    """Row id -> {func_<ADDRESS>: [targets of table 0, 1, ...]} from a file of switch_tables.py.

    layout: row id -> source of today; a file that was written for other sources stops the run."""
    out = defaultdict(lambda: defaultdict(list))
    for line in lines(Path(path)):
        r = json.loads(line)
        if layout.get(r['id']) != r['source']:
            raise SystemExit('%s: %s has another source now; write the file again' % (path, r['id']))
        assert len(out[r['id']][r['func']]) == r['table'], r
        out[r['id']][r['func']].append(r['targets'])
    return {k: dict(v) for k, v in out.items()}


def compiled_tables(repo, f, vma, offset=0):
    """The compiled tables of one routine of a unit (functions() entry), or None: no record.

    A record counts only for the routine that it was written for: the row that holds the source, and in
    that row the routine `offset` bytes after its start.  In the executable the address names the routine,
    and the rows that list this address must come from one source."""
    if f[2] and f[2].startswith('slus/'):
        name = 'func_%08X' % vma
        rows = [i for i in repo.slus_rows_of(name) if name in repo.tables.get(i, ())]
        return repo.tables[rows[0]][name] if len({repo.layout.get(i) for i in rows}) == 1 else None
    for row in (f[3], f[2]):
        seen = set()
        while row and row not in seen:              # a copy is compiled from the source of its source row
            seen.add(row)
            r = repo.rows.get(row) or {}
            for name in (r.get('func'), r.get('true_name')):
                if name and re.fullmatch(r'func_[0-9A-F]{8}', name):
                    have = repo.tables.get(row, {}).get('func_%08X' % (int(name[5:], 16) + offset))
                    if have:
                        return have
            row = r.get('source_row')
    return None


def table_places(tables, starts, read, lo, hi):
    """Every way to set all compiled tables of a routine lo..hi, in their order and without overlap, on the
    addresses `starts` that it names.  read(address, n): n words of the disc, or None.  A way is a tuple of
    (address, length)."""
    ways = [()]
    for t in tables:
        fit = [(a, len(t)) for a in sorted(starts) if fits(read(a, len(t)) or (), lo, hi, t)]
        ways = [w + (p,) for w in ways for p in fit if not w or p[0] >= w[-1][0] + 4 * w[-1][1]]
    return ways


def table_signs(data, base, limit, tables, cells, claimed):
    """What each pair of neighbouring switch tables says about the file they come from.

    data/base: the bytes and the address of data[0]; limit: end address of .rdata;
    tables: {address: (routine index, words, '')}, or (_, _, reason) for one that cannot be judged;
    cells: registered compiler per routine (None: not registered); claimed(lo, hi): what data row, symbol
    or reference lies in these bytes, or None.
    Returns (signs, silent): signs is a list of dict(sign='join'|'new', left, right, at, words)
    with left < right as routine indexes, silent counts the pairs that say nothing, by reason."""
    signs, silent = [], defaultdict(int)
    addrs = sorted(tables)
    for a, b in zip(addrs, addrs[1:]):
        (i, n, why), (j, _, why2) = tables[a], tables[b]
        if why or why2:
            silent[why or why2] += 1
            continue
        if i == j:
            silent['same routine'] += 1
            continue
        lo, hi = min(i, j), max(i, j)
        if cells[i] is None or cells[j] is None:
            silent['compiler not registered'] += 1
            continue
        if cells[i] != TABLE_CELL or cells[j] != TABLE_CELL:
            silent['another compiler'] += 1
            continue
        if {c for c in cells[lo:hi + 1] if c} != {TABLE_CELL}:
            silent['another compiler between'] += 1
            continue
        end = a + 4 * n
        if b - end not in (0, 4) or b > limit:
            silent['other data between'] += 1
        elif n % 2 == 0:
            silent['even table' if b == end else 'other data between'] += 1
        elif b == end + 4 and any(data[end - base:b - base]):
            silent['other data between'] += 1
        elif b == end + 4 and claimed(end, b):
            silent['the zero word belongs to ' + claimed(end, b)] += 1
        elif j < i:
            silent['tables not in routine order'] += 1
        else:
            signs.append(dict(sign='join' if b > end else 'new', left=i, right=j, at='%08X' % b, words=n))
    return signs, dict(silent)


def gp_joins(gp_users):
    """Joins from variables that two or more routines reach through the small-data register."""
    return [dict(at='%08X' % addr, left=min(us), right=max(us), users=sorted(us))
            for addr, us in sorted(gp_users.items()) if len(us) > 1]


class DSU:
    def __init__(self, n):
        self.p = list(range(n))

    def find(self, x):
        while self.p[x] != x:
            self.p[x] = self.p[self.p[x]]
            x = self.p[x]
        return x

    def union(self, a, b):
        a, b = self.find(a), self.find(b)
        if a != b:
            self.p[max(a, b)] = min(a, b)
            return True
        return False


# ------------------------------------------------------------------- analysis

def analyse(repo, u):
    data = repo.blob(u['container'])
    delta = u['delta']
    f2v = lambda f: f + delta
    rd_lo, rd_hi = u['rdata']
    tx_lo, tx_hi = u['text']
    da_lo, da_hi = u['data']
    funcs = functions(repo, u, data)
    n = len(funcs)
    v_rd = (f2v(rd_lo), f2v(rd_hi))
    v_da = (f2v(da_lo), f2v(da_hi))
    v_end = f2v(u['extent'][1])
    refs = [set() for _ in range(n)]            # .rdata addresses
    drefs = [set() for _ in range(n)]           # post-text .data/.sdata addresses
    users = defaultdict(set)
    kinds = defaultdict(set)
    data_users = defaultdict(set)               # post-text .data/.sdata addresses
    bss_users = defaultdict(set)                # beyond the image (bss candidates)
    calls = [set() for _ in range(n)]          # jal targets (vma)
    brefs = [set() for _ in range(n)]           # bss-candidate addresses
    xrefs = [set() for _ in range(n)]           # addresses outside this image (resident storage)
    gp_users = defaultdict(set)                 # variables reached through the small-data register
    gp_blind = set()                            # routines that use it in an image whose value is not known
    for i, (a, b, *_rest) in enumerate(funcs):
        for w in struct.unpack_from('<%dI' % ((b - a) // 4), data, a):
            if w >> 26 == 0x03:
                calls[i].add(((f2v(a) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)))
            if u.get('gp') is None and w >> 21 & 31 == 28 and (w >> 26 in LOADSTORE or w >> 26 == 0x09):
                gp_blind.add(i)
        for _, kind, addr in scan(data, a, b - a, delta, u.get('gp')):
            if kind in ('gp', 'gpaddr'):
                gp_users[addr].add(i)
            if v_rd[0] <= addr < v_rd[1]:
                refs[i].add(addr)
                users[addr].add(i)
                kinds[addr].add(kind)
            elif v_da[0] <= addr < v_da[1]:
                data_users[addr].add(i)
                drefs[i].add(addr)
            elif kind in ('gp', 'gpaddr') or v_end <= addr < v_end + 0x40000:
                if not (f2v(tx_lo) <= addr < f2v(tx_hi)):
                    bss_users[addr].add(i)
                    brefs[i].add(addr)
            elif not (f2v(tx_lo) <= addr < f2v(tx_hi)) and addr >= 0x80000000:
                xrefs[i].add(addr)
    # string literals and jump tables (TU-private)
    content = {}
    for a in users:
        s = text_string(data, a - delta, rd_hi)
        if s is not None:
            content[a] = s
    # the scan finds where a table starts and how far it seems to go; the compiled table must agree
    jtab, judged = {}, {}
    own_tables, ways, start = {}, {}, 0

    def read(a, k):
        return struct.unpack_from('<%dI' % k, data, a - delta) if a - delta + 4 * k <= rd_hi else None
    for i, f in enumerate(funcs):
        if not f[4].startswith('inside:'):
            start = f[0]
        own_tables[i] = compiled_tables(repo, f, f2v(f[0]), f[0] - start)
        if own_tables[i]:
            ways[i] = table_places(own_tables[i], [a for a in refs[i] if a % 4 == 0], read, f2v(f[0]), f2v(f[1]))
    for a, us in sorted(users.items()):
        if a in content or a % 4:
            continue
        at = {}
        for i in us:
            fa, fb = f2v(funcs[i][0]), f2v(funcs[i][1])
            k, off = 0, a - delta
            # it ends where its words leave the routine, or where the code names another address
            while (off + 4 <= rd_hi and fa <= struct.unpack_from('<I', data, off)[0] < fb and
                   (not k or off + delta not in users)):
                k += 1
                off += 4
            if k:
                at[i] = k
        if len(us) > 1:
            if at:
                judged[a] = (None, None, 'table used by two routines')
            continue
        for i, k in at.items():
            # the run is a table only if every way to place all tables of the routine puts one exactly there
            hits = sum((a, k) in way for way in ways.get(i, ()))
            if own_tables[i] or k >= 2:
                judged[a] = (i, k, 'no compiled table to compare' if not own_tables[i] else
                             'a compiled table of the routine has no place' if not ways[i] else
                             'differs from the compiled table' if not hits else
                             'the compiled tables fit in several ways' if hits < len(ways[i]) else '')
            if k >= 2:
                jtab[a] = (i, k)
    strings = {a: u_ for a, u_ in users.items() if a in content}
    private = dict(strings)
    private.update({a: users[a] for a, x in judged.items() if not x[2]})     # a rejected run proves nothing
    # named-const caveat: literal address named, a data row, or stored as a word in data
    words = set()
    for lo, hi in [(rd_lo, rd_hi), (da_lo, da_hi)]:
        lo4 = lo + ((-lo) % 4)
        if hi > lo4:
            words.update(struct.unpack_from('<%dI' % ((hi - lo4) // 4), data, lo4))
    caveat = {}
    for a in strings:
        why = []
        if u.get('slus') and a in repo.slus_symbols and not repo.slus_symbols[a][0].startswith('D_'):
            why.append('named')
        if (a - delta) in repo.data_rows.get(u['container'], {}):
            why.append('data_row')
        if a in words:
            why.append('pointer_word')
        if kinds[a] == {'mem'}:
            why.append('loaded_not_addressed')
        if why:
            caveat[a] = why
    cells = [(repo.rows.get(f[3]) or repo.rows.get(f[2]) or {}).get('cell') for f in funcs]
    named = set(users) | set(data_users) | words
    here = repo.slus_symbols if u.get('slus') else repo.overlay_symbols | u.get('symbols', set())
    placed = repo.placed_names.get(u['container'], ())

    def claimed(lo, hi):
        if any(x in named for x in range(lo, hi)):
            return 'a reference'
        if any(x in here or x - delta in placed for x in range(lo, hi)):
            return 'a symbol'
        return 'a data row' if repo.registered_data(u['container'], lo - delta, hi - delta) else None
    signs, silent = table_signs(data, delta, v_rd[1], judged, cells, claimed)
    # compiled tables of routines where they cannot all be placed
    lost = sum(len(own_tables[i]) for i, w in ways.items() if not w)
    gjoins = gp_joins(gp_users)
    # J1 + J2 to a fixpoint
    dsu = DSU(n)
    changed = True
    while changed:
        changed = False
        for a, us in strings.items():
            lo, hi = min(us), max(us)
            for k in range(lo, hi):
                changed |= dsu.union(k, k + 1)
        groups = defaultdict(list)
        for i in range(n):
            groups[dsu.find(i)].append(i)
        for g, members in groups.items():
            if len(members) < 2:
                continue
            lits = [a for m in members for a in refs[m] if a in private]
            if len(lits) < 2:
                continue
            lo, hi = min(lits), max(lits)
            for a, us in private.items():
                if lo <= a <= hi:
                    for m in us:
                        changed |= dsu.union(g, m)
    groups = defaultdict(list)
    for i in range(n):
        groups[dsu.find(i)].append(i)
    group_of = {i: dsu.find(i) for i in range(n)}
    # M: pool order == text order, over private literals
    first = sorted((min(us), a) for a, us in private.items())
    inversions = [(hex(a1), hex(a2)) for (f1, a1), (f2, a2) in zip(first, first[1:]) if f2 > f1 and a2 < a1]
    # B1 duplicate string contents
    by = defaultdict(list)
    for a, s in content.items():
        by[s].append(a)
    edges, contradictions = [], []
    for s, addrs in by.items():
        if len(addrs) < 2:
            continue
        addrs.sort()
        for a1, a2 in zip(addrs, addrs[1:]):
            g1 = {group_of[m] for m in users[a1]}
            g2 = {group_of[m] for m in users[a2]}
            if g1 & g2:
                contradictions.append(dict(kind='B1_same_group', text=s.decode('latin1'), a1=hex(a1), a2=hex(a2)))
                continue
            left, right = max(users[a1]), min(users[a2])
            if right <= left:
                contradictions.append(dict(kind='B1_order', text=s.decode('latin1'), a1=hex(a1), a2=hex(a2)))
                continue
            edges.append(dict(kind='B1', left=left, right=right, at=hex(a2),
                              text=s.decode('latin1')[:40]))
    # B2 nonzero .rdata fills, mapped through private literals only
    fills = []
    for p, k, fill in dirty_fills(data, rd_lo, rd_hi):
        cut = f2v(p + k)
        below = [i for a, us in private.items() if a < cut for i in us]
        above = [i for a, us in private.items() if a >= cut for i in us]
        rec = dict(at=hex(cut), fill=fill.hex(), mapped=False)
        fills.append(rec)
        if not below or not above:
            rec['why'] = 'no private literal user on one side'
            continue
        left, right = max(below), min(above)
        if right <= left:
            contradictions.append(dict(kind='B2_order', at=hex(cut), left=left, right=right))
            rec['why'] = 'order'
            continue
        rec['mapped'] = True
        edges.append(dict(kind='B2', left=left, right=right, at=hex(cut), fill=fill.hex()))
    # an edge inside one J1 group is a model contradiction; such edges are dropped
    kept = []
    for e in edges:
        g = group_of[e['left']]
        if g == group_of[e['right']] and len(groups[g]) > 1:
            contradictions.append(dict(kind=e['kind'] + '_inside_group', at=e['at']))
            for f in fills:
                if f['at'] == e['at']:
                    f['mapped'], f['why'] = False, 'inside J1 group'
        else:
            kept.append(e)
    edges = kept
    # the signs stay as they are, also against the literals: infer_groups weighs them
    tjoins, tborders = ([{k: s[k] for k in ('left', 'right', 'at', 'words')} for s in signs if s['sign'] == x]
                        for x in ('join', 'new'))
    # a name that stands at the address of the zero word in some image, perhaps not in this one: for the reader
    for j in tjoins:
        end = int(j['at'], 16) - 4
        j['names_without_place'] = sorted(n for x in range(end, end + 4) for n in repo.unplaced_names.get(x, ()))
    # post-text .data/.sdata fills (object ends; mapping is suggestive: data may be global)
    dfills = []
    for p, k, fill in dirty_fills(data, da_lo, da_hi):
        cut = f2v(p + k)
        below = [i for a, us in data_users.items() if a < cut for i in us]
        above = [i for a, us in data_users.items() if a >= cut for i in us]
        rec = dict(at=hex(cut), fill=fill.hex())
        if below and above and min(above) > max(below):
            rec['suggests_edge_after'] = max(below)
            rec['suggests_edge_before'] = min(above)
        dfills.append(rec)
    # data/bss order consistency (suggestive)
    def order_inversions(us_map):
        fl = sorted((min(us), a) for a, us in us_map.items())
        return sum(1 for (f1, a1), (f2, a2) in zip(fl, fl[1:]) if f2 > f1 and a2 < a1)
    # file-name anchors (__FILE__ copies) in pool order
    anchors = []
    seen = set()
    for a in sorted(content):
        s = content[a]
        if FILE_NAME.match(s) and s not in seen:
            seen.add(s)
            anchors.append((a, s.decode('latin1')))
    names = [s.rsplit('/', 1)[-1].rsplit('\\', 1)[-1] for _, s in anchors]
    alpha = 'n/a' if len(names) < 2 else ('yes' if names == sorted(names) else 'no')
    group_anchor = {}
    for a, s in anchors:
        for m in users.get(a, ()):
            group_anchor.setdefault(group_of[m], s)
    multi = {g: m for g, m in groups.items() if len(m) > 1}
    gl = []
    for g, members in sorted(multi.items(), key=lambda kv: kv[1][0]):
        lits = sorted({x for m in members for x in refs[m] if x in strings})
        gl.append(dict(gid='g%04d' % members[0], first=members[0], last=members[-1], members=len(members),
                       literals=['%08X' % x for x in lits],
                       caveat=sorted({w for x in lits for w in caveat.get(x, [])}),
                       file_anchor=group_anchor.get(g, '')))
    summary = dict(
        unit=u['unit'], image=u['image'], container=u['container'], functions=n,
        start_edge=u['start_edge'], end_edge=u['end_edge'],
        rdata=[hex(x) for x in u['rdata']], text=[hex(x) for x in u['text']], data=[hex(x) for x in u['data']],
        delta=hex(delta), functions_with_rdata_refs=sum(1 for r in refs if r), literals=len(users),
        string_literals=len(content), jump_tables=len(jtab), j1_groups=len(gl),
        functions_in_j1_groups=sum(g['members'] for g in gl),
        j1_groups_named_const_caveat=sum(1 for g in gl if g['caveat']),
        b1_witnesses=sum(1 for e in edges if e['kind'] == 'B1'),
        b2_fills=len(fills), b2_mapped=sum(1 for f in fills if f['mapped']),
        pool_order_inversions=len(inversions), contradictions=len(contradictions),
        data_fills=len(dfills), data_refs=len(data_users), data_order_inversions=order_inversions(data_users),
        bss_refs=len(bss_users), bss_order_inversions=order_inversions(bss_users),
        file_anchors=len(anchors), alphabetical=alpha,
        table_joins=len(tjoins), table_borders=len(tborders), table_pairs_silent=sum(silent.values()),
        tables_not_judged=sum(1 for x in judged.values() if x[2]), tables_not_found=lost, gp_joins=len(gjoins),
        gp_routines_not_judged=len(gp_blind),
    )
    fl = [dict(i=i, foff=a, end=b, vma=f2v(a), row=row, home=home, origin=origin,
               group=('g%04d' % group_of[i]) if group_of[i] in multi else '',
               rdata=['%08X' % x for x in sorted(refs[i])], data=len(drefs[i]),
               calls=['%08X' % x for x in sorted(calls[i])], drefs=['%08X' % x for x in sorted(drefs[i])],
               brefs=['%08X' % x for x in sorted(brefs[i])], xrefs=['%08X' % x for x in sorted(xrefs[i])])
          for i, (a, b, row, home, origin) in enumerate(funcs)]
    return dict(summary=summary, functions=fl, groups=gl, edges=edges, fills=fills, data_fills=dfills,
                contradictions=contradictions, inversions=inversions,
                anchors=[('%08X' % a, s) for a, s in anchors],
                tables_not_judged={'%08X' % a: x[2] for a, x in sorted(judged.items()) if x[2]},
                table_joins=tjoins, table_borders=tborders, table_silent=silent, gp_joins=gjoins,
                gp_not_judged=dict(routines=sorted(gp_blind),
                                   reason='value of the register not known') if gp_blind else {},
                jump_tables={'%08X' % a: dict(fn=i, words=k) for a, (i, k) in jtab.items()},
                caveats={'%08X' % a: w for a, w in caveat.items()})
