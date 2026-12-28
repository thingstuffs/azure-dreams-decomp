#!/usr/bin/env python3
"""Write the search columns of ledger/unreferenced_routines.tsv: routines no reference was found to.

    python3 tools/unreferenced_routines.py --map CODEMAP.db --play INDEX.sqlite --scenes IMAGES.tsv [--write]
    python3 tools/unreferenced_routines.py ... --add ROUTINE FILE --hits HITS.tsv     (repeat --add for more rows)

Without --write nothing is changed: every value that differs is printed.  --write refuses (exit 1) when a search of a listed
routine now finds a reference, or when a row would change between the two strengths of evidence (weak(), below); such rows
are for a person to judge.  The definitions of the columns, one sentence each:

  source_files   files of src and include that use the routine's name, its own file, include lines and other definitions of that
                 name not counted.
  data_tables    places on the disc that hold or build one of its load addresses and are not explained by another load image
                 (from --hits, the judged result of the address search; the only column this tool does not search itself; its
                 optional column `holder` names the file of the other image, and the row then names it too).
  script_tables  calls of the routine among the decoded script calls of tools/fixtures/script_returns/sites.tsv, which are all
                 value-returning calls the script decoder found; a call not resolved to one routine counts for each candidate.
  bound_calls    calls in the built images whose target is the routine's own code, among all rows of the code map's call_bind
                 table (one row per call instruction, whether or not its target could be named).
  play_sessions  entered routines of the recorded play sessions that are this one, by name, by address or by moved file (0: never).
  scene_visited  how many of the source files loaded with the routine, its own not counted, had a routine entered in play:
                 for a scene the files only that scene holds, otherwise the files of the smallest load unit around it;
                 `yes` when all of them were, or for the resident code, which is always loaded, when any was; `partly` when
                 some were; `no` when none was.  A routine alone in its load unit is judged by its own file.
  retail_load    `no` when the routine is linked above the 2 MB of the console, or no load record names a scene image that
                 holds it; otherwise `yes`.
  twins          other places on the disc with the same instructions as its first placement (jump targets, upper halves and
                 offsets from other registers than the stack pointer ignored), and how many of those the image around them
                 refers to by a stored address, a jump, a built address or a script call; bodies of two instructions are
                 not compared, because they match by chance.
  search_covers  what the address search looked at.
  risk           what the search cannot see, read off the other columns.

A routine of a packed image (config/decoded/*.json) has no place in the code map.  Its address and size are read from that
configuration, and the unpacked and joined image is its load unit: a word, script operand, jump or built address in it that
reaches the routine holds the row.  Twins of every routine are looked for in the disc files and in the packed images.

The code map is written by tools/codemap/codemap.py, the play index by the port's recorder (see tools/typing/rtq.py); the scene
table has the columns idx foff size load_vma label event_files.  None of the three is part of the repository."""
import argparse
import bisect
import collections
import csv
import hashlib
import json
import os
import re
import sqlite3
import struct
import sys
from array import array
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from decoded import lz  # noqa: E402

LEDGER = 'ledger/unreferenced_routines.tsv'
SITES = 'tools/fixtures/script_returns/sites.tsv'
STREAMS = 'config/physical_census/compressed_streams.json'
PACKED = 'config/decoded'
COLUMNS = ('routine file searched_as source_files data_tables script_tables bound_calls play_sessions scene_visited '
           'retail_load twins search_covers risk').split()
CONTAINERS = dict(town='TOWN_TOWN.BIN', dungeon='DUNGEON_DUNGEON.BIN', main='MAIN_MAIN.BIN', ovmovie='OVMOVIE.BIN')
EXECUTABLE = 'baserom/slus_006.14'
EXECUTABLE_HEADER = 0x800
SECTOR = 0x800
TOWN_FIRST_SECTOR = 0xC05       # sector of the town container on the disc, as the load records count
CONSOLE_END = 0x80200000
RETURN = 0x03E00008             # jr ra
COMMON_RISK = 'An address the game computes by other arithmetic would not be seen by this search.'
UNLANDED = ('unresolved', 'nibble_unresolved')
# Effect modules of the first dungeon bank: (start, end, run address - file offset), from their entry words.
HEAD_MODULES = ((0x7800, 0x8000, 0x80103240), (0x8000, 0x8800, 0x80103004), (0x8800, 0x9000, 0x80102CE8),
                (0x9000, 0x9800, 0x80102A40), (0x9800, 0xA000, 0x8010273C), (0xA000, 0xA800, 0x8010245C),
                (0xA800, 0xB000, 0x80102190), (0xB000, 0xB800, 0x80101EDC), (0xB800, 0xC000, 0x80101C18))

Window = collections.namedtuple('Window', 'start end delta label')


# ------------------------------------------------------------------------------------------------ readings of one value

def read_tsv(path):
    with open(path, newline='') as fh:
        return list(csv.DictReader((line for line in fh if not line.startswith('#')), delimiter='\t'))


def counted(row, column):
    """The leading count of a search column."""
    return int(re.match(r'\s*([\d,]+)', row[column])[1].replace(',', ''))


def visit(text):
    m = re.match(r'^(yes|partly|no): ([\d,]+) of ([\d,]+) ', text)
    if not m:
        raise ValueError('scene_visited is not yes, partly or no with its count: %r' % text)
    return m[1], int(m[2].replace(',', '')), int(m[3].replace(',', ''))


def weak(row):
    """Weaker evidence: nothing loaded with the routine was played, or the console cannot load it."""
    return row['scene_visited'].startswith('no') or row['retail_load'].startswith('no')


def risk(row):
    word, seen, total = visit(row['scene_visited'])
    out = [COMMON_RISK]
    if word == 'no':
        out.append('Nothing of its scene or load unit was entered in play, so the play record is no evidence that it is '
                   'never called.')
    elif seen < total:
        out.append('Only %d of %d were entered in play, so a call on a path not played would be missed.' % (seen, total))
    if row['retail_load'].startswith('no'):
        out.append('It cannot be loaded on the console, so play could not show it.')
    if ' called: ' in row['twins']:
        out.append('A copy of its code is called elsewhere, so it may have had a caller of the same kind.')
    return ' '.join(out)


def search_covers(addresses, streams, packed=False):
    return ('%s in 5 disc files and %d packed streams%s: the full address at any alignment, 24-bit tagged pointers in its own '
            'image, script operands, jumps, and upper and lower halves joined within 40 instructions. Not covered: halves '
            'further apart, partial addresses, a base plus an offset'
            % ('its load address' if addresses == 1 else 'its %d load addresses' % addresses, streams,
               ' and in its own unpacked image' if packed else ''))


def script_calls(sites, name):
    """Decoded script calls that reach the routine: resolved to it, or unresolved with it among the candidates."""
    first = lambda text: text.split(':')[0]
    return sum(first(s['resolved']) == name if s['resolved'] else name in map(first, s['candidates'].split('|'))
               for s in sites)


def body_length(words, offset):
    """Bytes from offset to the return no branch jumps over, its delay slot included; None when there is none."""
    i = far = offset // 4
    while i < len(words) and i * 4 - offset <= 0x4000:
        word = words[i]
        if word >> 26 in (1, 4, 5, 6, 7, 20, 21, 22, 23):
            far = max(far, i + 1 + ((word & 0xFFFF) ^ 0x8000) - 0x8000)
        if word == RETURN and i >= far:
            return (i + 2) * 4 - offset
        i += 1
    return None


# Primary opcodes and SPECIAL functions a routine of these programs begins with.
OPCODES = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18, 32, 33, 34, 35, 36, 37, 38, 40, 41, 42, 43, 46, 50, 58}
FUNCTIONS = {0, 2, 3, 4, 6, 7, 8, 9, 12, 13, 16, 17, 18, 19, 24, 25, 26, 27, 32, 33, 34, 35, 36, 37, 38, 39, 42, 43}


def is_code(words):
    """Whether words can be the first instructions of a routine.  A stored address reads as a byte load from register 0."""
    return bool(words) and all(
        w >> 26 in OPCODES and (w >> 26 != 0 or w & 63 in FUNCTIONS) and not (32 <= w >> 26 <= 46 and w >> 21 & 31 == 0)
        for w in words)


def past_leading_data(places, own, size):
    """The places of the routine itself when its ledger rows begin with data that stands before it.

    own is the address in the routine's symbol, size {(container, offset): bytes of the ledger row}.  A row that holds the
    symbol's address behind its start gives the length of the data; the other placements begin with the same data."""
    if own is None or any(v == own for _, _, v in places):
        return places
    lead = {own - v for c, off, v in places if 0 < own - v < size.get((c, off), 0)}
    if len(lead) != 1:
        return places
    lead = lead.pop()
    return {(c, off + lead, v + lead) for c, off, v in places}


def shape(word):
    """The instruction without the parts a different load address changes."""
    op = word >> 26
    if op in (2, 3):
        return word & 0xFC000000
    if op == 15:
        return word & 0xFFFF0000
    if (op in (9, 13) or 32 <= op <= 46) and word >> 21 & 31 not in (0, 29):
        return word & 0xFFFF0000
    return word


def scene_text(groups):
    """scene_visited from {(label, start): (files, entered files)}, one entry per load unit that holds the routine."""
    labels = sorted({label for label, _ in groups})
    entered = sum(e for _, e in groups.values())
    if len(labels) > 1:
        return '%s: %d of %d scene-only source files of %d scenes entered; %d of the scenes visited' % (
            'partly' if entered else 'no', entered, sum(n for n, _ in groups.values()), len(groups),
            sum(1 for _, e in groups.values() if e))
    label, (total, entered) = labels[0], next(iter(groups.values()))
    word = 'no' if not entered else 'yes' if label.startswith('the resident') or entered == total else 'partly'
    what = ('scene-only source files' if label.startswith('scene') else 'other routines' if label == 'its source file' else
            'other source files' if label == 'its load unit' or label.startswith('the packed') else 'source files')
    return '%s: %d of %d %s of %s entered' % (word, entered, total, what, label)


def current_file(file, name, files, moves, defined):
    """Where the tree keeps a file of the play index: itself, along the recorded moves, or the one file that defines name."""
    seen = set()
    while file not in files and file in moves and file not in seen:
        seen.add(file)
        file = moves[file]
    if file in files:
        return file
    return next(iter(defined[name])) if len(defined.get(name, ())) == 1 else None


# ------------------------------------------------------------------------------------------------------------- inputs

def json_lines(path):
    with open(path) as fh:
        for line in fh:
            if line.strip() and not line.startswith('#'):
                yield json.loads(line)


def number(value):
    return int(value, 0) if isinstance(value, str) else value


def open_database(path):
    return sqlite3.connect('file:%s?mode=ro&immutable=1' % path, uri=True)


def packed_images(root, data):
    """{name: (bytes, run address, [(routine, file, offset)])} of the images the disc keeps in compressed streams."""
    out = {}
    for path in sorted((root / PACKED).glob('*.json')):
        image = json.loads(path.read_text())
        parts = []
        for s in image['streams']:
            container = next(c for c, f in CONTAINERS.items() if f == Path(s['container']).name)
            start = number(s['offset'])
            parts.append(lz.decode(data[container][start:start + s['input_limit']], s['size'])[0])
        joined, address = b''.join(parts), number(image['address'])
        if hashlib.sha256(joined).hexdigest() != image['sha256']:
            raise ValueError('%s: the unpacked streams are not the recorded image' % path)
        out['packed image ' + path.stem] = joined, address, [
            (f['name'], u['source'], number(f['address']) - address) for u in image['units'] for f in u['functions']]
    return out


def unit_files(code_map, files, moves, defined):
    """({recipe: file, None when unknown}, files the tree no longer has).  The map keeps the name a file had when its recipe was
    recorded: a file that moved since is found along the recorded moves or as the one file that defines the unit's symbol."""
    names = collections.defaultdict(set)
    for name, symbol in code_map.execute('SELECT name, symbol FROM function'):
        names[symbol or name].add(name)
    funcs = collections.defaultdict(set)
    for recipe, func in code_map.execute('SELECT DISTINCT recipe, func FROM image_unit WHERE func IS NOT NULL'):
        funcs[recipe].add(func)
    out, lost = {}, []
    for recipe, source, physical in code_map.execute('SELECT id, source, physical FROM recipe'):
        file = physical or source or ''
        if file.endswith('.c') and file.startswith('src/') and file not in files:
            homes = {current_file(file, name, files, moves, defined)
                     for func in funcs[recipe] for name in names.get(func, {func})} - {None}
            if len(homes) == 1:
                file = homes.pop()
            else:
                lost.append(file)
                file = None
        out[recipe] = file
    return out, sorted(set(lost))


class Play:
    """Routines entered in the recorded play sessions, with the files of the present tree."""

    def __init__(self, path, files, defined, moves):
        db = open_database(path)
        entered = set(db.execute('SELECT DISTINCT file, function FROM fn WHERE entries > 0'))
        self.sessions = sum(int(v) for v, in db.execute("SELECT value FROM meta WHERE key = 'runs'"))
        self.pairs, self.unplaced = set(), []
        for file, name in sorted(entered):
            now = current_file(file, name, files, moves, defined)
            if now:
                self.pairs.add((now, name))
            else:
                self.unplaced.append((file, name))
        self.files = {file for file, _ in self.pairs}
        names = {name for _, name in entered}
        self.at = collections.defaultdict(set)       # run address -> entered (file, name) that stood there
        for old_file, old, address, file, name in db.execute(
                'SELECT old_file, old_function, address, file, function FROM identity'):
            if (name or old) in names:
                for a in (address or '').split(','):
                    if a:
                        self.at[int(a, 16)].add((file or old_file or '', name or old))
        db.close()
        self.known = files, set(defined)

    def entries(self, file, name, addresses):
        """Entered routines that are this one: by name, or at its address when the tree no longer has that name and file."""
        files, names = self.known
        found = {p for p in self.pairs if p == (file, name)}
        for a in addresses:
            found |= {(f, n) for f, n in self.at.get(a, ()) if n == name or f == file or (n not in names and f not in files)}
        return len(found)


class Disc:
    """The disc files, the units the code map places in them and the windows they are loaded through."""

    def __init__(self, root, containers, code_map, scenes, file_of, merged):
        self.root = root
        self.data = {c: (Path(containers) / f).read_bytes() for c, f in CONTAINERS.items()}
        self.data['slus'] = (root / EXECUTABLE).read_bytes()
        self.packed = packed_images(root, self.data)
        self.data.update((name, image[0]) for name, image in self.packed.items())
        self.words = {c: array('I', d[:len(d) // 4 * 4]) for c, d in self.data.items()}
        self.shapes = {c: array('I', map(shape, w)).tobytes() for c, w in self.words.items()}
        self.scenes = [(int(r['foff'], 16), int(r['size'], 16), int(r['load_vma'], 16), r['label'], r['idx'], r) for r in scenes]
        self.units = collections.defaultdict(set)        # container -> {(offset, file)}
        self.resident = set(merged)
        self.unit_file = collections.defaultdict(dict)
        for image, off, recipe in code_map.execute('SELECT image, off, recipe FROM image_unit'):
            if file_of[recipe] is None:
                continue
            if image.startswith('slus'):
                self.resident.add(file_of[recipe])
            if off is not None:
                self.units[image.split('/')[0]].add((off, file_of[recipe]))
                self.unit_file[image.split('/')[0]].setdefault(off, file_of[recipe])
        self.images = [Window(s, s + z, v - s, n) for n, s, z, v in code_map.execute(
            "SELECT name, start, size, vma FROM image WHERE kind = 'image'") if v]
        self.packed_places = collections.defaultdict(set)
        for image, (joined, address, routines) in self.packed.items():
            self.images.append(Window(0, len(joined), address, image))
            for name, file, offset in routines:
                self.units[image].add((offset, file))
                self.unit_file[image].setdefault(offset, file)
                self.packed_places[name, file].add((image, offset, address + offset))
        self.members = collections.defaultdict(list)
        self.windows = self._windows()
        self.scene_files = {(a, label): {f for o, f in self.units['town'] if a <= o < a + z}
                            for a, z, _, label, i, _ in self.scenes if i != 'x'}
        self.holders = collections.Counter(f for files in self.scene_files.values() for f in files)
        self.recorded = self._load_records()
        self.events = self._event_ranges()
        self._references = {}

    def _windows(self):
        out = collections.defaultdict(list)
        for w in self.images:
            out[w.label.split('/')[0]].append(w)
        for r in json_lines(self.root / 'ledger/instance_load_regions.jsonl'):
            out[r['container']].append(Window(r['foff'], r['foff'] + r['size'], r['delta'], 'region:%x' % r['foff']))
        for p in sorted((self.root / 'config/overlays').glob('*.rowbase.jsonl')):
            for r in json_lines(p):
                if {'foff_start', 'foff_end', 'delta'} <= set(r):
                    out[p.name.split('.')[0]].append(Window(number(r['foff_start']), number(r['foff_end']), number(r['delta']),
                                                            'rowbase:%s' % r.get('region', '')))
        for a, z, v, label, i, _ in self.scenes:
            out['town'].append(Window(a, a + z, v - a, 'scene:%s:%s' % (i, label)))
        out['dungeon'] += [Window(a, b, d, 'headmodule:%x' % a) for a, b, d in HEAD_MODULES]
        for m in json.loads((self.root / 'config/overlays/modules.json').read_text())['modules']:
            for x in m['members']:
                out[m['container']].append(Window(x['foff'], x['foff'] + x['size'], x['vma'] - x['foff'], 'module:' + m['region']))
                self.members[x['source']].append((m['container'], x['foff'], x['vma'], x.get('function', '')))
        base = struct.unpack_from('<I', self.data['slus'], 0x18)[0]
        out['slus'].append(Window(EXECUTABLE_HEADER, len(self.data['slus']), base - EXECUTABLE_HEADER, 'slus'))
        for w in out.values():
            w.sort(key=lambda x: x.end - x.start)
        return out

    def _load_records(self):
        """Town offsets named by a load record: a word (sectors << 23 | destination) before a sector of the town file."""
        out, last = set(), TOWN_FIRST_SECTOR + len(self.data['town']) // SECTOR
        for c in ('town', 'slus', 'dungeon', 'main'):
            w = self.words[c]
            for i in range(len(w) - 1):
                if TOWN_FIRST_SECTOR <= w[i + 1] < last and 0 < w[i] >> 23 < 200 and (
                        w[i] & 0x7FFFFF == 0 or 0x10000 <= w[i] & 0x7FFFFF < 0x200000):
                    out.add((w[i + 1] - TOWN_FIRST_SECTOR) * SECTOR)
        return out

    def _event_ranges(self):
        """Scene image offset -> [(start, end)] of its script files."""
        own = {a: [int(m, 16) for m in re.findall(r'([0-9a-f]+)/id', r['event_files'] or '')]
               for a, _, _, _, i, r in self.scenes if i != 'x'}
        starts = sorted({s for _, _, _, _, _, r in self.scenes for s in
                         (int(m, 16) for m in re.findall(r'([0-9a-f]+)/id', r['event_files'] or ''))} | {s[0] for s in self.scenes})
        return {a: [(s, min([starts[j]] if (j := bisect.bisect_right(starts, s)) < len(starts) else [s + 0x20000]))
                    for s in files] for a, files in own.items()}

    def load_unit(self, container, offset):
        """(start, end, label) of the scene image or the smallest load window around an offset."""
        if container == 'town':
            for a, z, _, label, i, _ in self.scenes:
                if i != 'x' and a <= offset < a + z:
                    return a, a + z, label
        if container == 'slus':
            return 0, len(self.data['slus']), 'slus'
        if container in self.packed:
            return 0, len(self.data[container]), container
        for w in self.images:
            if w.label == container + '/engine' and w.start <= offset < w.end:
                return w.start, w.end, w.label
        for w in self.windows[container]:                # smallest first
            if (w.start <= offset < w.end and 0x800 <= w.end - w.start < 0x200000
                    and not re.match('module:|rowbase:(?!xfer_)', w.label)):    # evidence for an address, not a loaded unit
                return w.start, w.end, w.label
        return offset, offset + 4, '?'

    def loaded_with(self, container, offset, file):
        """(label, start, files loaded with the routine)"""
        start, end, label = self.load_unit(container, offset)
        if container == 'slus':
            return 'the resident program', start, self.resident
        if container == 'town' and (start, label) in self.scene_files:
            return 'scene ' + label, start, {f for f in self.scene_files[start, label] if self.holders[f] == 1}
        files = {f for o, f in self.units[container] if start <= o < end}
        if container in self.packed:
            return 'the ' + label, start, files
        if label == 'town/engine':
            return 'the resident town code', start, files
        if label == 'dungeon/engine':
            return 'the resident dungeon code', start, files
        if container == 'town' and label.startswith('region'):
            outside = {f for o, f in self.units['town'] if not start <= o < end}
            files = {f for f in files if not self.holders[f] and f not in outside}
        return 'its load unit', start, files or {file}

    def references(self, container, offset):
        """(image label, kinds of reference) the smallest image around a routine makes to it."""
        key = container, offset
        if key in self._references:
            return self._references[key]
        around = [w for w in self.images if w.label.split('/')[0] == container] + (
            [Window(a, a + z, v - a, 'scene ' + label) for a, z, v, label, i, _ in self.scenes if i != 'x']
            if container == 'town' else [])
        around = [w for w in around if w.start <= offset < w.end]
        if not around:
            return self._references.setdefault(key, (None, set()))
        image = min(around, key=lambda w: (w.end - w.start, not w.label.startswith('scene')))
        address, data, words, kinds = offset + image.delta, self.data[container], self.words[container], set()
        stored = struct.pack('<I', address & 0xFFFFFFFF)
        at = image.start - 1
        while (at := data.find(stored, at + 1, image.end)) >= 0:
            kinds.add('script' if data[at - 1] == 0x4C else 'table')
        jumps = {op << 26 | (address >> 2 & 0x3FFFFFF) for op in (2, 3)}
        high = (address + 0x8000) >> 16 & 0xFFFF
        for i in range(image.start // 4, image.end // 4):
            w = words[i]
            if w in jumps:
                kinds.add('jump')
            elif w >> 26 == 15 and w & 0xFFFF == high and any(
                    y >> 26 == 9 and y >> 21 & 31 == w >> 16 & 31 and y & 0xFFFF == address & 0xFFFF
                    for y in words[i + 1:i + 40]):
                kinds.add('code')
        if image.label.startswith('scene'):
            for a, b in self.events.get(image.start, ()):
                if data.find(b'\x4c' + stored, a, b) >= 0:
                    kinds.add('script')
        return self._references.setdefault(key, (image.label, kinds))


def placements(disc, code_map, root, keys, file_of):
    """{(routine, file): sorted [(container, offset, run address)]}: every place the build or the ledger puts the routine."""
    ledger = {r['id']: r for r in json_lines(root / 'ledger/rows.jsonl')}
    size = {(r['container'], r['foff']): r.get('size') or 0 for r in ledger.values() if r.get('foff') is not None}
    symbols = dict(code_map.execute('SELECT name, symbol FROM function'))
    count = collections.Counter(f for f, in code_map.execute('SELECT file FROM (SELECT DISTINCT name, file FROM defn)'))
    units = collections.defaultdict(set)
    for recipe, image, func, off, vma, rows, kind in code_map.execute(
            'SELECT u.recipe, u.image, u.func, u.off, u.vma, u.rows, i.kind FROM image_unit u JOIN image i ON i.name = u.image'):
        units[file_of[recipe]].add((image, func, off, vma, rows, kind))
    base = disc.windows['slus'][0]
    out = {}
    for name, file in keys:
        got, symbol = set(), symbols.get(name) or ''
        m = re.fullmatch('func_([0-9A-F]{8})', symbol)
        own = int(m[1], 16) if m else None
        several = count[file] > 1
        for container, off, vma, func in disc.members.get(file, ()):
            if func in (name, symbol) or not several or vma == own:
                got.add((container, off, vma))
        for image, func, off, vma, rows, kind in units[file]:
            container = image.split('/')[0]
            if off is not None:
                if several and func != symbol and vma != own and symbol not in {
                        row.split('/')[-1] for row in json.loads(rows or '[]')}:
                    continue
                if kind == 'image' and vma:
                    got.add((container, off, vma))
                else:
                    got |= {(container, off, off + w.delta) for w in disc.windows[container] if w.start <= off < w.end}
                    if container == 'main' or vma and 0x80000000 <= vma < 0x80400000 and not (container == 'dungeon' and off < 0xC000):
                        got.add((container, off, vma))
            for row in map(ledger.get, json.loads(rows or '[]')):
                m = re.fullmatch('func_([0-9A-F]{8})', (row or {}).get('true_name') or '')
                if m and row.get('foff') is not None:
                    v = int(m[1], 16)
                    if (not several or v == own) and (v < CONSOLE_END or row['container'] == 'main'):
                        got.add((row['container'], row['foff'], v))
        if not got and own and own < CONSOLE_END and file.startswith(('src/slus/', 'src/engine/', 'src/sdk/')):
            got.add(('slus', own - base.delta, own))
        out[name, file] = sorted(past_leading_data(got, own, size) or disc.packed_places[name, file])
    return out


# ------------------------------------------------------------------------------------------------------ the generator

class Search:
    def __init__(self, args):
        self.root = root = Path(args.root)
        self.map = open_database(args.map)
        self.sites = read_tsv(root / SITES)
        self.streams = len(json.loads((root / STREAMS).read_text()))
        self.defined = collections.defaultdict(set)
        for name, file in self.map.execute('SELECT name, file FROM defn'):
            self.defined[name].add(file)
        moves = root / 'ledger/file_moves.tsv'
        moves = {r['old_path']: r['new_path'] for r in read_tsv(moves)} if moves.is_file() else {}
        self.symbols = dict(self.map.execute('SELECT name, symbol FROM function'))
        self.sources = {}
        for top in ('src', 'include'):
            for p in (root / top).rglob('*.[ch]'):
                text = re.sub(r'/\*.*?\*/|//[^\n]*|^[ \t]*#[ \t]*include[^\n]*', ' ', p.read_text(errors='replace'), flags=re.S | re.M)
                self.sources[p.relative_to(root).as_posix()] = collections.Counter(re.findall(r'\w+', text))
        files = set(self.sources)
        self.play = Play(args.play, files, self.defined, moves)
        self.file_of, self.lost = unit_files(self.map, files, moves, self.defined)
        # Files of the resident program that were merged since the map recorded their recipes: they have no unit of their own.
        merged = {f for fs in self.defined.values() for f in fs if f.startswith(('src/engine/', 'src/slus/', 'src/sdk/'))
                  } - set(self.file_of.values())
        self.disc = Disc(root, args.containers or root / 'work/disc/containers', self.map, read_tsv(args.scenes), self.file_of,
                         merged)
        self.bound = collections.Counter()
        self.bound_total = 0
        for recipe, callee, how, n in self.map.execute(
                'SELECT callee_recipe, callee, how, count(*) FROM call_bind GROUP BY 1, 2, 3'):
            self.bound_total += n
            if recipe is not None and how not in UNLANDED:
                self.bound[self.file_of[recipe], callee] += n       # (None, symbol) when the file is not known

    def source_uses(self, names, file, addresses):
        """(files that use the name, files that use a symbol spelled from one of the addresses)"""
        spelled = {p + '%08X' % a for a in addresses for p in ('D_', 'func_', 'S_', 'w_')} - set(names)
        def uses(words):
            return {f for f, count in self.sources.items() if f != file for w in words
                    if count[w] and not (count[w] == 1 and f in self.defined.get(w, ()))}
        return len(uses(names)), len(uses(spelled))

    def visited(self, places, file):
        groups = {}
        for container, off, _ in places:
            label, start, files = self.disc.loaded_with(container, off, file)
            if files == {file}:
                names = {n for n, fs in self.defined.items() if file in fs}
                label, total, entered = 'its source file', len(names) - 1, sum((file, n) in self.play.pairs for n in names)
            else:
                files = files - {file} or files
                total, entered = len(files), len(files & self.play.files)
            groups.setdefault((label, start), (total, entered))
        return scene_text(groups)

    def loadable(self, places):
        if min(v for _, _, v in places) >= CONSOLE_END:
            return 'no: linked above the 2 MB of the console'
        scenes = {start for c, off, _ in places if c == 'town'
                  for start, _, label in [self.disc.load_unit(c, off)] if (start, label) in self.disc.scene_files}
        named = scenes & self.disc.recorded
        if scenes == named:
            return 'yes'
        return 'yes: %d of %d images are named by a load record' % (len(named), len(scenes)) if named else \
            'no: no load record names its image'

    def twins(self, places):
        """(text, a called copy with the same bytes at the same address or '')"""
        disc, (container, off, _) = self.disc, places[0]
        length = body_length(disc.words[container], off)
        if length is None:
            return 'not compared: no end found', ''
        if length <= 8:
            return 'not compared: a two-instruction body', ''
        own, pattern, raw = {p[:2] for p in places}, disc.shapes[container][off:off + length], disc.data[container][off:off + length]
        copies = []
        for c, shapes in disc.shapes.items():
            at = -1
            while (at := shapes.find(pattern, at + 1)) >= 0:
                if at % 4 == 0 and (c, at) not in own:
                    copies.append((c, at, disc.data[c][at:at + length] == raw))
        if not copies:
            return 'none', ''
        called, same = [], ''
        for c, at, identical in copies:
            image, kinds = disc.references(c, at)
            if kinds:
                who = disc.unit_file[c].get(at) or 'a routine at offset 0x%X' % at
                called.append('%s in %s (%s)' % (who, image.split('/')[-1], '/'.join(sorted(kinds))))
                if identical and any(at + w.delta == v for w in disc.windows[c] if w.start <= at < w.end for _, _, v in places):
                    same = same or called[-1]
        text = '%d copies (%d byte-identical), ' % (len(copies), sum(x[2] for x in copies))
        return text + ('%d called: %s' % (len(called), ', '.join(called[:3])) if called else 'none called'), same

    def fill(self, row, places):
        """The searched columns of a row, in place; returns what keeps it from being a complete record without a reference."""
        name, file = row['routine'], row['file']
        places = [p for p in places if p[0] in self.disc.data]
        if not places:
            return ['no load address is known']
        addresses = sorted({v for _, _, v in places})
        symbol = self.symbols.get(name)
        names = [name] + ([symbol] if symbol and symbol != name else [])
        named, spelled = self.source_uses(names, file, addresses)
        scripts = script_calls(self.sites, name)
        bound = sum(self.bound[f, n] for f in (file, None) for n in names)
        entries = self.play.entries(file, name, addresses)
        twins, same = self.twins(places)
        row.update(
            searched_as=' '.join(names + ['0x%08X' % a for a in addresses]),
            source_files='%d uses in %s source files' % (named, format(len(self.sources), ',')) + (
                '; %d files use an equal address in another load image' % spelled if spelled else ''),
            script_tables='%d calls in %s decoded script calls' % (scripts, format(len(self.sites), ',')),
            bound_calls='%d calls in %s bound calls' % (bound, format(self.bound_total, ',')),
            play_sessions='%d entries in %s recorded sessions' % (entries, format(self.play.sessions, ',')),
            scene_visited=self.visited(places, file), retail_load=self.loadable(places), twins=twins,
            search_covers=search_covers(len(addresses), self.streams, any(c in self.disc.packed for c, _, _ in places)))
        row['risk'] = risk(row)
        problems = ['%s finds a reference: %s' % (c, row[c]) for c in
                    ('source_files', 'data_tables', 'script_tables', 'bound_calls', 'play_sessions') if counted(row, c)]
        problems += ['data, not code, stands at the searched address 0x%08X' % v for c, off, v in places
                     if not is_code(self.disc.words[c][off // 4:off // 4 + 4])]
        for container, off, _ in places:
            if container in self.disc.packed and (kinds := self.disc.references(container, off)[1]):
                problems.append('the %s refers to it: %s' % (container, '/'.join(sorted(kinds))))
        if addresses[0] < 0x80010000:
            problems.append('only an offset inside a relocatable image is known')
        if same:
            problems.append('the same bytes at the same address are called: ' + same)
        return problems


def data_tables(hits, name, file, streams):
    """data_tables from the judged address search (columns function file verdict where, and holder where known)."""
    rows = [h for h in hits if (h['function'], h['file']) == (name, file)]
    own = sum(h['verdict'] in ('UNPLACED', 'SAME SCENE') or h['where'] == 'slus' for h in rows)
    packed = sum(h['verdict'] == 'packed data' for h in rows)
    other = len(rows) - own - packed
    holders = sorted({h['holder'] for h in rows if h.get('holder')})
    return '%d addresses in %d disc files and packed streams' % (own, len(CONTAINERS) + 1 + streams) + (
        '; %d equal values belong to other load images' % other if other else '') + (
        ' (another image at the same address: %s)' % ', '.join(holders) if holders else '') + (
        '; %d equal values lie in packed data' % packed if packed else '')


def changes(old, new):
    return [(c, old[c], new[c]) for c in COLUMNS[2:] if old.get(c) != new[c]]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default='.')
    ap.add_argument('--map', required=True, help='code map of this tree')
    ap.add_argument('--play', required=True, help='index of the recorded play sessions')
    ap.add_argument('--scenes', required=True, help='table of the town scene images')
    ap.add_argument('--containers', help='disc containers (default work/disc/containers)')
    ap.add_argument('--add', nargs=2, action='append', default=[], metavar=('ROUTINE', 'FILE'))
    ap.add_argument('--hits', help='judged address search; required for --add')
    ap.add_argument('--write', action='store_true')
    args = ap.parse_args(argv)
    if args.add and not args.hits:
        ap.error('--add needs --hits: a row states its address search')
    path = Path(args.root) / LEDGER
    header = [line for line in path.read_text().splitlines() if line.startswith('#')]
    old = {(r['routine'], r['file']): r for r in read_tsv(path)}
    search = Search(args)
    hits = read_tsv(args.hits) if args.hits else []
    keys = list(old) + [tuple(k) for k in args.add if tuple(k) not in old]
    places, new, held = placements(search.disc, search.map, search.root, keys, search.file_of), {}, 0
    for key in keys:
        row = dict(old.get(key) or dict(zip(COLUMNS, key), data_tables=data_tables(hits, *key, search.streams)))
        problems = search.fill(row, places[key])
        if key in old and not problems and weak(old[key]) != weak(row):
            problems = ['the strength of the evidence would change: %s -> %s; %s -> %s' % (
                old[key]['scene_visited'], row['scene_visited'], old[key]['retail_load'], row['retail_load'])]
        if problems:
            held += 1
            print('HELD', *key, '; '.join(problems), sep='\t')
            row = old.get(key)
        elif key in old:
            for c, a, b in changes(old[key], row):
                print('CHANGE', key[0], c, a, b, sep='\t')
        else:
            print('NEW', *(row[c] for c in COLUMNS), sep='\t')
        if row:
            new[key] = row
    print('%d rows, %d held; not found in the tree: %d entered routines of the play index, %d files of the code map' % (
        len(new), held, len(search.play.unplaced), len(search.lost)), file=sys.stderr)
    for f in search.lost:
        print('    ', f, file=sys.stderr)
    if held and args.write:
        print('nothing written: judge the held rows first', file=sys.stderr)
    elif args.write:
        tmp = path.with_suffix('.tmp')
        with open(tmp, 'w', newline='') as fh:
            fh.writelines(line + '\n' for line in header)
            w = csv.DictWriter(fh, COLUMNS, delimiter='\t', lineterminator='\n')
            w.writeheader()
            w.writerows(sorted(new.values(), key=lambda r: (r['file'], r['routine'])))
        os.replace(tmp, path)
    return 1 if held else 0


if __name__ == '__main__':
    sys.exit(main())
