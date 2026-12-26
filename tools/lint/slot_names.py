#!/usr/bin/env python3
"""A scene slot number in a name or comment is the slot that the routine registers.

usage: slot_names.py [--root DIR] [--list]      exit 1 on a difference

Reads every call of register_object_slot_with_tables(object, SLOT, ...) under src/town.  Where SLOT is a number or a
name of enum TownPersonId (include/shared/town_person_ids.h), three places may repeat it, and each must agree: the name of the routine that holds the call (initialize_scene_slot_38,
init_person_slot_fifty_one), the name of its file when that names one slot, and the comment above the routine
("scene slot 38" or the name of the person, TOWN_PERSON_...; a list as in "scene slots 21 and 33" is not read).  A number written 0x15 or in words counts by its value; digits
in a name are decimal, so init_actor_slot_30 for slot 0x30 is a difference.  --list prints every call.
"""
import argparse
from pathlib import Path
import re
import sys

UNITS = 'zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen ' \
        'seventeen eighteen nineteen'.split()
TENS = 'twenty thirty forty fifty sixty seventy eighty ninety'.split()
CALL = re.compile(r'\bregister_object_slot_with_tables\s*\(\s*\w+\s*,\s*(0[xX][0-9a-fA-F]+|\d+|TOWN_PERSON_\w+)\s*,')
ROUTINE = re.compile(r'^(?![ \t#/*}])[^\n;=#]*?\b(\w+)\s*\([^;{}]*\)\s*\{', re.M)
COMMENT = re.compile(r'/\*(?:(?!\*/).)*\*/\s*\Z', re.S)
IN_COMMENT = re.compile(r'\bslot (0x[0-9a-f]+|\d+)\b', re.I)
PERSON = re.compile(r'\bTOWN_PERSON_\w+')
PEOPLE = 'include/shared/town_person_ids.h'


def people(root):
    """{name: number} of enum TownPersonId; empty when the tree has no such header."""
    path = Path(root) / PEOPLE
    text = path.read_text(errors='replace') if path.is_file() else ''
    return {n: int(v, 0) for n, v in re.findall(r'^\s*(TOWN_PERSON_\w+)\s*=\s*(0[xX][0-9a-fA-F]+|\d+)', text, re.M)}


def in_name(name):
    """The slot number a name states after "slot_", in digits or words, or None."""
    m = re.search(r'(?:^|_)slot_([a-z0-9_]+)', name)
    if not m:
        return None
    words = m[1].split('_')
    if words[0].isdigit():
        return int(words[0])
    if words[0] in UNITS:
        return UNITS.index(words[0])
    if words[0] in TENS:
        ten = 20 + 10 * TENS.index(words[0])
        return ten + UNITS.index(words[1]) if len(words) > 1 and words[1] in UNITS[1:10] else ten
    return None


def check(path, text, names={}):
    """(calls, differences) of one file; a difference is (line, what, stated number, registered number)."""
    calls, wrong = [], []
    routines = list(ROUTINE.finditer(text))
    for call in CALL.finditer(text):
        line = text.count('\n', 0, call.start()) + 1
        slot = names.get(call[1]) if call[1].startswith('TOWN_') else int(call[1], 0)
        if slot is None:
            wrong.append((line, 'the call: %s is not in the list of people, it' % call[1], -1, -1))
            continue
        holder = [r for r in routines if r.start() < call.start()]
        if not holder:
            continue
        holder = holder[-1]
        calls.append((line, holder[1], slot))
        stated = in_name(holder[1])
        if stated is not None and stated != slot:
            wrong.append((line, 'routine ' + holder[1], stated, slot))
        above = COMMENT.search(text, 0, holder.start())
        numbers = [int(n, 0) for n in IN_COMMENT.findall(above[0])] if above else []
        numbers += [names.get(n, -1) for n in PERSON.findall(above[0])] if above else []
        if numbers and slot not in numbers:
            wrong.append((line, 'comment of ' + holder[1], numbers[0], slot))
    stated = in_name(Path(path).stem)
    if calls and stated is not None and stated not in [c[2] for c in calls]:
        wrong.append((calls[0][0], 'file name', stated, calls[0][2]))
    return calls, wrong


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    ap.add_argument('--list', action='store_true', help='print every call')
    args = ap.parse_args(argv)
    total = bad = 0
    names = people(args.root)
    for path in sorted((args.root / 'src/town').rglob('*.c')):
        rel = path.relative_to(args.root).as_posix()
        calls, wrong = check(rel, path.read_text(errors='replace'), names)
        total += len(calls)
        bad += len(wrong)
        if args.list:
            for line, name, slot in calls:
                print('%s:%d %s %d' % (rel, line, name, slot))
        for line, what, stated, slot in wrong:
            print('SLOT %s:%d: %s says %d, the call registers %d' % (rel, line, what, stated, slot))
    if not total:
        print('slot names: no call of register_object_slot_with_tables found')
        return 1
    print('slot names: %d calls, %d differences' % (total, bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
