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

    def test_void_base_needs_a_void_destination_and_the_accessor(self):
        root = fixture(self, 'void f(int i) {\n'
                             '    void *v = (void *)0x80010000;\n'
                             '    u8 *bytes = (void *)0x80010000;\n'
                             '    v = ((void *)0x80010000);\n'
                             '    v = (void *)0x80010000 + i;\n'
                             '    v = (void *)0x80010010;\n'
                             '}\n')
        _, sites = census(root)
        self.assertEqual([s.edit[2] if s.edit else None for s in sites],
                         ['GAME_STATE', None, 'GAME_STATE', None, None])
        (root / 'include/state.h').write_text(HEADER.replace('0x80010000', '0x80010100'))
        self.assertFalse(any(s.edit for s in census(root)[1]))

    def test_indexed_record_requires_array_base_record_and_stride(self):
        root = fixture(self, 'void f(int i, Log row) {\n'
                             '    *(Log *)((u8 *)0x80010028 + (i * 8)) = row;\n'
                             '    *(Log *)((u8 *)0x80010028 + (i * 4)) = row;\n'
                             '    *(Log *)((u8 *)0x8001002C + (i * 8)) = row;\n'
                             '    *(Log *)((u8 *)0x80010028 + (i++ * 8)) = row;\n'
                             '    *(Log *)((u8 *)0x80010010 + (i * 8)) = row;\n'
                             '    *(s32 *)((u8 *)0x80010028 + (i * 8)) = 0;\n'
                             '}\n')
        (root / 'include/state.h').write_text(HEADER.replace('words[4];', 'words[4]; Log rows[3];'))
        _, sites = census(root)
        self.assertEqual([s.edit[2] if s.edit else None for s in sites],
                         ['GAME_STATE->rows[i]', None, None, None, None, None])

    def test_edits_apply(self):
        import int_pointer_retire as I
        root = fixture(self, 'int f(void) {\n    return ((Log *)0x80010010)->length + *(s32 *)0x80010018;\n}\n')
        _, sites = census(root)
        text = I.apply_edits((root / 'src/a.c').read_text(), [s.edit for s in sites])
        self.assertIn('return GAME_STATE->log.length + GAME_STATE->words[0];', text)



BASE = """func_80010000:
\tlui\t$2,0x8008\t\t# high
\tlw\t$2,5288($2)
\tlhu\t$3,-32768($2)
\tj\t$31
\t.word\t-2146954072
"""
NAMED = """func_80010000:
\tlui\t$2,%hi(D_800814A8) # high
\tlw\t$2,%lo(D_800814A8)($2)
\tlhu\t$3,-32768($2)
\tj\t$31
\t.word\tD_800814A8
"""


class StreamVerdictTest(unittest.TestCase):
    """A literal-to-symbol trial is judged on the assembly stream with addresses resolved, not the raw object."""

    def test_relocation_only(self):
        self.assertEqual(F.stream_verdict(BASE, NAMED), ('same_code_relocation_only', None))
        self.assertEqual(F.stream_verdict(BASE, BASE), ('same_code', None))

    def test_another_address_differs(self):
        other = NAMED.replace('%lo(D_800814A8)', '%lo(D_800814AC)')
        self.assertEqual(F.stream_verdict(BASE, other), ('code_differs', 1))
        self.assertEqual(F.stream_verdict(BASE, NAMED.replace('.word\tD_800814A8', '.word\tD_800814A8+4')),
                         ('code_differs', 4))

    def test_offsets_and_hi_carry(self):
        # 0x80018000: the low half is negative, so the high half carries
        base = '\tlui\t$2,0x8002\n\tlw\t$3,-32764($2)\n'
        named = '\tlui\t$2,%hi(D_80018000+4)\n\tlw\t$3,%lo(D_80018000+4)($2)\n'
        self.assertEqual(F.stream_verdict(base, named), ('same_code_relocation_only', None))
        self.assertEqual(F.stream_verdict(base.replace('0x8002', '0x8001'), named), ('code_differs', 0))

    def test_other_instruction_register_or_count_differs(self):
        self.assertEqual(F.stream_verdict(BASE, NAMED.replace('\tlw\t$2,', '\tlw\t$4,')), ('code_differs', 1))
        self.assertEqual(F.stream_verdict(BASE, NAMED.replace('lhu', 'lh')), ('code_differs', 2))
        self.assertEqual(F.stream_verdict(BASE, NAMED.replace('\tj\t$31\n', '')), ('code_differs', 3))
        # an address loaded as a constant (li: lui + ori) and as a symbol (la: lui + addiu) is other code
        self.assertEqual(F.stream_verdict('\tli\t$2,-2146954072\n', '\tla\t$2,D_800814A8\n'),
                         ('code_differs', 0))

    def test_absolute_load_and_store_macros_line_up_with_the_symbol_pair(self):
        # `lw $2,<address>` is the assembler's lui + lw; the named form is the compiler's own %hi/%lo pair
        literal = '\tlw\t$2,-2146954072\n\tsw\t$3,-2146954068\n'
        named = '\tlui\t$2,%hi(D_800814A8)\n\tlw\t$2,%lo(D_800814A8)($2)\n\tsw\t$3,D_800814A8+4\n'
        self.assertEqual(F.stream_verdict(literal, named), ('same_code_relocation_only', None))
        self.assertEqual(F.stream_verdict(literal, named.replace('+4', '+8')), ('code_differs', 3))

    def test_unresolved_symbol_is_not_a_relocation(self):
        self.assertEqual(F.stream_verdict('\tlw\t$2,5288($2)\n', '\tlw\t$2,%lo(saved_log)($2)\n'),
                         ('code_differs', 0))


class TrialVerdictTest(unittest.TestCase):
    """trial_file keeps a relocation-only set (raw compare differs, a secondary column) and refuses other code."""

    def run_trial(self, after_stream, require_raw=False):
        import int_pointer_retire as I
        import sign_pun_retire as SP
        from unittest import mock
        root = fixture(self, 'int f(void) {\n    return *(s32 *)0x800814A8;\n}\n')
        text = (root / 'src/a.c').read_text()
        start = text.index('*(s32 *)0x800814A8')
        site = F.Site('src/a.c', 'f', None, 0x800814A8, 's32 *', start)
        site.edit = (start, start + len('*(s32 *)0x800814A8'), 'saved_word')
        site.verdict = ''
        streams = {None: BASE}
        raw = {}
        with mock.patch.object(SP, 'baseline', return_value={'src/a.c': 'object'}), \
                mock.patch.object(SP, 'compile_with', return_value=['src/a.c']), \
                mock.patch.object(I, 'bridge_removed', return_value=None), \
                mock.patch.object(F, 'debt_scopes', return_value=({}, {})):
            verdicts = F.trial_file(root, 'src/a.c', [site], None, None, lambda m: None, raw,
                                    stream=lambda r, rel, t=None: streams[None] if t is None else after_stream,
                                    require_raw=require_raw)
        return verdicts[site], raw[site], (root / 'src/a.c').read_text()

    def test_relocation_only_is_kept_with_the_raw_column(self):
        verdict, raw, text = self.run_trial(NAMED)
        self.assertEqual((verdict, raw), ('same_code_relocation_only', 'object_differs'))
        self.assertIn('return saved_word;', text)

    def test_raw_mode_rejects_relocations(self):
        verdict, raw, text = self.run_trial(NAMED, require_raw=True)
        self.assertEqual((verdict, raw), ('object_differs', 'object_differs'))
        self.assertIn('0x800814A8', text)

    def test_code_differs_names_the_instruction_index_only(self):
        verdict, raw, text = self.run_trial(NAMED.replace('lhu', 'lh'))
        self.assertEqual((verdict, raw), ('code_differs:2', 'object_differs'))
        self.assertIn('0x800814A8', text)

if __name__ == '__main__':
    unittest.main()
