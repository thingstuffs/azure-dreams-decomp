"""proto_families: the per-name row, the difference kinds and the ranking (stub census objects, no compiler).

    python3 -m unittest tools.typing.test_proto_families
"""
from pathlib import Path
from types import SimpleNamespace as NS
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent))
import proto_families as F  # noqa: E402

S32, S16, U16, VOIDP = ('s32', 0), ('s16', 0), ('u16', 0), ('void', 1)
DEF_KEY = (S32, (S32, S32, S16), False)

CALLER = '''#include "a.h"
extern s16 probe(u16 x, u16 y, s16 limit);

void walk(Pos *p, s32 z) {
    s32 h;

    h = probe((u16)p->x, p->y, (s16)(z - 0x20));
    h += probe(p->x, p->y, z);
}
'''


def site(path, key, header=False, line=1):
    return NS(path=path, key=key, in_header=header, line=line, text='', cls='')


def info(name='probe', sites=(), users=('src/a.c',), defs=None, owner='include/a.h'):
    defs = defs if defs is not None else [NS(path='src/def.c', proto='s32 probe(s32 x, s32 y, s16 limit)',
                                             static=False)]
    keys = sorted({s.key for s in sites} | {DEF_KEY}, key=repr)
    return NS(name=name, sites=list(sites), users=list(users), definitions=defs, def_keys=[DEF_KEY] * len(defs),
              keys=keys, owner=owner, row=None, header_users=[])


class DifferenceTest(unittest.TestCase):
    def test_kinds(self):
        self.assertEqual(F.difference_kind(DEF_KEY, DEF_KEY), 'same')
        self.assertEqual(F.difference_kind((S32, None, False), DEF_KEY), 'knr')
        self.assertEqual(F.difference_kind((S16, None, False), DEF_KEY), 'knr_ret')
        self.assertEqual(F.difference_kind((S16, (U16, U16, S16), False), DEF_KEY), 'int_width')
        self.assertEqual(F.difference_kind((S32, (S32, S32), False), DEF_KEY), 'arity')
        self.assertEqual(F.difference_kind((S32, (VOIDP, S32, S16), False), DEF_KEY), 'mixed')
        self.assertEqual(F.difference_kind((S32, (('u8', 1),), False), (S32, (VOIDP,), False)), 'pointer')
        self.assertEqual(F.difference_kind(DEF_KEY, None), 'no_definition')

    def test_key_text(self):
        self.assertEqual(F.key_text(DEF_KEY), 's32 (s32, s32, s16)')
        self.assertEqual(F.key_text((S16, None, False)), 's16 ()')
        self.assertEqual(F.key_text((VOIDP, (), True)), 'void* (...)')


class RowTest(unittest.TestCase):
    def test_row(self):
        i = info(sites=[site('src/a.c', (S16, (U16, U16, S16), False)), site('include/a.h', DEF_KEY, True),
                        site('src/b.c', (S16, None, False))])
        row = F.family_row(i, {'probe': {'status': 'partial', 'floor_class': 'return_width'}}, set(), [],
                           {'src/def.c': ['dungeon_bank_1']}, {'src/def.c': 2}, lambda rel: CALLER)
        self.assertEqual(row['declarations'], 3)
        self.assertEqual(row['knr'], 1)
        self.assertEqual(row['in_headers'], 1)
        self.assertEqual(row['calls'], 2)
        self.assertEqual(row['calls_with_arg_cast'], 1)
        self.assertEqual(row['calling_units'], 1)
        self.assertEqual(row['floor'], 'partial:return_width')
        self.assertEqual(row['differences'], 'int_width:1,knr_ret:1,same:1')
        self.assertEqual(row['def_images'], 'dungeon_bank_1 +2 placed')
        self.assertEqual(row['owned_elsewhere'], '')

    def test_owned_elsewhere(self):
        i = info(defs=[NS(path='src/town/player/x.c', proto='void probe(void)', static=False)])
        row = F.family_row(i, {}, set(), ['src/town/player'], {}, {}, lambda rel: '')
        self.assertEqual(row['owned_elsewhere'], 'yes')
        row = F.family_row(info(), {}, {'probe'}, [], {}, {}, lambda rel: '')
        self.assertEqual(row['owned_elsewhere'], 'yes')

    def test_exclude_tsv(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / 'f.tsv'
            p.write_text('function\trole\nalpha\tcaller\nbeta\tcallee\n')
            self.assertEqual(F.excluded_names([p]), {'alpha', 'beta'})

    def test_rank(self):
        rows = F.rank([dict(name='b', declarations=2, calls=1), dict(name='a', declarations=5, calls=0),
                       dict(name='c', declarations=2, calls=9)])
        self.assertEqual([(r['name'], r['rank']) for r in rows], [('a', 1), ('c', 2), ('b', 3)])


if __name__ == '__main__':
    unittest.main()
