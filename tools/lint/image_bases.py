#!/usr/bin/env python3
"""Compare the address of every linked image with the addresses that the image itself holds.

A `j` or `jal` holds only 28 bits of its target, so a base found by jump targets alone does not know its top four
bits. Two other sources do: an address that the code builds (lui with addiu, or with the offset of a load or store)
and a pointer in the data. This reads both in the image's bytes. An address speaks for the image when it lies in the
image at its recorded base, and against it when only its top four bits differ.

    image_bases.py --root ROOT [--all]      # the images that are contradicted, mixed or not shown (--all: every image)

`not shown` is no proof: the image holds no address of its own, and no confirmed image of the same base lies beside it.
Return code 1 when an image is contradicted: it has addresses against its base and none for it.
"""
import argparse, collections, json, struct, sys
from pathlib import Path

FILES = {'town': 'TOWN_TOWN.BIN', 'dungeon': 'DUNGEON_DUNGEON.BIN', 'main': 'MAIN_MAIN.BIN', 'ovmovie': 'OVMOVIE.BIN'}
LOADS = {9, 32, 33, 34, 35, 36, 37, 38, 40, 41, 42, 43, 46, 50, 58}      # addiu, loads and stores, gte loads and stores

NEAR = 0x8000


def num(v):
    return int(v, 0) if isinstance(v, str) else v


def built(code):
    """Addresses of one routine: a lui, and the next uses of its register until the register is written again."""
    high, out = {}, []
    for (w,) in struct.iter_unpack('<I', code[:len(code) & ~3]):
        op, rs, rt, imm = w >> 26, w >> 21 & 31, w >> 16 & 31, w & 0xffff
        if op == 15:
            high[rt] = imm << 16
            continue
        if op in LOADS and rs in high:
            out.append((high[rs] + (imm - 0x10000 if imm & 0x8000 else imm)) & 0xffffffff)
        if op == 0:
            high.pop(w >> 11 & 31, None)
        elif 8 <= op <= 14 or 32 <= op <= 38:
            high.pop(rt, None)
    return out


def verdict(base, size, addresses):
    """(for, against): counts of the addresses inside the image, by whether their top four bits are those of the base."""
    low = base & 0x0fffffff
    same = [a for a in addresses if low <= (a & 0x0fffffff) < low + size and a >> 28 in (8, 10)]
    good = sum(a >> 28 == base >> 28 for a in same)
    return good, len(same) - good


def images(root):
    for f in sorted(Path(root, 'config/link').glob('*/*.json')):
        d = json.loads(f.read_text())
        if isinstance(d, dict) and isinstance(d.get('entries'), list) and d.get('container') in FILES and 'vma' in d:
            yield f, d


def survey(root):
    """One record per linked image that places a routine: (kind, file, base, code counts, data counts).

    kind is confirmed, contradicted (addresses against the base, none for it), mixed, beside (no address of its own, but a
    confirmed image of the same base lies within NEAR) or `not shown`."""
    data, out, confirmed = {}, [], {}
    for f, d in images(root):
        c = d['container']
        if c not in data:
            data[c] = Path(root, 'work/disc/containers', FILES[c]).read_bytes()
        rows = [e for e in d['entries'] if e.get('row') and not e.get('kind') and num(e.get('size', 0))]
        if not rows:
            continue
        start, size, base = num(d['foff']), num(d['size']), num(d['vma'])
        code, covered = [], set()
        for e in rows:
            o, n = num(e['foff']), num(e['size'])
            code += built(data[c][o:o + n])
            covered.update(range(o, o + n, 4))
        words = [struct.unpack_from('<I', data[c], o)[0] for o in range(start, min(start + size, len(data[c]) - 3), 4) if o not in covered]
        cc, dc = verdict(base, size, code), verdict(base, size, words)
        good, against = cc[0] + dc[0], cc[1] + dc[1]
        kind = 'contradicted' if against and not good else 'mixed' if against else 'confirmed' if good else 'not shown'
        if good:
            confirmed.setdefault((c, base - start), []).append(start)
        out.append([kind, f.relative_to(root), base, cc, dc, c, start])
    for r in out:
        if r[0] == 'not shown' and any(abs(o - r[6]) < NEAR for o in confirmed.get((r[5], r[2] - r[6]), ())):
            r[0] = 'beside'
    return [tuple(r[:5]) for r in out]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    ap.add_argument('--all', action='store_true')
    args = ap.parse_args(argv)
    rows = survey(args.root)
    for kind, f, base, code, words in rows:
        if args.all or kind in ('contradicted', 'mixed', 'not shown'):
            print('%s\t%s\t0x%08X\tcode %d for, %d against\tdata %d for, %d against' % (kind, f, base, *code, *words))
    print(', '.join('%s %d' % x for x in sorted(collections.Counter(r[0] for r in rows).items())))
    return int(any(r[0] == 'contradicted' for r in rows))


if __name__ == '__main__':
    sys.exit(main())
