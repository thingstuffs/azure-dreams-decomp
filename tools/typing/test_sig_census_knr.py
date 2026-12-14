"""sig_census / headers.model: K&R definitions carry their declared formal types.

    python3 -m unittest tools.typing.test_sig_census_knr
"""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / 'headers')]
import model as M  # noqa: E402
import sig_census as C  # noqa: E402

COMMON = '''#ifndef COMMON_H
#define COMMON_H
typedef unsigned char  u8;
typedef signed char    s8;
typedef unsigned short u16;
typedef short          s16;
typedef unsigned int   u32;
typedef int            s32;
typedef struct SVECTOR { s16 vx, vy, vz, pad; } SVECTOR;
#endif
'''
FILES = {
    'include/common.h': COMMON,
    'include/feat/spark.h': '#ifndef FEAT_SPARK_H\n#define FEAT_SPARK_H\n#include "common.h"\n'
                            'void spark(void *o, s32 x);\ns32 pick(u16 *f, s32 n);\n'
                            'void narrow(s16 a, s16 b);\nvoid wrong(u8 a);\n'
                            'void quad(SVECTOR a, s32 shade);\n#endif\n',
    'src/feat/spark.c': '#include "feat/spark.h"\nvoid spark(o, x)\nvoid *o;\ns16 x;\n{ }\n'
                        's32 pick(f, n)\ns32 n; u16 *f;\n{ return n; }\n'
                        'void quad(a, shade)\nSVECTOR a; u16 shade;\n{ }\n'
                        'void bare(a, b)\n{ }\n'
                        'void narrow(a, b)\ns16 a; s16 b;\n{ }\n'
                        'void wrong(a)\ns16 a;\n{ }\n',
}


class KnrCensusTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(tempfile.mkdtemp(prefix='knr_census.'))
        for rel, text in FILES.items():
            (cls.root / rel).parent.mkdir(parents=True, exist_ok=True)
            (cls.root / rel).write_text(text)
        cls.census = C.Census(cls.root)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.root, ignore_errors=True)

    def test_model_reads_the_declaration_list(self):
        defs = self.census.plan.defs
        self.assertEqual(defs['spark'][0].knr_params, [['void', '*', 'o'], ['s16', 'x']])
        self.assertEqual(defs['pick'][0].knr_params, [['u16', '*', 'f'], ['s32', 'n']])    # identifier order
        self.assertEqual(defs['bare'][0].knr_params, [['int', 'a'], ['int', 'b']])            # undeclared: int
        self.assertTrue(defs['spark'][0].knr)
        self.assertEqual(defs['spark'][0].params, [['o'], ['x']])                             # unchanged

    def test_definition_key_is_the_promoted_signature(self):
        info = self.census.info('spark')
        self.assertEqual(info.owner, None)                    # the planner still holds the name
        self.assertEqual(info.row.reason, 'knr_definition')
        self.assertEqual([C.key_text(k) for k in info.def_keys], ['void (void*, s32)'])
        self.assertFalse(info.conflict)                       # the header spells the promoted types
        self.assertEqual(info.knr, dict(declared='void (void*, s16)', promoted='void (void*, s32)', narrowed=[2],
                                        owner_header='include/feat.h'))       # the planner's folder header
        self.assertEqual(info.to_json()['knr']['narrowed'], [2])

    def test_unnarrowed_and_record_formals(self):
        self.assertEqual(self.census.info('pick').knr['narrowed'], [])
        q = self.census.info('quad').knr
        self.assertEqual((q['declared'], q['promoted'], q['narrowed']),
                         ('void (struct SVECTOR, u16)', 'void (struct SVECTOR, s32)', [2]))

    def test_gnu_override_spelling_is_no_conflict_other_types_are(self):
        self.assertFalse(self.census.info('narrow').conflict)       # declared types: the GNU override
        self.assertTrue(self.census.info('wrong').conflict)         # u8 is neither s16 nor its promotion

    def test_promote(self):
        self.assertEqual(M.promote(('u16', 0, 'int')), ('s32', 0, 'int'))
        self.assertEqual(M.promote(('s8', 0, 'int')), ('s32', 0, 'int'))
        self.assertEqual(M.promote(('u32', 0, 'int')), ('u32', 0, 'int'))
        self.assertEqual(M.promote(('s16', 1, 'ptr')), ('s16', 1, 'ptr'))
        self.assertEqual(M.promote(('f32', 0, 'float')), ('f64', 0, 'float'))


if __name__ == '__main__':
    unittest.main()
