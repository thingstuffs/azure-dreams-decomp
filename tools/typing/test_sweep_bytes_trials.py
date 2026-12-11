"""Tests for one-site BYTES trials and their v6 census table."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sweep_bytes_trials as sweep
import tu_identity


class MarkerTests(unittest.TestCase):
    def test_census_keys_and_condition_bounds(self):
        text = ('int f(int x) {\n'
                '    /* BYTES: leading */\n'
                '    if (x) { x++; }\n'
                '    x++; /* BYTES: trailing */\n'
                '    x ++; /* BYTES: same statement */\n'
                '    return x;\n'
                '}\n')
        cond, first, second = sweep.markers('src/example.c', text)
        self.assertEqual((cond.site.routine, cond.site.line, cond.site.statement), ('f', 3, 'if ( x )'))
        self.assertEqual(first.site.key, ('src/example.c', 'x++;', 1))
        self.assertEqual(second.site.key, ('src/example.c', 'x++;', 2))
        self.assertEqual(sweep.debt.analyze('src/example.c', text)['markers'], 3)

    def test_marker_at_end_of_file(self):
        self.assertEqual(list(sweep.markers('src/example.c', '/* BYTES: missing */\n')), [])

    def unwrap(self, text):
        marker, = sweep.markers('src/example.c', text)
        spelling, _ = sweep.derive(marker, text, [])
        return spelling and sweep.trial_text(text, marker, spelling)

    def test_wrapper_refuses_loop_control(self):
        template = 'void f(int x) {\n    /* BYTES: reason */\n    do { %s } while (0);\n}\n'
        self.assertEqual(self.unwrap(template % 'x++;'), 'void f(int x) {\n    x++;\n}\n')
        self.assertIsNone(self.unwrap(template % 'continue;'))

    def test_wrapper_without_declarations_loses_its_braces(self):
        text = ('void f(int x, int *p) {\n'
                '    switch (x) {\n'
                '    case 0:\n'
                '        /* BYTES: reason */\n'
                '        do {\n'
                '            x = 1;\n'
                '            if (x) {\n'
                '                *p = x;\n'
                '            }\n'
                '\n'
                '            p[1] = x;\n'
                '        } while (0);\n'
                '    }\n'
                '}\n')
        self.assertEqual(self.unwrap(text), 'void f(int x, int *p) {\n'
                                            '    switch (x) {\n'
                                            '    case 0:\n'
                                            '        x = 1;\n'
                                            '        if (x) {\n'
                                            '            *p = x;\n'
                                            '        }\n'
                                            '\n'
                                            '        p[1] = x;\n'
                                            '    }\n'
                                            '}\n')

    def test_wrapper_keeps_braces_for_scope_or_single_statement_bodies(self):
        declared = ('void f(int x) {\n    /* BYTES: reason */\n    do {\n'
                    '        %s\n        x += y;\n    } while (0);\n}\n')
        for declaration in ('int y = x;', 'u16 y = x;', 'Record *y = 0;'):
            self.assertEqual(self.unwrap(declared % declaration),
                             'void f(int x) {\n    {\n        %s\n        x += y;\n    }\n}\n' % declaration)
        body = 'void f(int x) {\n    if (x)\n        /* BYTES: reason */\n        do { x++; x--; } while (0);\n}\n'
        self.assertEqual(self.unwrap(body), 'void f(int x) {\n    if (x)\n        { x++; x--; }\n}\n')
        empty = 'void f(void) {\n    /* BYTES: reason */\n    do { } while (0);\n}\n'
        self.assertEqual(self.unwrap(empty), 'void f(void) {\n    { }\n}\n')

    def test_literal_address_and_string_rows_are_withheld(self):
        self.assertFalse(sweep.publishable('label = "example";'))
        self.assertTrue(sweep.publishable('label = get_label();'))


class DeriveTests(unittest.TestCase):
    def derive(self, text):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            file = 'src/example.c'
            path = root / file
            path.parent.mkdir()
            path.write_text(text)
            selected = list(sweep.markers(file, text))
            edits = sweep.typed_edits(root, file, file, None, text, selected)
            self.assertIsNotNone(edits)
            return [sweep.derive(marker, text, edits)[0] for marker in selected]

    def test_exact_read_and_scalar_conversion_context(self):
        self.assertEqual(self.derive('''
unsigned short f(short x, unsigned short *p) {
    unsigned short y = (unsigned short)x; /* BYTES: initialization */
    y = ((unsigned short *)p)[0]; /* BYTES: unnecessary pointer cast */
    if ((short)y > 0) /* BYTES: promotion matters */
        return y;
    return 0;
}
'''), ['unsigned short y = x;', 'y = (p)[0];', None])

    def test_fold_uses_declared_record(self):
        self.assertEqual(self.derive('''
typedef struct R { int first; int second; } R;
int f(R *r) {
    return *(int *)((char *)r + 4); /* BYTES: member */
}
'''), ['return r->second;'])

    def test_packed_read_and_store_use_declared_adjacent_bytes(self):
        read, store, refused = self.derive('''
typedef struct R { unsigned char low; unsigned char high; } R;
typedef struct S { unsigned char low; volatile unsigned char high; } S;
unsigned short f(R *r, S *s, unsigned short value) {
    unsigned short result = *(unsigned short *)&r->low; /* BYTES: packed read */
    *(unsigned short *)&r->low = value; /* BYTES: packed store */
    *(unsigned short *)&s->low = value; /* BYTES: volatile member */
    return result;
}
''')
        self.assertIn('r->low | ((unsigned short)r->high << 8)', read)
        self.assertIn('unsigned short packed_value = value;', store)
        self.assertIn('r->high = packed_value >> 8;', store)
        self.assertIsNone(refused)

    def test_packed_store_spans_bytes_and_an_explicit_reserved_halfword(self):
        store, = self.derive('''
typedef struct R { unsigned char low, high; unsigned short reserved; } R;
void f(R *r, unsigned int value) {
    *(unsigned int *)&r->low = value; /* BYTES: mixed-width members */
}
''')
        self.assertIn('r->low = packed_value;', store)
        self.assertIn('r->high = packed_value >> 8;', store)
        self.assertIn('r->reserved = packed_value >> 16;', store)


class CompareTests(unittest.TestCase):
    def test_only_executable_offsets_get_reported(self):
        before = {None: {'.text': b'\0' * 16}}
        after = {None: {'.text': b'\0' * 7 + b'\1' + b'\0' * 8}}
        self.assertEqual(sweep.instruction_difference(before, after), ('.text', 4))
        self.assertIsNone(sweep.instruction_difference(after, after))

    def test_variant_must_match(self):
        same = dict(source='src/example.c', raw_sha256='r', canonical_assembly_sha256='a',
                    canonical_object_sha256='o', label_normalized_assembly_sha256='l')
        one = dict(same, variant_raw_sha256={'variant': 'before'})
        two = dict(same, variant_raw_sha256={'variant': 'after'})
        self.assertFalse(tu_identity.verdict(one, two, ignore_local_labels=True)[1])


class TrialTests(unittest.TestCase):
    source = 'void f(int x) {\n    /* BYTES: wrapper */\n    do { x++; } while (0);\n}\n'

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.file = 'src/example.c'
        self.path = self.root / self.file
        self.path.parent.mkdir()
        self.path.write_text(self.source)
        self.path.chmod(0o644)
        self.saved = self.root / 'trial.patch'
        self.sites = [m.site for m in sweep.markers(self.file, self.source)]
        subprocess.run(['git', 'init', '-q'], cwd=self.root, check=True)

    def run_trial(self, apply, matched, known=None):
        def capture(root, file, recipe):
            text = (root / file).read_text()
            a = 'same' if matched or 'while (0)' in text else 'different'
            hashes = dict(source=file, raw_sha256=a, canonical_assembly_sha256=a, canonical_object_sha256=a)
            return hashes, {None: {'.text': a.encode()}}
        with patch.object(sweep, 'capture_tu', side_effect=capture):
            return sweep.trial_file(self.root, self.file, self.sites, known or {}, [self.file],
                                    {self.file: {}}, self.saved, apply)

    def test_dry_run_reverses_and_apply_keeps(self):
        before = self.path.stat()
        self.assertEqual(self.run_trial(False, True)[0][1], 'would_drop')
        self.assertEqual(self.path.read_text(), self.source)
        self.assertEqual(self.path.stat().st_mtime_ns, before.st_mtime_ns)
        self.assertEqual(self.run_trial(True, True)[0][1], 'dropped')
        self.assertEqual(self.path.read_text(), 'void f(int x) {\n    x++;\n}\n')
        self.assertEqual(self.path.stat().st_mode & 0o777, 0o644)
        self.assertEqual(self.run_trial(True, True)[0][1], 'absent')

    def test_different_trial_appends_census_row_once(self):
        _, result, _, ledger = self.run_trial(True, False)[0]
        self.assertEqual(result, 'upheld')
        self.assertEqual(self.path.read_text(), self.source)
        self.assertIn(' .text+0x0', ledger[2])
        table, known = self.root / 'trials.tsv', {}
        sweep.append_trials(table, [ledger], known)
        sweep.append_trials(table, [ledger], known)
        row, = sweep.read_rows(table)
        self.assertEqual(sweep.from_row(row).key, self.sites[0].key)
        self.assertEqual(row['unit_result'], 'upheld')
        self.assertEqual(self.run_trial(True, False, known)[0][1], 'tried')

    def test_identical_duplicate_suffix_is_removed_in_one_pass(self):
        self.source = ('void f(int x) {\n'
                       '    /* BYTES: first */\n    do { x++; } while (0);\n'
                       '    /* BYTES: second */\n    do { x++; } while (0);\n'
                       '}\n')
        self.path.write_text(self.source)
        self.sites = [m.site for m in sweep.markers(self.file, self.source)]
        self.assertEqual([r[1] for r in self.run_trial(True, True)], ['dropped', 'dropped'])
        self.assertEqual(list(sweep.markers(self.file, self.path.read_text())), [])

    def test_reversal_runs_when_trial_raises(self):
        after = self.source.replace('x++', 'x--')
        with self.assertRaises(KeyboardInterrupt):
            with sweep.staged_edit(self.root, self.file, self.source, after, self.saved):
                self.assertEqual(self.path.read_text(), after)
                raise KeyboardInterrupt
        self.assertEqual(self.path.read_text(), self.source)


class BuildGraphTests(unittest.TestCase):
    def test_missing_build_graph_is_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaisesRegex(SystemExit, 'missing build graph'):
                sweep.require_build_graph(Path(tmp))
            with patch.object(sweep.compiler, 'production_recipes', return_value={}):
                sweep.require_build_graph(Path(tmp))


if __name__ == '__main__':
    unittest.main()
