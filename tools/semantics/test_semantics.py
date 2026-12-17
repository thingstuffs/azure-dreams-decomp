"""Report-only semantic lints: the clang pass, the out-parameter sequencing scan, the frame-relative pointer lint
and the plain-char differential.

    python3 -m unittest tools.semantics.test_semantics
"""
from pathlib import Path
import argparse
import io
import shutil
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import sem_common as common  # noqa: E402
import clang_pass  # noqa: E402
import char_diff  # noqa: E402
import frame_ptr  # noqa: E402
import seq_scan  # noqa: E402


def clang_m32():
    if not shutil.which('clang'):
        return False
    probe = subprocess.run(['clang', '-m32', '-fsyntax-only', '-x', 'c', '-'], input='int x;\n',
                           capture_output=True, text=True)
    return probe.returncode == 0


def toks(text):
    return common.tokens(text)


class TreeCase(unittest.TestCase):
    def tree(self, files):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        for rel, text in files.items():
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / rel).write_text(text)
        return root


class CommonTests(TreeCase):
    def test_functions_include_knr_and_struct_returns(self):
        text = common.blank('int f(void);\ns32 g(x, y)\nu16 x;\nu16 y;\n{\n  return x;\n}\n'
                            'struct S *h(int a) { return 0; }\nstruct T { int a; };\n'
                            'static int table[2] = { 1, 2 };\n')
        self.assertEqual([f[0] for f in common.functions(text)], ['g', 'h'])

    def test_comments_and_strings_are_blanked_in_place(self):
        raw = 'int a; /* f(&x) */\nchar *s = "x = 1;";\n'
        text = common.blank(raw)
        self.assertEqual(len(text), len(raw))
        self.assertNotIn('f(&x)', text)
        self.assertNotIn('x = 1', text)

    def test_function_at(self):
        root = self.tree({'src/a.c': 'int a(void)\n{\n  return 1;\n}\nint b;\n'})
        sources = common.Sources(root)
        self.assertEqual(sources.function_at('src/a.c', 3), 'a')
        self.assertEqual(sources.function_at('src/a.c', 5), '<global>')

    def test_baseline_counts_sites_per_key_and_ignores_lines(self):
        key = ('file', 'function', 'message')
        rows = [dict(file='src/a.c', function='a', message='m', line=3)]
        baseline = common.baseline_rows(rows, key)
        self.assertEqual(baseline[0]['sites'], 1)
        moved = [dict(rows[0], line=30)]
        self.assertEqual(common.new_sites(moved, baseline, key)[1], {})
        more = moved + [dict(rows[0], line=40)]
        self.assertEqual(common.new_sites(more, baseline, key)[1], {('src/a.c', 'a', 'm'): (1, 2)})
        other = [dict(rows[0], function='b')]
        self.assertEqual(common.new_sites(other, baseline, key)[1], {('src/a.c', 'b', 'm'): (0, 1)})

    def test_finish_writes_then_checks(self):
        root = self.tree({})
        args = argparse.Namespace(baseline=root / 'b.tsv', write_baseline=True, check=False)
        key = ('file', 'function')
        rows = [dict(file='src/a.c', function='a', line=1)]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(common.finish(args, 'x', rows, key), 0)
            args.write_baseline, args.check = False, True
            self.assertEqual(common.finish(args, 'x', rows, key), 0)
            self.assertEqual(common.finish(args, 'x', [], key), 0)
            self.assertEqual(common.finish(args, 'x', rows + [dict(file='src/b.c', function='b', line=1)], key), 1)
        self.assertTrue((root / 'b.tsv').read_text().startswith('# x baseline'))


class SeqScanTests(TreeCase):
    def verdicts(self, expression):
        return [(s[1], s[2], s[5]) for s in seq_scan.scan_expression(toks(expression))]

    def test_sibling_argument_read_is_open(self):
        self.assertEqual(self.verdicts('create(select(src, &info), info)'), [('info', 'info', 'open')])
        self.assertEqual(self.verdicts('set(row, select(e, &scratch.style), scratch.style, 0x58)'),
                         [('scratch.style', 'scratch.style', 'open')])

    def test_cast_out_parameter_and_part_reads_are_open(self):
        self.assertEqual(self.verdicts('g(f((u8 *)&x), x.a)'), [('x', 'x.a', 'open')])
        self.assertEqual(self.verdicts('y = f(&x) + x'), [('x', 'x', 'open')])
        self.assertEqual(self.verdicts('x += f(&x)'), [('x', 'x', 'open')])

    def test_sequence_points_and_assignment_targets(self):
        for expression in ('f(&flags) != 0 && !(flags & 0x8820)', '(f(&x) << 16) == 0 || (x & 4)',
                           'c ? f(&x) : x', 'f(&x) ? x : 0', '(f(&x), x)', 'x = f(&x)', 'x.a = f(&x)'):
            self.assertTrue(all(v == 'sequenced' for _, _, v in self.verdicts(expression)), expression)
            self.assertTrue(self.verdicts(expression), expression)

    def test_unrelated_reads_and_nested_sequence_points(self):
        self.assertEqual(self.verdicts('g(f(&x), y)'), [])
        self.assertEqual(self.verdicts('g(f(&x), &x)'), [])
        self.assertEqual(self.verdicts('g(f(&x), (a && x))'), [('x', 'x', 'open')])
        self.assertEqual(self.verdicts('g(f(&x) && y, x)'), [('x', 'x', 'open')])
        self.assertEqual(self.verdicts('g(c ? f(&x) : 0, x)'), [('x', 'x', 'open')])
        self.assertEqual(self.verdicts('g(f(&x) && x, y)'), [('x', 'x', 'sequenced')])

    def test_scan_file_splits_statements_and_control_heads(self):
        root = self.tree({'src/a.c': (
            'void a(void)\n{\n    s32 info;\n'
            '    if (get(&info) != 0 && info) {\n        use(info);\n    }\n'
            '    for (i = 0; i < get(&info); i++) n = info;\n'
            '    label(select(&info), info);\n}\n')})
        rows = seq_scan.scan_file('src/a.c', common.Sources(root))
        self.assertEqual([(r['line'], r['verdict']) for r in rows], [(4, 'sequenced'), (8, 'open')])
        self.assertEqual(rows[1]['function'], 'a')
        self.assertEqual(rows[1]['callee'], 'select')


class FramePtrTests(TreeCase):
    def found(self, expression):
        return [(c[3], c[4][-1] if c[4] else None, c[5], c[6]) for c in frame_ptr.candidates(toks(expression))]

    def test_audit_spellings(self):
        self.assertEqual(self.found('p = (u8 *)&alias - 0x24;'), [('alias', 'u8 *', -0x24, [])])
        self.assertEqual(self.found('o = (s32)(unsigned long)(((u8 *)(&g_game_work)) - 0x3160);'),
                         [('g_game_work', 'u8 *', -0x3160, [])])
        self.assertEqual(self.found('f = (u8 *)((unsigned long)&params - 0x3C);'), [('params', 'unsigned long', -0x3C, [])])
        self.assertEqual(self.found('if (((u8 *)&object)[-4] == 0) x();'), [('object', 'u8 *', -4, [])])
        self.assertEqual(self.found('c = (u16 *)&frame + 1;'), [('frame', 'u16 *', 1, [])])
        self.assertEqual(self.found('s = (u8 *) &merged + primary - 0x28;'), [('merged', 'u8 *', -0x28, ['+primary'])])
        self.assertEqual(self.found('v = *((u8 *)&record->unk_10 + 3);'), [('record->unk_10', 'u8 *', 3, [])])
        self.assertEqual(self.found('p = (s16 *)&offsets + direction * 2;'), [('offsets', 's16 *', 0, ['+direction * 2'])])
        self.assertEqual(self.found('entry = &D_800E0000 + 0x3648;'), [('D_800E0000', None, 0x3648, [])])
        self.assertEqual(self.found('(&flag)[0] = 1;'), [('flag', None, 0, [])])

    def test_array_decay_candidates(self):
        self.assertEqual(self.found('run((u32 *)offsets - 2, 1);'), [('offsets', 'u32 *', -2, [])])
        self.assertEqual(self.found('x = ((u8 *)source)[-4];'), [('source', 'u8 *', -4, [])])
        self.assertEqual(self.found('x = (u32)frames - 8;'), [('frames', 'u32', -8, [])])
        self.assertEqual(self.found('x = (u8 *)f(a) + 4;'), [])
        self.assertEqual(self.found('x = (u8 *)p[3] + 4;'), [])
        self.assertEqual(self.found('x = (s32)value + 4;'), [('value', 's32', 4, [])])   # the probe decides

    def test_value_arithmetic_and_variable_indexing_are_not_sites(self):
        self.assertEqual(self.found('return (*(s32 *)&tile.source - 0xC) & 0x7FFFFFFF;'), [])
        self.assertEqual(self.found('d = (u16)(*(s16 *)&state->z) - 1;'), [])
        self.assertEqual(self.found('p = &array[3] + 1;'), [])
        self.assertEqual(self.found('n = *&menu->ticks - 1;'), [])
        self.assertEqual(self.found('d = RotTransPers(&v, &s, &p, &flag) - 8;'), [])
        self.assertEqual(self.found('n = a & b - 1;'), [])

    def test_kinds_and_verdicts(self):
        root = self.tree({'src/a.c': (
            'extern int g;\nvoid a(struct R *r, s16 param)\n{\n    struct S local;\n    static int kept;\n'
            '    p = (u8 *)&local - 0x28;\n    p = (u8 *)&g + 2;\n    p = (u8 *)&r->field + 1;\n'
            '    p = (u8 *)&kept - 4;\n    p = (u8 *)&local.inner + 4;\n    p = (u8 *)&param + 1;\n}\n')})
        rows = frame_ptr.scan_file('src/a.c', common.Sources(root))
        self.assertEqual([r['kind'] for r in rows], ['local', 'global', 'member', 'global', 'local-part', 'local'])
        sizes = [2, 4, 4, 4, 4, 2]
        verdicts = []
        for row, size in zip(rows, sizes):
            row['size'] = size
            verdicts.append(frame_ptr.classify(row)['verdict'])
        self.assertEqual(verdicts, ['outside', 'inside', 'inside', 'outside', 'outside', 'inside'])
        row = dict(rows[0], variable='+idx', size=64)
        self.assertEqual(frame_ptr.classify(row)['verdict'], 'unknown')
        row = dict(rows[1], size='')
        self.assertEqual(frame_ptr.classify(row)['verdict'], 'unknown')

    @unittest.skipUnless(clang_m32(), 'clang -m32 not available')
    def test_probe_measures_object_and_pointee_sizes(self):
        root = self.tree({'src/inc.h': 'typedef struct { short a[3]; } Pair;\n',
                          'src/a.c': ('#include "inc.h"\nint g;\nshort table[5];\nint *gp = (int *)((char *)&g + 8);\n'
                                      'void a(void)\n{\n    Pair local;\n    char *p;\n'
                                      '    p = (char *)&local - 0x28;\n    p = (char *)((Pair *)&g + 1);\n'
                                      '    p = (char *)(&local + 1);\n    p = (char *)table - 2;\n'
                                      '    p = (char *)p - 2;\n    p = (char *)a - 2;\n}\n')})
        rows = frame_ptr.scan_file('src/a.c', common.Sources(root))
        frame_ptr.probe_sizes(rows, root, [], 'clang', {'src/a.c'}, 2)
        rows = [frame_ptr.classify(r) for r in frame_ptr.arrays_only(rows)]
        self.assertEqual([(r['function'], r['size'], r['offset'], r['verdict']) for r in rows],
                         [('<global>', 4, 8, 'outside'), ('a', 6, -0x28, 'outside'), ('a', 4, 6, 'outside'),
                          ('a', 6, 6, 'outside'), ('a', 10, -2, 'outside')])


class ClangPassTests(TreeCase):
    def test_findings_keep_subgroup_tags_and_drop_covered_classes(self):
        root = self.tree({'src/a.c': 'int a(int f)\n{\n    return (f | 4) != 0;\n}\n'})
        log = (f'{root}/src/a.c:3:20: warning: bitwise comparison always evaluates to true '
               '[-Wtautological-bitwise-compare]\n'
               'src/a.c:3:5: warning: incompatible pointer types [-Wincompatible-pointer-types]\n'
               '/usr/include/x.h:1:1: warning: something [-Wcomma]\n')
        rows, counts, failures = clang_pass.findings([('src/a.c', 0, log), ('src/b.c', 1, 'src/b.c:1:1: error: bad\n')],
                                                     root, common.Sources(root))
        self.assertEqual([(r['class'], r['file'], r['function']) for r in rows],
                         [('-Wtautological-bitwise-compare', 'src/a.c', 'a')])
        self.assertEqual(counts['-Wincompatible-pointer-types'], 1)
        self.assertEqual(failures, [dict(tu='src/b.c', first_error='src/b.c:1: bad')])

    @unittest.skipUnless(clang_m32(), 'clang -m32 not available')
    def test_clang_reports_a_tautological_bitwise_compare(self):
        root = self.tree({'src/a.c': 'int a(int f)\n{\n    return (f | 4) != 0;\n}\n'})
        result = subprocess.run(['clang', '-m32', '-fsyntax-only', *clang_pass.WARNINGS, 'src/a.c'], cwd=root,
                                capture_output=True, text=True, env=common.ENVIRONMENT)
        rows = clang_pass.findings([('src/a.c', result.returncode, result.stderr)], root, common.Sources(root))[0]
        self.assertEqual([(r['class'], r['line'], r['function']) for r in rows],
                         [('-Wtautological-bitwise-compare', 3, 'a')])


class CharDiffTests(TreeCase):
    def test_function_hashes_and_differing(self):
        signed = char_diff.function_hashes('f:\n movsbl %al, %eax\n.Ltmp:\n ret\ng:\n ret\n')
        unsigned = char_diff.function_hashes('f:\n movzbl %al, %eax\n.Ltmp:\n ret\ng:\n ret\n')
        self.assertEqual(char_diff.differing(signed, unsigned), ['f'])

    @unittest.skipUnless(clang_m32(), 'clang -m32 not available')
    def test_plain_char_differs_and_explicit_signedness_does_not(self):
        root = self.tree({'src/a.c': ('typedef signed char s8;\nint plain(char c) { return c < 0; }\n'
                                      'int fixed(s8 c) { return c < 0; }\n')})
        hashes = []
        for mode in char_diff.MODES:
            out = subprocess.run(['clang', '-m32', '-O1', '-w', mode, '-S', '-o', '-', 'src/a.c'], cwd=root,
                                 capture_output=True, text=True, check=True).stdout
            hashes.append(char_diff.function_hashes(out))
        self.assertEqual(char_diff.differing(*hashes), ['plain'])


if __name__ == '__main__':
    unittest.main()
