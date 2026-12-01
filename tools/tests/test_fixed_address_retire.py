#!/usr/bin/env python3
"""Unit tests for tools/typing/fixed_address_retire.py: small fixtures parsed by clang."""
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1]
REPO = TOOLS.parent
sys.path[:0] = [str(TOOLS / 'typing'), str(TOOLS), str(TOOLS / 'lint')]
import fixed_address_retire as F  # noqa: E402

HEADER = ('typedef int s32;\ntypedef unsigned short u16;\ntypedef unsigned char u8;\n'
          'typedef struct Log { s32 seed; u16 flags; u16 length; } Log;\n'
          'typedef struct GameState { u8 header[0x10]; Log log; s32 words[4]; } GameState;\n'
          '#define GAME_STATE ((GameState *)0x80010000)\n'
          'typedef struct Scratch { s32 a; } Scratch;\n'
          '#define SCRATCH_REC ((Scratch *)0x1F800000)\n'
          'extern Log saved_log;\n')


def fixture(test, body, names=''):
    td = tempfile.TemporaryDirectory()
    test.addCleanup(td.cleanup)
    root = Path(td.name)
    for d in ('include', 'src', 'config'):
        (root / d).mkdir()
    (root / 'include/state.h').write_text(HEADER)
    (root / 'config/names.tsv').write_text('# test\n' + names)
    (root / 'src/a.c').write_text('#include "state.h"\n' + body)
    return root


def census(root):
    names, accessors = F.load_names(root), F.load_accessors(root)
    unit, sites, err = F.census_file(root, 'src/a.c', None, names, accessors)
    return unit, sites


@unittest.skipUnless(shutil.which('clang'), 'needs clang')
class CensusTest(unittest.TestCase):
    def test_classes_and_spellings(self):
        root = fixture(self,
                       'int f(void) {\n'
                       '    Log *l = (Log *)0x80010010;\n'
                       '    int n = ((Log *)0x80010010)->length;\n'
                       '    u8 *b = (u8 *)0x80010000;\n'
                       '    n += *(u16 *)0x1F801070;\n'
                       '    n += ((Scratch *)0x1F800000)->a;\n'
                       '    n += ((Log *)0x80020000)->seed;\n'
                       '    n += ((s32 *)0x80030000)[1];\n'
                       '    n += (int)(u8 *)0x80010000;\n'
                       '    return n + (int)l + b[2] + ((u8 *)0x80010000)[3];\n}\n',
                       names='0x80020000\tD_80020000\tsaved_log\tfixture\n')
        unit, sites = census(root)
        got = [(s.cls, s.edit[2] if s.edit else '') for s in sites]
        self.assertEqual(got, [
            ('inside_record', '&GAME_STATE->log'),
            ('inside_record', 'GAME_STATE->log.length'),
            ('record_offset', ''),              # a byte cursor over the block
            ('hardware_register', ''),
            ('inside_record', 'SCRATCH_REC'),
            ('named_same_type', 'saved_log.seed'),
            ('no_name', ''),
            ('record_offset', ''),              # the block's address as a number
            ('record_offset', ''),              # an index from the block's base
        ])

    def test_edits_apply(self):
        import int_pointer_retire as I
        root = fixture(self, 'int f(void) {\n    return ((Log *)0x80010010)->length + *(s32 *)0x80010018;\n}\n')
        _, sites = census(root)
        text = I.apply_edits((root / 'src/a.c').read_text(), [s.edit for s in sites])
        self.assertIn('return GAME_STATE->log.length + GAME_STATE->words[0];', text)


if __name__ == '__main__':
    unittest.main()
