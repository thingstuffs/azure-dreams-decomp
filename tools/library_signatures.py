#!/usr/bin/env python3
"""Library code, held against the signature of the library object it is said to be: the overlays and the executable.

A range of library code is filled from the disc when an image is built, so the image is equal whatever the range really holds.
What can fail is this comparison.  ledger/library_signatures.jsonl has one line for each object: where it stands, its size, which of
its fields the linker filled in, its labels, and digests of its other bytes as the library file has them.  None of its bytes stand there.

  python3 tools/library_signatures.py                     every library range against the disc
  python3 tools/library_signatures.py --signatures DIR    also every line against the library's own signature files, without the disc
  python3 tools/library_signatures.py --signatures DIR --line '{...}'    the whole line for an object, made from the signature files
  python3 tools/library_signatures.py --digests           write the digest of the disc's bytes into each line of code that has none

The first form shows that the disc has the bytes of the line; the second that the line is the library's.  DIR has a folder for each release
(400 for 4.0) with <LIBRARY>.LIB.json: a list of objects with name, sig (hex bytes, ?? for a byte of an address field) and labels.

What is refused: a byte outside the address fields that differs (the routine is named), a range longer or shorter than its objects, a
library range that no line covers, and an address field that leads to no known place.  Known places are a label of the object itself, a
library routine of the executable that the line names, and a block of data that the line names.  A line can also name an address outside
the disc, or C of this project, with its reason: no library shows that one.

What the linker filled in is held to the right place only, so each line of code also has `disc_sha256`, one digest of all bytes of its range as
they stand on the disc.  A line without it is refused.  It says nothing about what the code is: that is the signature alone.  --digests makes it
once, when nothing else speaks against the line, and never changes one that is there.

In the executable the library ranges are the segments of config/slus_006.14.yaml that begin with `asm, psyq/`.  The data of its libraries
have no records: a line with `areas` says for each library where its constants, its data and its memory lie.  An area ends at the lowest
and the highest address that code of the library leads to, no area overlaps another, and each library has its own.

An object that holds data only has no signature.  Its line has the size and one digest of all its data, from the library file.  A block of data
that code leads to has the same in `sections` of the code's line, with the bytes that another release may have otherwise (a version word) left out.
--libraries DIR makes both again from the library files (DIR/460/LIBPRESS.LIB for 4.6).

What rests on the word of a line alone is no finding, but the output lists it: a block whose length no library file gave, and an address
outside the disc.  That a new line is the library's shows only with --signatures and --libraries: run both, and show the output."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

LEDGER = 'ledger/library_signatures.jsonl'
REGIONS = 'ledger/coverage_regions.jsonl'
SCHEMA = 'azure-clean.library-signature.v1'
NAMED = {12: 8, 14: 2, 18: 6, 28: 2, 48: 8}                         # records of a library object that end with a name, and the bytes before it
ROOT = Path(__file__).resolve().parents[1]


def number(value):
    return value if isinstance(value, int) else int(value, 0)


def records(path):
    return [json.loads(line) for line in path.read_text().splitlines() if line.strip()] if path.is_file() else []


def regions(root):
    """The active records of the coverage ledger that say library code or library data: the last line of a range counts."""
    last = {}
    for r in records(Path(root) / REGIONS):
        if r.get('foff') is not None:
            last[r['container'], number(r['foff']), number(r['size']), r['category']] = r
    return sorted(k for k, r in last.items() if k[3] in ('sdk_asm', 'sdk_data') and r.get('active', True))


def segments(root):
    """[(first, end)] of the library segments of the executable, in the file."""
    text = (Path(root) / 'config/slus_006.14.yaml').read_text()
    found = [(int(a, 16), kind) for a, kind in re.findall(r'^\s*- \[(0x[0-9a-fA-F]+), ([^\]]*)\]', text, re.M)]
    return [(a, b) for (a, kind), (b, _) in zip(found, found[1:]) if kind.startswith('asm, psyq/')]


def library_routines(root):
    """{name: address} of the symbols of the executable that lie in its library segments, and of the routines that its library objects name."""
    text = (Path(root) / 'config/slus_006.14.yaml').read_text()
    start, vram = (int(x, 16) for x in re.search(r'^\s*start: (0x[0-9a-fA-F]+)\s+vram: (0x[0-9a-fA-F]+)', text, re.M).groups())
    spans = [(a - start + vram, b - start + vram) for a, b in segments(root)]
    found = {}
    for name, value in re.findall(r'^(\w+)\s*=\s*(0x[0-9a-fA-F]+)\s*;', (Path(root) / 'config/slus_006.14.symbols.txt').read_text(), re.M):
        if any(a <= int(value, 16) < b for a, b in spans):
            found[name] = int(value, 16)
    for line in records(Path(root) / LEDGER):
        if line['container'] == 'slus':
            for name, at, _ in line.get('routines', []):
                found.setdefault(name, number(line['vma']) + at)
    return found


def masked(data, line):
    """The bytes with every address field set to zero: three bytes of a jump, two of the other instructions."""
    out = bytearray(data)
    for at in line['jumps']:
        out[at:at + 3] = bytes(3)
    for at in line['halves']:
        out[at:at + 2] = bytes(2)
    return bytes(out)


def digests(data, starts):
    """One digest for each routine, over everything from the start of the object to the end of the routine.  The first that differs names the
    routine, and no digest stands for a few bytes alone: a start of fewer than 24 bytes is taken together with the routine after it."""
    ends = [*starts[1:], len(data)]
    least = min((end for end in ends if end >= 24), default=len(data))
    return [hashlib.sha256(data[:max(end, least)]).hexdigest() for end in ends]


def line_of(spec, folder):
    """The whole line for {container, foff, library, object, releases, ...}, from the signature files alone: the disc is not read."""
    line, first = dict(spec), None
    for release in spec['releases']:
        path = Path(folder) / release.replace('.', '').ljust(3, '0') / (spec['library'] + '.LIB.json')
        if not path.is_file():
            path = path.with_name(spec['object'] + '.json')           # an object that is in no library
        found = [o for o in json.loads(path.read_text()) if o['name'] == spec['object']]
        if len(found) != 1:
            raise ValueError(f"{path}: {spec['object']} is not there once")
        tokens = found[0]['sig'].split()
        shape = [(at, sum(t == '??' for t in tokens[at:at + 4])) for at in range(0, len(tokens), 4)]
        if any(n not in (0, 2, 3) or '??' in tokens[at + n:at + 4] for at, n in shape):
            raise ValueError(f"{path}: {spec['object']} has an address field of another form")
        labels = {x['name']: x['offset'] for x in found[0]['labels']}
        routines = [[name, at] for name, at in sorted(labels.items(), key=lambda x: x[1]) if not re.match(r'(loc|text)_', name)]
        part = dict(size=len(tokens), jumps=[at for at, n in shape if n == 3], halves=[at for at, n in shape if n == 2], labels=sorted(set(labels.values())))
        data = masked(bytes(0 if t == '??' else int(t, 16) for t in tokens), part)
        starts = [at for _, at in routines]
        part['routines'] = [[*r, d] for r, d in zip(routines, digests(data, [0, *starts[1:]]))]
        if first is not None and part != first:
            raise ValueError(f"{spec['object']}: release {release} is not the same as {spec['releases'][0]}")
        first = part
    line.update(first)
    return line


def expression(unit, at):
    """The end of the expression at `at`: what the linker puts into an address field."""
    kind = unit[at]
    if kind == 0:
        return at + 5                                               # a number
    if kind in (2, 4, 12, 22):
        return at + 3                                               # a name, or the base, start or end of a section
    if kind in (44, 46):
        return expression(unit, expression(unit, at + 1))           # a sum, a difference
    raise ValueError(f'an expression of kind {kind}')


def sections(blob, name):
    """{section: (bytes, number of address fields)} of one object in a library file."""
    if blob[:3] != b'LIB':
        raise ValueError('no library file')
    at, found = 4, []
    while at + 20 <= len(blob):
        header, size = struct.unpack_from('<II', blob, at + 12)
        if not 20 <= header < size or at + size > len(blob):
            break
        if blob[at:at + 8].decode('latin1').strip() == name:
            found.append(blob[at + header:at + size])
        at += size
    if len(found) != 1 or found[0][:3] != b'LNK':
        raise ValueError(f'{name} is not there once')
    unit, at, names, data, fields, here = found[0], 4, {}, {}, {}, None
    while unit[at]:                                                 # 0 ends the object
        tag, at = unit[at], at + 1
        if tag == 2:                                                # bytes
            size = struct.unpack_from('<H', unit, at)[0]
            data[here], at = data.get(here, b'') + unit[at + 2:at + 2 + size], at + 2 + size
        elif tag == 8:                                              # zeros
            data[here], at = data.get(here, b'') + bytes(struct.unpack_from('<I', unit, at)[0]), at + 4
        elif tag == 6:                                              # the section of what follows
            here, at = struct.unpack_from('<H', unit, at)[0], at + 2
        elif tag == 10:                                             # an address field
            fields[here], at = fields.get(here, 0) + 1, expression(unit, at + 3)
        elif tag == 16:                                             # a new section
            names[struct.unpack_from('<H', unit, at)[0]] = unit[at + 6:at + 6 + unit[at + 5]].decode('latin1')
            at += 6 + unit[at + 5]
        elif tag in NAMED:                                          # a file or a symbol: some numbers, then a name
            at += NAMED[tag] + 1 + unit[at + NAMED[tag]]
        elif tag == 46:                                             # the processor
            at += 1
        else:
            raise ValueError(f'{name} has a record of kind {tag}')
    return {names[i]: (part, fields.get(i, 0)) for i, part in data.items() if part}


def library_section(line, section, releases, folder):
    """The bytes of a section, the same in all these releases; no address field is in it."""
    parts = set()
    for release in releases:
        path = Path(folder) / release.replace('.', '').ljust(3, '0') / (line['library'] + '.LIB')
        found = sections(path.read_bytes(), line['object'][:-4])
        if section not in found or found[section][1]:
            raise ValueError(f"{line['object']}: {section} of {release} is not there or has address fields")
        parts.add((found[section][0], tuple(sorted(found)) if 'data_sha256' in line else ()))
    return parts


def without(data, holes):
    out = bytearray(data)
    for a, b in holes:
        out[a:b] = bytes(b - a)
    return bytes(out)


def data_line_of(spec, folder):
    """The whole line of an object that holds data only, from the library files alone."""
    line = {k: v for k, v in spec.items() if k not in ('size', 'data_sha256')}
    parts = library_section(dict(line, data_sha256=''), '.data', spec['releases'], folder)
    if len(parts) != 1 or next(iter(parts))[1] != ('.data',):
        raise ValueError(f"{spec['object']}: it does not hold data only, or the releases are not the same")
    data = parts.pop()[0]
    return dict(line, size=len(data), data_sha256=hashlib.sha256(data).hexdigest())


def section_of(line, given, folder):
    """The record of one block of data, from the library files: [first, end, section, releases, bytes left out, digest].

    The section of the library may be longer than the block by padding, less than 16 zero bytes, and by nothing else."""
    first, end, section, releases, holes = given[:5]
    size, digests = number(end) - number(first), set()
    for data, _ in sorted(library_section(line, section, releases, folder)):
        if len(data) < size or any(data[size:]) or len(data) - size > 15:
            raise ValueError(f"{line['object']}: {section} has {len(data)} bytes, the block {size}")
        digests.add(hashlib.sha256(without(data[:size], holes)).hexdigest())
    if len(digests) != 1:
        raise ValueError(f"{line['object']}: {section} is not the same in these releases")
    return [first, end, section, releases, holes, digests.pop()]


def addresses(line, code):
    """[(offset, kind, address)] that the address fields hold, and the offsets of those that lead nowhere by themselves."""
    out, high, alone = [], {}, []
    unused = set()
    for at in range(0, len(code), 4):
        word = struct.unpack_from('<I', code, at)[0]
        op, rs, rt, low = word >> 26, word >> 21 & 31, word >> 16 & 31, (word & 0x7FFF) - (word & 0x8000)
        if at in line['jumps']:
            if op in (2, 3):
                out.append((at, 'jump', (line['vma'] & 0xF0000000) | (word & 0x3FFFFFF) << 2))
            else:
                alone.append(at)
        elif at in line['halves']:
            if op == 15:
                high[rt] = (at, (word & 0xFFFF) << 16)
                unused.add(at)
            elif rs in high:
                unused.discard(high[rs][0])
                out.append((at, 'data', high[rs][1] + low & 0xFFFFFFFF))
            else:
                alone.append(at)
    return out, sorted([*alone, *unused])


def object_findings(line, blob, routines, areas=()):
    where = f"{line['container']} 0x{number(line['foff']):X} {line['library']}/{line['object']}"
    foff, size = number(line['foff']), line['size']
    code = blob[foff:foff + size]
    if len(code) != size:
        return [where + ': the file ends inside the object']
    if any(not 0 <= at <= size - 4 or at % 4 for at in line['jumps'] + line['halves']) or set(line['jumps']) & set(line['halves']):
        return [where + ': the address fields of the line are not words of the object']
    starts = [0, *[at for _, at, _ in line['routines']][1:]]
    for (name, _, want), have in zip(line['routines'], digests(masked(code, line), starts)):
        if want != have:
            return [f'{where}: a byte outside the address fields differs from the library in {name}']
    if not line['routines']:
        return [where + ': the line names no routine']
    if not line['jumps'] and not line['halves']:
        return []
    out, vma = [], number(line['vma'])
    line = dict(line, vma=vma)
    found, alone = addresses(line, code)
    out += [f'{where}: the address field at +0x{at:X} has no other half' for at in alone]
    calls = {}
    for name in line.get('calls', []):
        if name not in routines:
            out.append(f'{where}: {name} is no library routine of this program or of the executable')
        else:
            calls[routines[name]] = name
    calls.update({number(at): f'{name} at 0x{number(at):X}' for at, name, _ in line.get('outside', [])})
    data = [(number(a), number(b)) for a, b, _ in line.get('data', [])]
    used = set()
    for at, kind, to in found:
        if to - vma in line['labels']:
            continue
        if kind == 'jump' and to in calls:
            used.add(calls[to])
            continue
        block = [d for d in data if d[0] <= to < d[1] or to == d[1]]
        if kind == 'data' and block:
            used.add(block[0])
            continue
        if kind == 'data' and any(a <= to <= b for a, b in areas):
            continue
        if to in calls:                                             # a routine whose address the code takes
            used.add(calls[to])
            continue
        out.append(f'{where}: the {kind} at +0x{at:X} leads to 0x{to:08X}, which is no label of the object, no library routine and no data that the line names')
    out += [f'{where}: nothing in the object leads to {x if isinstance(x, str) else "0x%X..0x%X" % x}' for x in [*calls.values(), *data] if x not in used]
    return out


def disc_findings(line, code):
    """The bytes of the range of a line of code against its digest of the disc."""
    foff, size = number(line['foff']), line['size']
    where = f"{line['container']} 0x{foff:X}..0x{foff + size:X} {line['library']}/{line['object']}"
    if not line.get('disc_sha256'):
        return [where + ": the line has no digest of the disc's bytes (--digests makes it)"]
    if hashlib.sha256(code).hexdigest() != line['disc_sha256']:
        return [where + ": the bytes are not those of the digest that the line has of the disc"]
    return []


def findings(root, container, blob):
    """What speaks against the library ranges of one container; an empty list when nothing does."""
    root, out = Path(root), []
    lines = [x for x in records(root / LEDGER) if x['container'] == container]
    tables, places = [x for x in lines if 'data_sha256' in x], [x for x in lines if 'areas' in x]
    lines = [x for x in lines if 'data_sha256' not in x and 'areas' not in x]
    held = [k for k in regions(root) if k[0] == container]
    if container == 'slus':
        held += [('slus', a, b - a, 'sdk_asm') for a, b in segments(root)]
    routines = library_routines(root) if any(x['jumps'] or x['halves'] for x in lines) else {}
    routines.update({name: number(x['vma']) + at for x in lines if 'vma' in x for name, at, _ in x['routines']})     # its own copy comes before that of the executable
    spans = sorted((number(x['foff']), number(x['foff']) + x['size']) for x in lines)
    out += [f'{container}: two objects of {LEDGER} overlap at 0x{b[0]:X}' for a, b in zip(spans, spans[1:]) if a[1] > b[0]]
    covered = bytearray(len(blob))                                  # 1: library code by the coverage ledger, 2: by a signature
    for _, foff, size, category in held:
        if category == 'sdk_asm':
            covered[foff:foff + size] = bytes(x | 1 for x in covered[foff:foff + size])
    for a, b in spans:
        covered[a:b] = bytes(x | 2 for x in covered[a:b])
        rest = [i for i in range(a, min(b, len(blob))) if covered[i] == 2 and blob[i]]
        if rest:
            out.append(f'{container}: the object at 0x{a:X} is longer than its library range: 0x{rest[0]:X} is left out')
    for _, foff, size, category in held:
        if category == 'sdk_asm':
            more = covered.find(1, foff, foff + size)
            if more >= 0:
                out.append(f'{container}: no object of {LEDGER} covers the library range 0x{foff:X}..0x{foff + size:X} at 0x{more:X}')
    areas, reached = {}, {}
    for x in places:
        areas.setdefault(x['library'], []).extend((number(a), number(b)) for a, b, _ in x['areas'])
    for line in lines:
        out += object_findings(line, blob, routines, areas.get(line['library'], ()))
        own = [(number(a), number(b)) for a, b, _ in line.get('data', [])]
        code = blob[number(line['foff']):number(line['foff']) + line['size']]
        out += disc_findings(line, code)
        if areas and len(code) == line['size']:
            reached.setdefault(line['library'], set()).update(to for _, kind, to in addresses(dict(line, vma=number(line['vma'])), code)[0] if kind == 'data' and not any(a <= to <= b for a, b in own))
    every = sorted((a, b, name) for name, spans_of in areas.items() for a, b in spans_of)
    out += [f'{container}: the area 0x{b[0]:08X}..0x{b[1]:08X} of {b[2]} overlaps one of {a[2]}' for a, b in zip(every, every[1:]) if a[1] >= b[0]]
    for a, b, name in every:
        there = {to for to in reached.get(name, ()) if a <= to <= b}
        if not there or (min(there), max(there)) != (a, b):
            out.append(f'{container}: the area 0x{a:08X}..0x{b:08X} of {name} does not end where its code leads')
    # the records of library data are the blocks that the objects name, whole
    blocks = {(number(a) - number(x['vma']) + number(x['foff']), number(b) - number(a)) for x in lines for a, b, _ in x.get('data', [])}
    out += [f'{container}: no library object names the library data 0x{foff:X}..0x{foff + size:X}' for _, foff, size, category in held
            if category == 'sdk_data' and (foff, size) not in blocks | {(number(x['foff']), x['size']) for x in tables}]
    for line in tables:
        foff, size = number(line['foff']), line['size']
        where = f"{container} 0x{foff:X} {line['library']}/{line['object']}"
        if (container, foff, size, 'sdk_data') not in held:
            out.append(f'{where}: no record of library data has its {size} bytes')
        if len(blob) < foff + size or hashlib.sha256(blob[foff:foff + size]).hexdigest() != line['data_sha256']:
            out.append(f'{where}: the data differ from the library')
        elif number(line['vma']) - foff not in {number(x['vma']) - number(x['foff']) for x in lines}:
            out.append(f'{where}: it does not stand at the address where the code looks for it')
        elif not any(foff <= a and a + n <= foff + size for a, n in blocks):
            out.append(f'{where}: no code of a library object leads into it')
    for line in lines:
        for first, end, section, _, holes, want in line.get('sections', []):
            foff = number(first) - number(line['vma']) + number(line['foff'])
            where = f"{container} 0x{foff:X} {line['library']}/{line['object']} {section}"
            if [number(first), number(end)] not in [[number(a), number(b)] for a, b, _ in line.get('data', [])]:
                out.append(f'{where}: the object names no such block of data')
            if hashlib.sha256(without(blob[foff:foff + number(end) - number(first)], holes)).hexdigest() != want:
                out.append(f'{where}: the data differ from the library')
    return out


def on_word(root, container):
    """What rests on the word of a line alone, for one container: [text].  A record of library data whose length no library file gave, and an
    address outside the disc.  Nor are the bytes of a block that the digest leaves out.  None of it is a finding; whoever reads a result has to see it."""
    lines, out = [x for x in records(Path(root) / LEDGER) if x['container'] == container and 'areas' not in x], []
    held = {(foff, foff + size) for name, foff, size, category in regions(root) if name == container and category == 'sdk_data'}
    whole = [(number(x['foff']), number(x['foff']) + x['size']) for x in lines if 'data_sha256' in x]
    for x in lines:
        proved = [(number(a), number(b)) for a, b, *_ in x.get('sections', [])]
        for a, b, _ in x.get('data', []):
            at, end = (number(v) - number(x['vma']) + number(x['foff']) for v in (a, b))
            if (at, end) in held - set(whole) and (number(a), number(b)) not in proved:
                out.append(f"{x['object']}: the length of the data 0x{at:X}..0x{end:X}")
        for first, _, section, _, holes, _ in x.get('sections', []):
            at = number(first) - number(x['vma']) + number(x['foff'])
            out += [f"{x['object']}: the {b - a} bytes 0x{at + a:X}..0x{at + b:X} of its {section}, left out of the comparison" for a, b in holes]
        out += [f"{x['object']}: {name} at 0x{number(at):X}, {why}" for at, name, why in x.get('outside', [])]
    return out


def write_digests(root, blobs):
    """Give each line of code that has none the digest of its range on the disc: (how many, what speaks against it).  Nothing is written when anything does."""
    path, new, count = Path(root) / LEDGER, [], 0
    before = path.read_text()
    for text in before.splitlines():
        line = json.loads(text) if text.strip() else {}
        if 'routines' in line and 'disc_sha256' not in line:
            foff = number(line['foff'])
            line['disc_sha256'] = hashlib.sha256(blobs[line['container']][foff:foff + line['size']]).hexdigest()
            text, count = json.dumps(line, separators=(',', ':')), count + 1
        new.append(text + '\n')
    path.write_text(''.join(new))
    against = ['not checked to the end']
    try:
        against = [x for container, blob in blobs.items() for x in findings(root, container, blob)]
    finally:
        if against:
            path.write_text(before)
    return (0 if against else count), against


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--signatures', type=Path, metavar='DIR')
    parser.add_argument('--libraries', type=Path, metavar='DIR')
    parser.add_argument('--digests', action='store_true', help="write the digest of the disc's bytes into each line of code that has none")
    parser.add_argument('--line', metavar='JSON', help='container, foff, vma, library, object, releases, calls, data')
    args = parser.parse_args(argv)
    dump = lambda x: json.dumps(x, separators=(',', ':'))
    if args.line:
        make, folder = (data_line_of, args.libraries) if args.libraries else (line_of, args.signatures)
        print(dump(dict(schema=SCHEMA, **make(json.loads(args.line), folder))))
        return 0
    lines, out, word = records(args.root / LEDGER), [], []
    if args.signatures:
        for line in (x for x in lines if 'data_sha256' not in x and 'areas' not in x):
            if line_of({k: v for k, v in line.items() if k not in ('size', 'jumps', 'halves', 'labels', 'routines')}, args.signatures) != line:
                out.append(f"{line['container']} 0x{number(line['foff']):X}: the line is not what the signature of {line['library']}/{line['object']} gives")
    if args.libraries:
        for line in (x for x in lines if 'data_sha256' in x):
            if data_line_of(line, args.libraries) != line:
                out.append(f"{line['container']} 0x{number(line['foff']):X}: the line is not what the library file gives for {line['library']}/{line['object']}")
        for line in lines:
            for given in line.get('sections', []):
                if section_of(line, given, args.libraries) != given:
                    out.append(f"{line['container']} 0x{number(line['foff']):X}: {given[2]} is not what the library file gives for {line['library']}/{line['object']}")
    blobs = {}
    for container in records(args.root / 'ledger/containers.jsonl') + ([dict(container='slus', file='slus_006.14')] if any(x['container'] == 'slus' for x in lines) else []):
        path = args.root / ('baserom' if container['container'] == 'slus' else 'work/disc/containers') / container['file']
        blobs[container['container']] = path.read_bytes()
    if args.digests:
        count, against = (0, out) if out else write_digests(args.root, blobs)
        print('\n'.join([*against, 'nothing written' if against else f'{count} digests written']))
        return 1 if against else 0
    for container, blob in blobs.items():
        out += findings(args.root, container, blob)
        word += [f"on the word of the line: {container} {x}" for x in on_word(args.root, container)]
    for text in out + word:
        print(text)
    print(f"{sum('areas' not in x for x in lines)} library objects, " + f'{len(out)} findings, {len(word)} on the word of a line' + (', compared with the signature files too' if args.signatures else '') + (', the data with the library files too' if args.libraries else ''))
    return 1 if out else 0


if __name__ == '__main__':
    sys.exit(main())
