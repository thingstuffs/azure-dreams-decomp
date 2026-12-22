"""--reloc-only (owner ruling O4): a TU whose objects differ only in relocation symbols/addends is reloc_only, one
whose head only adds relocations is reloc_added; both are reported apart from identical, never accepted by the tool
alone (exit 3), and nothing else is."""
import contextlib
import gzip
import io
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tools/typing')]
import layout_compile_identity as L  # noqa: E402
import tu_identity as T  # noqa: E402

AS = shutil.which('mipsel-linux-gnu-as')

BODY = '''
lui $a0, %hi(SYM)
addiu $a0, $a0, %lo(SYM)
jal CALLEE
nop
jr $ra
nop
'''


def assemble(text, data='.word SYM\n', fn='f'):
    """A tiny object: one function and one data word, as the production assembler writes it (REL, in-place addends)."""
    with tempfile.TemporaryDirectory() as td:
        src, out = Path(td) / 'x.s', Path(td) / 'x.o'
        src.write_text('.set noreorder\n.text\n.globl %s\n.ent %s\n%s:\n%s\n.end %s\n.data\n%s'
                       % (fn, fn, fn, text, fn, data))
        subprocess.run([AS, '-EL', '-march=r3000', '-o', str(out), str(src)], check=True, capture_output=True)
        return out.read_bytes()


def obj(sym='a', callee='g', extra='', fn='f', data_sym=None):
    return assemble(BODY.replace('SYM', sym).replace('CALLEE', callee) + extra,
                    '.word %s\n' % (data_sym or sym.split('+')[0]), fn)


def patch_reloc_type(data, section_name, index, new_type):
    """The object with relocation `index` of `.rel<section_name>` given another type (bytes elsewhere unchanged)."""
    data = bytearray(data)
    shoff = struct.unpack_from('<I', data, 32)[0]
    count, shstrndx = struct.unpack_from('<HH', data, 48)
    heads = [struct.unpack_from('<10I', data, shoff + 40 * n) for n in range(count)]
    shstr = bytes(data[heads[shstrndx][4]:heads[shstrndx][4] + heads[shstrndx][5]])
    for h in heads:
        name = shstr[h[0]:shstr.index(b'\0', h[0])].decode()
        if name == '.rel' + section_name:
            at = h[4] + 8 * index + 4
            info = struct.unpack_from('<I', data, at)[0]
            struct.pack_into('<I', data, at, (info & ~0xFF) | new_type)
            return bytes(data)
    raise AssertionError('no .rel' + section_name)


def capture_record(raw, source='src/x.c', objects=False):
    rec = {'source': source, 'raw_sha256': L.digest(raw), 'canonical_assembly_sha256': 'asm-' + L.digest(raw),
           'canonical_object_sha256': 'obj-' + L.digest(raw), 'label_normalized_assembly_sha256': 'n-' + L.digest(raw),
           'reloc_masked_sha256': L.relocation_masked_sha256(raw)}
    if objects:
        rec['objects'] = {'primary': raw}
    return rec


def classify(a, b):
    rec, ok = T.verdict(capture_record(a), capture_record(b), reloc_only=True,
                        objects=({'primary': a}, {'primary': b}))
    return ('identical' if ok else 'reloc_only' if rec.get('reloc_only') else
            'reloc_added' if rec.get('reloc_added') else 'changed')


LITERAL = 'lui $a0, 0x800e\naddiu $a0, $a0, 0x10\nlw $v0, 0($a0)\njr $ra\nnop'
NAMED = 'lui $a0, %hi(table_page)\naddiu $a0, $a0, %lo(table_page)\nlw $v0, 0($a0)\njr $ra\nnop'


@unittest.skipUnless(AS, 'mipsel-linux-gnu-as not installed')
class ObjectClassTests(unittest.TestCase):
    def test_identical(self):
        self.assertEqual(classify(obj(), obj()), 'identical')

    def test_symbol_renamed_at_the_same_offset_is_reloc_only(self):
        a, b = obj('a', 'g'), obj('b', 'g')
        self.assertNotEqual(a, b)
        self.assertEqual(classify(a, b), 'reloc_only')
        self.assertEqual(classify(obj('a', 'g'), obj('a', 'h')), 'reloc_only')      # the jal target

    def test_addend_in_the_relocated_field_is_reloc_only(self):
        a, b = obj('a+4'), obj('b', data_sym='b')
        self.assertEqual(classify(a, b), 'reloc_only')
        d = T.relocation_difference(L.relocation_rows(a), L.relocation_rows(b))
        self.assertEqual(d['kind'], 'symbols')
        self.assertIn('a field=0x4', [r['before'] for r in d['rows'] if r['type'] == 6][0])

    def test_text_byte_outside_a_relocated_field_is_changed(self):
        a = obj()
        b = assemble(BODY.replace('SYM', 'b').replace('CALLEE', 'g').replace('addiu $a0, $a0', 'addiu $a1, $a0'),
                     '.word b\n')                     # register bits inside a relocated word, symbol renamed too
        self.assertEqual(classify(a, b), 'changed')
        self.assertEqual(classify(obj(extra='addiu $v0, $zero, 1'), obj(extra='addiu $v0, $zero, 2')), 'changed')

    def test_offset_moved_is_changed(self):
        a = obj('a')
        b = assemble('nop\n' + BODY.replace('SYM', 'b').replace('CALLEE', 'g'), '.word b\n')
        self.assertEqual(classify(a, b), 'changed')
        d = T.relocation_difference(L.relocation_rows(a), L.relocation_rows(b))
        self.assertEqual(d['kind'], 'sites')

    def test_literal_address_named_is_reloc_added(self):
        # (u8 *)0x800E0010 -> &table_page: the immediates become a HI16/LO16 pair, the data word an R_MIPS_32
        a = assemble(LITERAL, '.word 0x800E0010\n')
        b = assemble(NAMED, '.word table_page\n')
        self.assertEqual(classify(a, b), 'reloc_added')
        d = T.relocation_difference(L.relocation_rows(a), L.relocation_rows(b))
        self.assertEqual((d['kind'], d['counts']), ('sites', [3, 0, 0]))
        ok, rows = L.relocation_added(a, b)
        self.assertTrue(ok)
        self.assertEqual([(r['section'], r['offset'], r['type'], r['symbol'], r['old_field'], r.get('added'))
                          for r in rows],
                         [('.text', '0x0', 'R_MIPS_HI16', 'table_page', '0x800E', True),
                          ('.text', '0x4', 'R_MIPS_LO16', 'table_page', '0x10', True),
                          ('.data', '0x0', 'R_MIPS_32', 'table_page', '0x800E0010', True)])
        self.assertEqual(classify(b, a), 'changed')                       # the reverse REMOVES relocations

    def test_added_relocation_with_other_text_changed_is_changed(self):
        a = assemble(LITERAL, '.word 0\n')
        b = assemble(NAMED.replace('lw $v0, 0($a0)', 'lw $v0, 4($a0)'), '.word 0\n')
        self.assertEqual(classify(a, b), 'changed')
        self.assertIn('bytes differ outside relocated fields: .text+0x8', L.relocation_added(a, b)[1])
        c = assemble(NAMED.replace('addiu $a0, $a0', 'addiu $a1, $a0'), '.word 0\n')   # a register in the new site
        self.assertEqual(classify(a, c), 'changed')

    def test_removed_relocation_is_changed(self):
        a = obj('a')
        b = assemble(BODY.replace('SYM', 'a').replace('jal CALLEE', 'jal 0'), '.word a\n')
        self.assertEqual(classify(a, b), 'changed')
        self.assertIn('relocation removed or retyped', L.relocation_added(a, b)[1])

    def test_added_hi16_needs_its_lo16(self):
        a = assemble(LITERAL, '.word 0\n')
        b = assemble(NAMED.replace('%lo(table_page)', '0x10'), '.word 0\n')
        self.assertEqual(classify(a, b), 'changed')
        self.assertIn('without its R_MIPS_LO16', L.relocation_added(a, b)[1])
        c = assemble(NAMED.replace('%hi(table_page)', '0x800e'), '.word 0\n')
        self.assertIn('without an R_MIPS_HI16', L.relocation_added(a, c)[1])

    def test_added_relocation_outside_text_or_data_is_changed(self):
        a = assemble(NAMED, '.word 0\n.section .note.x,""\n.word 0\n')
        b = assemble(NAMED, '.word 0\n.section .note.x,""\n.word table_page\n')       # a non-allocated section
        self.assertEqual(classify(a, b), 'changed')
        self.assertIn('outside text or data: .note.x+0x0', L.relocation_added(a, b)[1])

    def test_pairs_as_gas_orders_them(self):
        # a jal between the lui and its %lo use; one %hi feeding two %lo uses; two %hi sharing one %lo
        shapes = [('lui $a0, 0x800e\njal g\nnop\naddiu $a0, $a0, 0x10\njr $ra\nnop',
                   'lui $a0, %hi(table_page)\njal g\nnop\naddiu $a0, $a0, %lo(table_page)\njr $ra\nnop'),
                  ('lui $a0, 0x800e\nlw $v0, 0x10($a0)\nlw $v1, 0x14($a0)\njr $ra\nnop',
                   'lui $a0, %hi(table_page)\nlw $v0, %lo(table_page)($a0)\nlw $v1, %lo(table_page+4)($a0)\n'
                   'jr $ra\nnop'),
                  ('lui $a0, 0x800e\nbeqz $a1, 1f\nnop\nlui $a0, 0x800e\n1:\naddiu $a0, $a0, 0x10\njr $ra\nnop',
                   'lui $a0, %hi(table_page)\nbeqz $a1, 1f\nnop\nlui $a0, %hi(table_page)\n1:\n'
                   'addiu $a0, $a0, %lo(table_page)\njr $ra\nnop')]
        for a, b in shapes:
            self.assertEqual(classify(assemble(a, '.word 0\n'), assemble(b, '.word 0\n')), 'reloc_added', b)

    def test_reloc_only_is_not_reloc_added(self):
        ok, why = L.relocation_added(obj('a'), obj('b'))
        self.assertEqual((ok, why), (False, 'no relocation added'))

    def test_relocation_type_changed_at_the_same_offset_is_changed(self):
        a = obj()
        b = patch_reloc_type(obj('b'), '.text', 1, 7)       # the %lo site as GPREL16: same masked bits, other type
        self.assertEqual(classify(a, b), 'changed')

    def test_unknown_relocation_type_has_no_view(self):
        b = patch_reloc_type(obj('b'), '.text', 1, 9)
        self.assertIsNone(L.relocation_masked_sha256(b))
        self.assertIsNone(L.relocation_rows(b))
        self.assertEqual(classify(obj(), b), 'changed')
        self.assertIn('no relocation view', L.relocation_added(obj(), b)[1])
        self.assertEqual(T.relocation_difference(L.relocation_rows(obj()), None)['kind'], 'no_view')

    def test_defined_symbol_renamed_is_changed(self):
        self.assertEqual(classify(obj(fn='f'), obj(fn='f2')), 'changed')

    def test_not_an_object(self):
        self.assertIsNone(L.relocation_masked_sha256(b'nope'))


def record(raw='r', masked='m', **kw):
    return dict({'source': 'src/x.c', 'raw_sha256': raw, 'canonical_assembly_sha256': 'a' + raw,
                 'canonical_object_sha256': 'o' + raw, 'label_normalized_assembly_sha256': 'n' + raw,
                 'reloc_masked_sha256': masked}, **kw)


class VerdictTests(unittest.TestCase):
    def test_default_behaviour_is_unchanged(self):
        rec, ok = T.verdict(record(), record(raw='r2'))
        self.assertFalse(ok)
        self.assertNotIn('reloc_only', rec)
        self.assertTrue(T.verdict(record(), record())[1])

    def test_reloc_only_is_flagged_and_never_accepted(self):
        rec, ok = T.verdict(record(), record(raw='r2'), reloc_only=True)
        self.assertFalse(ok)
        self.assertTrue(rec['reloc_only'])

    def test_masked_difference_is_changed(self):
        rec, ok = T.verdict(record(), record(raw='r2', masked='m2'), reloc_only=True)
        self.assertFalse(ok or rec.get('reloc_only'))
        self.assertFalse(rec['reloc_view_equal'])

    def test_no_view_is_changed(self):
        rec, _ = T.verdict(record(masked=None), record(raw='r2', masked=None), reloc_only=True)
        self.assertNotIn('reloc_only', rec)

    def test_old_receipt_is_refused(self):
        before = record()
        del before['reloc_masked_sha256']
        rec, ok = T.verdict(before, record(raw='r2'), reloc_only=True)
        self.assertFalse(ok)
        self.assertIn('retake the snapshot', rec['error'])

    def test_every_production_compile_must_be_reloc_only(self):
        v = {'variant_raw_sha256': {'a': 'x', 'b': 'y'}}
        before = record(variant_reloc_masked_sha256={'a': 'm', 'b': 'n'}, **v)
        same = record(raw='r2', variant_reloc_masked_sha256={'a': 'm', 'b': 'n'}, **v)
        other = record(raw='r2', variant_reloc_masked_sha256={'a': 'm', 'b': 'n2'}, **v)
        missing = record(raw='r2', **v)
        self.assertTrue(T.verdict(before, same, reloc_only=True)[0].get('reloc_only'))
        self.assertFalse(T.verdict(before, other, reloc_only=True)[0].get('reloc_only'))
        self.assertFalse(T.verdict(before, missing, reloc_only=True)[0].get('reloc_only'))


class CompareSummaryTests(unittest.TestCase):
    """compare end to end with the capture stubbed: summary keys, exit status, --reloc-diff output."""

    def run_compare(self, before, after, *flags, base_objects=None):
        with tempfile.TemporaryDirectory() as td:
            receipt = Path(td) / 'r.jsonl'
            receipt.write_text(''.join(json.dumps(r) + '\n' for r in before))
            if base_objects is not None:
                with gzip.open(T._objects_sidecar(receipt), 'wt') as fh:
                    json.dump({k: T._encode_objects(v) for k, v in base_objects.items()}, fh)
            results = Path(td) / 'out.jsonl'
            out, err = io.StringIO(), io.StringIO()
            with mock.patch.object(L, 'recipes', return_value=({r['source']: {} for r in before}, {})), \
                    mock.patch.object(T, 'capture', return_value=[dict(a) for a in after]), \
                    contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                code = T.main(['compare', '--root', td, '--receipt', str(receipt), '--proof', 'tu',
                               '--results', str(results), *flags])
            rows = [json.loads(l) for l in results.read_text().splitlines()]
            return code, json.loads(out.getvalue()), rows, err.getvalue()

    def test_without_the_flag_nothing_changes(self):
        code, summary, _, _ = self.run_compare([record(source='a.c')], [record(raw='r2', source='a.c')])
        self.assertEqual(code, 1)
        self.assertEqual(sorted(summary), ['build_graph', 'changed_or_error', 'identical', 'label_only', 'tus'])
        self.assertEqual(summary['changed_or_error'], ['a.c'])

    def test_reloc_only_alone_exits_3_and_is_not_identical(self):
        code, summary, rows, _ = self.run_compare(
            [record(source='a.c'), record(source='b.c')], [record(source='a.c'), record(raw='r2', source='b.c')],
            '--reloc-only', base_objects={})
        self.assertEqual(code, 3)
        self.assertEqual((summary['identical'], summary['reloc_only'], summary['reloc_added'],
                          summary['changed_or_error']), (1, ['b.c'], [], []))
        self.assertIn('rcheck', summary['reloc_acceptance'])
        self.assertTrue(rows[1]['reloc_only'])

    def test_any_real_change_still_exits_1(self):
        code, summary, _, _ = self.run_compare(
            [record(source='a.c'), record(source='b.c')],
            [record(raw='r2', masked='m2', source='a.c'), record(raw='r2', source='b.c')], '--reloc-only',
            base_objects={})
        self.assertEqual(code, 1)
        self.assertEqual((summary['changed_or_error'], summary['reloc_only']), (['a.c'], ['b.c']))
        self.assertNotIn('reloc_acceptance', summary)

    def test_reloc_only_needs_its_snapshot(self):
        with self.assertRaises(SystemExit):
            self.run_compare([record(source='b.c')], [record(raw='r2', source='b.c')], '--reloc-only')


@unittest.skipUnless(AS, 'mipsel-linux-gnu-as not installed')
class CompareObjectTests(CompareSummaryTests.__base__):
    """compare with real objects: reloc_added and reloc_only side by side, and --reloc-diff."""
    run_compare = CompareSummaryTests.run_compare

    def setUp(self):
        self.lit = assemble(LITERAL, '.word 0x800E0010\n')
        self.named = assemble(NAMED, '.word table_page\n')
        self.ren_a, self.ren_b = obj('a'), obj('b')

    def test_reloc_added_and_reloc_only_exit_3(self):
        code, summary, rows, err = self.run_compare(
            [capture_record(self.lit, 'lit.c'), capture_record(self.ren_a, 'ren.c')],
            [capture_record(self.named, 'lit.c', True), capture_record(self.ren_b, 'ren.c', True)],
            '--reloc-diff', base_objects={'lit.c': {'primary': self.lit}, 'ren.c': {'primary': self.ren_a}})
        self.assertEqual(code, 3)
        self.assertEqual((summary['identical'], summary['reloc_added'], summary['reloc_added_count'],
                          summary['reloc_only'], summary['changed_or_error']), (0, ['lit.c'], 1, ['ren.c'], []))
        lit = rows[0]['reloc_diff']
        self.assertEqual((lit['kind'], lit['count']), ('added', 3))
        self.assertEqual((lit['rows'][0]['symbol'], lit['rows'][0]['old_field']), ('table_page', '0x800E'))
        self.assertEqual(rows[1]['reloc_diff']['kind'], 'symbols')
        self.assertIn('reloc_added lit.c: .text+0x0 R_MIPS_HI16 table_page (field was 0x800E, now 0x0) added', err)
        self.assertIn('reloc_only ren.c: .text+0x0 a field=0x0 -> b field=0x0', err)
        self.assertNotIn('objects', rows[0])

    def test_removed_relocation_exits_1_with_the_reason(self):
        code, summary, rows, _ = self.run_compare(
            [capture_record(self.named, 'x.c')], [capture_record(self.lit, 'x.c', True)],
            '--reloc-diff', base_objects={'x.c': {'primary': self.named}})
        self.assertEqual((code, summary['changed_or_error'], summary['reloc_added']), (1, ['x.c'], []))
        self.assertEqual(rows[0]['reloc_diff']['kind'], 'sites')
        self.assertIn('relocation removed', rows[0]['reloc_diff']['reloc_added_refused'])


@unittest.skipUnless(AS, 'mipsel-linux-gnu-as not installed')
class CaptureOneKeys(unittest.TestCase):
    """capture_one with the compile stubbed: the default record is unchanged; the flags add only their keys."""

    @staticmethod
    def command(args, **kw):            # gcc -S writes its -o file; ccproc returns the stream
        args = list(map(str, args))
        if '-o' in args:
            Path(args[args.index('-o') + 1]).write_bytes(b'\t.text\n')
        return b'\t.text\n'

    def capture(self, **kw):
        objects = [obj('a'), obj('b')]
        compiles = [dict(id='r1', ids=['r1'], cell='c1', flags=['-O2'], asflags=[], evidence={}),
                    dict(id='r2', ids=['r2'], cell='c2', flags=['-O2'], asflags=[], evidence={})]
        made = []

        def reassemble(root, stream, directory, container, asflags=(), evidence=None):
            data = objects[min(len(made), 1)]
            made.append(directory)
            (directory / 'canonical.o').write_bytes(data)
            return L.digest(data)
        with tempfile.TemporaryDirectory() as td:
            (Path(td) / 'src').mkdir()
            (Path(td) / 'src/x.c').write_text('int x;\n')
            with mock.patch.object(L, 'production_compiles', return_value=compiles), \
                    mock.patch.object(L, 'command', side_effect=self.command), \
                    mock.patch.object(L, 'reassemble', side_effect=reassemble):
                return L.capture_one(td, 'src/x.c', {'container': 'main', 'kind': 'module'}, **kw)

    def test_default_keys_unchanged(self):
        self.assertEqual(sorted(self.capture()),
                         ['canonical_assembly_sha256', 'canonical_object_sha256', 'kind',
                          'label_normalized_assembly_sha256', 'raw_sha256', 'recipe', 'source', 'variant_raw_sha256'])

    def test_flags_add_their_keys(self):
        rec = self.capture(relocations=True, with_objects=True)
        self.assertEqual(rec['reloc_masked_sha256'], L.relocation_masked_sha256(obj('a')))
        self.assertEqual(rec['variant_reloc_masked_sha256'],
                         {'r1': L.relocation_masked_sha256(obj('a')), 'r2': L.relocation_masked_sha256(obj('b'))})
        self.assertEqual(rec['objects'], {'primary': obj('a'), 'r1': obj('a'), 'r2': obj('b')})
        # the two compiles differ only in relocation symbols: their masked digests are equal
        self.assertEqual(len(set(rec['variant_reloc_masked_sha256'].values())), 1)
        self.assertEqual(len(set(rec['variant_raw_sha256'].values())), 2)


@unittest.skipUnless(AS, 'mipsel-linux-gnu-as not installed')
class SnapshotThenCompare(unittest.TestCase):
    """snapshot --reloc-only keeps the objects out of the receipt; the compare on that receipt finds reloc_added."""

    def test_snapshot_sidecar_then_compare(self):
        base = assemble(LITERAL, '.word 0x800E0010\n')
        head = assemble(NAMED, '.word table_page\n')
        with tempfile.TemporaryDirectory() as td:
            receipt = Path(td) / 'r.jsonl'
            common = ['--root', td, '--receipt', str(receipt), '--proof', 'tu', '--reloc-only']
            out = io.StringIO()
            with mock.patch.object(L, 'recipes', return_value=({'x.c': {}}, {})), \
                    mock.patch.object(T, 'capture', return_value=[capture_record(base, 'x.c', True)]), \
                    contextlib.redirect_stdout(out):
                self.assertEqual(T.main(['snapshot', '--tu', 'x.c', *common]), 0)
            line = json.loads(receipt.read_text())
            self.assertNotIn('objects', line)
            self.assertIn('reloc_masked_sha256', line)
            self.assertTrue(T._objects_sidecar(receipt).is_file())
            out = io.StringIO()
            with mock.patch.object(L, 'recipes', return_value=({'x.c': {}}, {})), \
                    mock.patch.object(T, 'capture', return_value=[capture_record(head, 'x.c', True)]), \
                    contextlib.redirect_stdout(out):
                self.assertEqual(T.main(['compare', *common]), 3)
            self.assertEqual(json.loads(out.getvalue())['reloc_added'], ['x.c'])


class RoundtripPassesTheFlag(unittest.TestCase):
    def test_snapshot_and_compare_both_get_it(self):
        calls = []

        @contextlib.contextmanager
        def at_revision(root, rev, patch):
            yield ['src/a.c']
        with tempfile.TemporaryDirectory() as td, mock.patch.object(T, 'at_revision', at_revision), \
                mock.patch.object(T, 'readers_of_added', return_value=([], [])):
            real = T.main
            with mock.patch.object(T, 'main', side_effect=lambda argv: calls.append(argv) or 0):
                real(['roundtrip', '--base', 'HEAD', '--root', td, '--receipt', str(Path(td) / 'r.jsonl'),
                      '--proof', 'tu', '--reloc-diff'])
        self.assertEqual([c[0] for c in calls], ['snapshot', 'compare'])
        self.assertTrue(all('--reloc-diff' in c for c in calls))


if __name__ == '__main__':
    unittest.main()
