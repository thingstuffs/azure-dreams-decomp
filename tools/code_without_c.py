#!/usr/bin/env python3
"""Routines on the disc that are code and have no C: what the disc census (tools/physical_census.py) gives another class.

A class says what a range of bytes is, and a wrong class can hide a program: eight routines of an older build stood in a
class of their own until 2027 and were counted as done.  So every `jr ra` of a program that lies outside the C, the library
and the hand-written assembler is asked: its routine goes back to the end of the one before it, or to a word that is no
instruction.  A routine of WORDS or more, whose body is not that of a routine with C elsewhere (addresses masked), has no C.
The packed menu programs are asked after unpacking.

config/physical_census/code_without_c.tsv lists those that stay, each with its reason.  A routine that is not listed is
refused, and so is a row that no longer finds one.  A row with `*` for the offset stands for a whole program: its two numbers
(routines, bytes) may only fall (WHOLE).  This finds no routine that ends without `jr ra`, and none that is shorter than WORDS.
Nor does it find a routine whose last two words alone are C, or one whose body equals that of a routine with C.
"""
from __future__ import annotations

import hashlib
import json
from pathlib import Path
import struct

from tools import coverage as C

KNOWN = 'config/physical_census/code_without_c.tsv'
HEAD = 'program\toffset\tsize\troutines\treason'
OLDER_MENU = 'config/physical_census/older_menu_streams.json'
CODE = ('c_text', 'sdk_asm', 'hand_asm')
WHOLE = {'older menu': (331, 53604)}           # the programs that one row may stand for, with the most routines and bytes it may say
WORDS = 8
LIMIT = 4000                         # words: no routine of the game is longer
JR_RA = 0x03E00008
OPCODES = {*range(0, 17), 18, *range(0x20, 0x27), *range(0x28, 0x2C), 0x2E, 0x32, 0x3A}
FUNCTIONS = {0, 2, 3, 4, 6, 7, 8, 9, 12, 13, 16, 17, 18, 19, 24, 25, 26, 27, *range(32, 40), 42, 43}


def instruction(word):
    """Can the word be an instruction that the compiler of the game writes?"""
    op = word >> 26
    if op == 0:
        return word == 0 or (word & 63) in FUNCTIONS and not ((word & 63) in (33, 35, 36, 37) and word >> 6 & 31)
    if op == 1:
        return (word >> 16 & 31) in (0, 1, 16, 17)
    return op in OPCODES


def body(words):
    """A digest of a routine without its addresses: jump targets, `lui`, and the 16-bit halves added to a register that a `lui` filled."""
    out, high = [], {28}             # registers that hold an address of the link; $gp always does
    for w in words:
        op, rs, rt = w >> 26, w >> 21 & 31, w >> 16 & 31
        if op in (2, 3):
            out.append(op << 26)
            if op == 3:
                high &= {*range(16, 24), 28, 30}
            continue
        address = op == 15 or rs in high and (op in (8, 9) or op >= 0x20)
        out.append(w & 0xFFFF0000 if address else w)
        if op == 0:
            if (w & 63) in (32, 33) and (rs in high or rt in high):
                high.add(w >> 11 & 31)
            elif (w & 63) not in (8, 17, 19, 24, 25, 26, 27):
                high.discard(w >> 11 & 31)
        elif 8 <= op <= 15:
            (high.add if address else high.discard)(rt)
        elif 0x20 <= op < 0x28:
            high.discard(rt)
    return hashlib.sha1(struct.pack('<%dI' % len(out), *out)).digest()


def routines(data):
    """(start, end, words) of every range that ends in `jr ra` and its delay slot."""
    words = struct.unpack_from('<%dI' % (len(data) // 4), data)
    out, at = [], data.find(struct.pack('<I', JR_RA))
    while at >= 0:
        if at % 4 == 0 and at // 4 + 1 < len(words):
            end = first = at // 4
            while first and end - first < LIMIT and words[first - 1] != JR_RA and instruction(words[first - 1]):
                first -= 1
            if first and words[first - 1] == JR_RA:
                first += 1           # the delay slot of the routine before
            while first < end and not words[first]:
                first += 1
            if first <= end:
                out.append((first * 4, at + 8, words[first:end + 2]))
        at = data.find(struct.pack('<I', JR_RA), at + 1)
    return out


def without_c(programs):
    """programs: {name: (bytes, extents of its code that is accounted for)}.  {name: [(start, size)]} of the routines without C."""
    known, rest = set(), {}
    for name, (data, spans) in programs.items():
        owned = iter(C.merge(spans))
        low, high = next(owned, (len(data), len(data)))
        for start, end, words in routines(data):
            while high < end:
                low, high = next(owned, (len(data) + 1, len(data) + 1))
            if low <= end - 8:
                known.add(body(words))
            elif len(words) >= WORDS:
                rest.setdefault(name, []).append((start, end - start, words))
    found = {name: [(a, n) for a, n, words in found if body(words) not in known] for name, found in rest.items()}
    return {name: rows for name, rows in found.items() if rows}


def read_known(text):
    lines = [line for line in text.splitlines() if line and not line.startswith('#')]
    if not lines or lines[0] != HEAD:
        raise ValueError(f'{KNOWN}: the header is not {HEAD!r}')
    rows = [line.split('\t') for line in lines[1:]]
    for row in rows:
        if len(row) != 5 or not row[4].strip():
            raise ValueError(f'{KNOWN}: a row has five cells and a reason: {row}')
    if len({tuple(row[:2]) for row in rows}) != len(rows):
        raise ValueError(f'{KNOWN}: a routine is listed twice')
    return rows


def problems(found, rows):
    """What the list does not say of the routines found, and what it says of routines that are not there."""
    out, left = [], {name: dict(spans) for name, spans in found.items()}
    for name, offset, size, count, _ in rows:
        mine = left.get(name, {})
        if offset == '*':
            now = len(mine), sum(mine.values())
            most = WHOLE.get(name)
            if not most or int(count) > most[0] or int(size) > most[1]:
                out.append(f'{name}: one row cannot stand for {count} routines and {size} bytes of it')
            if not mine or now != (int(count), int(size)):
                out.append(f'{name}: {now[0]} routines, {now[1]} bytes without C, and {KNOWN} says {count} and {size}'
                           + ('' if now[0] > int(count) or now[1] > int(size) else ': lower the row'))
            left[name] = {}
        elif mine.pop(int(offset, 16), None) != int(size, 16) or count != '1':
            out.append(f'{name} +{offset}: listed in {KNOWN}, and no routine without C of {size} bytes is there')
    out += [f'{name} +0x{a:X}: a routine of 0x{n:X} bytes without C, in no row of {KNOWN}'
            for name, spans in sorted(left.items()) for a, n in sorted(spans.items())]
    return out


def packed(root, retail):
    """The packed menu programs: the one of the released game, whose code is C, and the older one."""
    from tools.decoded.lz import decode
    from tools import decoded_images
    out = {}
    for image in decoded_images.manifests(root):
        data, _ = decoded_images.reproduce(root, image)
        base = decoded_images.number(image['address'])
        spans = [(decoded_images.number(f['address']) - base, decoded_images.number(f['size'])) for unit in image['units'] for f in unit['functions']]
        out['packed ' + image['image']] = data, [[a, a + n] for a, n in spans]
    older = b''.join(decode(retail[r['foff']:r['foff'] + r['size']], r['decoded_size'])[0]
                     for r in json.loads((Path(root) / OLDER_MENU).read_text()))
    out['older menu'] = older, []
    return out


def check(root, containers):
    """containers: {name: (bytes, {class: extents})} of the census.  The sentence of the census, or a refusal."""
    programs = {name: (data, [span for label in CODE for span in owned.get(label, ())]) for name, (data, owned) in containers.items()}
    programs.update(packed(root, containers['dungeon'][0]))
    found = without_c(programs)
    bad = problems(found, read_known((Path(root) / KNOWN).read_text()))
    if bad:
        raise ValueError('\n'.join(bad[:20]) + (f'\nand {len(bad) - 20} more' if len(bad) > 20 else ''))
    return found
