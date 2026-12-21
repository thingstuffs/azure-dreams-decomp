"""Rename preflight checks over synthetic sources and overlays."""
from collections import defaultdict
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import Mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import rename_precheck as P
from name_scope import Geometry, Images, Location


class EvidenceTests(unittest.TestCase):
    def test_evidence_refuses_value_runs_without_echoing_them(self):
        with self.assertRaisesRegex(ValueError, 'evidence quotes values') as exc:
            P.check_evidence('D_80011111', 'frame_steps', 'table contents: 23, 45, 67')
        self.assertNotIn('23, 45, 67', str(exc.exception))
        P.check_evidence('D_80011111', 'frame_steps',
                         'src/town/frame.c: select_frame reads 8 halfwords at 0x80011111')


class ImageTests(unittest.TestCase):
    def test_reader_region_requires_full_coverage_and_agreeing_consumers(self):
        from name_scope import Image
        source, other = 'src/town/a.c', 'src/town/b.c'
        row = dict(id='town/a', container='town', foff=0x110, size=16)
        peer = dict(id='town/b', container='town', foff=0x210, size=16)
        address = 0x80016048
        sweep = object.__new__(P.CalleeSweep)
        sweep.rows_by_file = {source: [row], other: [peer]}
        sweep.targets = Mock(return_value=[])
        images = [Image('a', 'town', 0x100, 0x80, 0x80016000, 'region'),
                  Image('b', 'town', 0x200, 0x80, 0x80016000, 'region')]
        sweep.geometry = Geometry(Path('sample'), rows=[row, peer], images=Images(images))
        self.assertEqual(sweep.reviewed_region(source, address, {source}), {Location('town', 0x148)})
        with self.assertRaisesRegex(ValueError, 'different region owner'):
            sweep.reviewed_region(source, address, {source, other})
        with self.assertRaisesRegex(ValueError, 'unresolved region'):
            sweep.reviewed_region(source, address + 0x80, {source})
        sweep.rows_by_file[source].append(peer)
        with self.assertRaisesRegex(ValueError, 'conflicting reader regions'):
            sweep.reviewed_region(source, address, {source})
        sweep.rows_by_file[source].pop()
        row['size'] = 0x80
        with self.assertRaisesRegex(ValueError, 'unresolved region'):
            sweep.reviewed_region(source, address, {source})
        row['size'] = 16
        row['source_row'] = peer['id']
        with self.assertRaisesRegex(ValueError, 'copied region'):
            sweep.reviewed_region(source, address, {source})
        del row['source_row']
        sweep.targets.side_effect = lambda file, addr: [('town/engine', Location('town', 0x300))] if file == other else []
        with self.assertRaisesRegex(ValueError, 'different production owner'):
            sweep.reviewed_region(source, address, {source, other})
        with self.assertRaisesRegex(ValueError, 'outside production views'):
            sweep.reviewed_region(other, address, {other})

    def test_nested_link_slice_requires_full_coverage_and_the_same_delta(self):
        from name_scope import Image
        source = 'src/town/a.c'
        row = dict(id='town/a', container='town', foff=0x110, size=16)
        sweep = object.__new__(P.CalleeSweep)
        sweep.rows_by_file = {source: [row]}
        sweep.targets = Mock(return_value=[])
        full = Image('full', 'town', 0x100, 0x80, 0x80016000, 'region')
        part = Image('part', 'town', 0x110, 0x20, 0x80016010, 'link')
        def check(slice_view):
            sweep.geometry = Geometry(Path('sample'), rows=[row], images=Images([full, slice_view]))
            return sweep.reviewed_region(source, 0x80016048, {source})
        self.assertEqual(check(part), {Location('town', 0x148)})
        for other in (part._replace(vma=0x80016020), part._replace(source='region'),
                      part._replace(foff=0xf0, vma=0x80015ff0, size=0x40)):
            with self.assertRaises(ValueError):
                check(other)

    def test_one_virtual_address_resolves_by_placement(self):
        target = 0x800a2000
        sweep = object.__new__(P.CalleeSweep)
        sweep.root = Path('sample')
        sweep.geometry = Geometry(sweep.root, rows=[
            dict(id='town/home', container='town', foff=0x100, size=16),
            dict(id='dungeon/other', container='dungeon', foff=0x200, size=16),
        ], images=Images.empty())
        sweep.views = {
            'town/engine': dict(container='town', vma=target, foff=0x100, size=16),
            'dungeon/engine': dict(container='dungeon', vma=target, foff=0x200, size=16),
        }
        entries = {
            'town/f': dict(row='town/f', home='town/f', vma=target + 8, image='town/engine'),
            'dungeon/f': dict(row='dungeon/f', home='town/f', vma=target + 8, image='dungeon/engine',
                              bindings={target: target}),
        }
        sweep.links = (sweep.views, {}, entries, {})
        sweep.placements_by_file = defaultdict(dict, {'src/engine/sample.c': entries})
        sweep.rows_by_file = defaultdict(list)
        hits = list(sweep.disagreements('func_800A2000', target, {Location('town', 0x100)},
                                       ['src/engine/sample.c']))
        self.assertEqual(len(hits), 1)
        self.assertIn('dungeon/other', hits[0])
        self.assertIn('town:0x100', hits[0])

    def bank_sweep(self):
        # One source linked into two monster banks: the home bank holds the literal address, the copy bank
        # loads 0x6000 higher and its link entry rebinds the address to its own copy of the object.
        target = 0x80170838
        sweep = object.__new__(P.CalleeSweep)
        sweep.root = Path('sample')
        sweep.geometry = Geometry(sweep.root, rows=[
            dict(id='dungeon/home', container='dungeon', foff=0x1000, size=0x100),
            dict(id='dungeon/copy', container='dungeon', foff=0x7000, size=0x100),
            dict(id='dungeon/other', container='dungeon', foff=0xD000, size=0x100),
        ], images=Images.empty())
        sweep.views = {
            'dungeon/bank_a': dict(container='dungeon', vma=target - 0x38, foff=0x1000, size=0x100),
            'dungeon/bank_b': dict(container='dungeon', vma=target - 0x38 + 0x6000, foff=0x7000, size=0x100),
            'dungeon/bank_c': dict(container='dungeon', vma=target - 0x38, foff=0xD000, size=0x100),
        }
        entries = {
            'dungeon/f': dict(row='dungeon/f', home='dungeon/f', vma=target - 0x38, image='dungeon/bank_a'),
            'dungeon/f2': dict(row='dungeon/f2', home='dungeon/f', vma=target - 0x38 + 0x6000,
                               image='dungeon/bank_b', bindings={target: target + 0x6000}),
            'dungeon/g': dict(row='dungeon/g', home='dungeon/g', vma=target - 0x38, image='dungeon/bank_c'),
        }
        sweep.links = (sweep.views, {}, entries, {})
        sweep.names = P.NameTable([])
        sweep.placements_by_file = defaultdict(dict, {
            'src/dungeon/monster/a.c': {k: entries[k] for k in ('dungeon/f', 'dungeon/f2')},
            'src/dungeon/monster/b.c': {'dungeon/g': entries['dungeon/g']}})
        sweep.rows_by_file = defaultdict(list)
        return sweep, target

    def test_evidence_file_copies_in_other_banks_are_the_same_object(self):
        sweep, target = self.bank_sweep()
        expected = sweep.expected(target, 'D_80170838', 'walk_text', 'src/dungeon/monster/a.c: walk text', '', None)
        self.assertEqual(expected, {Location('dungeon', 0x1038), Location('dungeon', 0x7038)})
        self.assertEqual(list(sweep.disagreements('D_80170838', target, expected, ['src/dungeon/monster/a.c'])), [])

    def test_another_bank_object_at_the_address_still_disagrees(self):
        sweep, target = self.bank_sweep()
        expected = sweep.expected(target, 'D_80170838', 'walk_text', 'src/dungeon/monster/a.c: walk text', '', None)
        hits = list(sweep.disagreements('D_80170838', target, expected, ['src/dungeon/monster/b.c']))
        self.assertEqual(len(hits), 1)
        self.assertIn('dungeon/bank_c', hits[0])


    def scene_copies_sweep(self, shift=-0x10):
        # One source placed in two scene images that both load at one address; each image's link entry binds
        # the reference to its own copy, the second 0x10 lower because its module layout differs.
        target = 0x80016080
        sweep = object.__new__(P.CalleeSweep)
        sweep.root = Path('sample')
        sweep.geometry = Geometry(sweep.root, rows=[
            dict(id='town/a', container='town', foff=0x1000, size=0x100),
            dict(id='town/b', container='town', foff=0x3000, size=0x100),
        ], images=Images.empty())
        sweep.views = {
            'town/scene_a': dict(container='town', vma=0x80016000, foff=0x1000, size=0x100),
            'town/scene_b': dict(container='town', vma=0x80016000, foff=0x3000, size=0x100),
        }
        entries = {
            'town/f': dict(row='town/f', home='town/f', vma=0x80016000, image='town/scene_a'),
            'town/f2': dict(row='town/f2', home='town/f', vma=0x80016000, image='town/scene_b',
                            bindings={target: target + shift}),
        }
        sweep.links = (sweep.views, {}, entries, {})
        sweep.names = P.NameTable([])
        sweep.placements_by_file = defaultdict(dict, {'src/town/scene/a.c': dict(entries)})
        sweep.rows_by_file = defaultdict(list)
        return sweep, target

    def test_copy_within_one_image_requires_one_home_and_all_targets_in_bounds(self):
        sweep, target = self.scene_copies_sweep()
        source = 'src/town/scene/a.c'
        with self.assertRaisesRegex(ValueError, 'one image'):
            sweep.reader_home(source, target)
        copy = sweep.links[2]['town/f2']
        copy['image'] = 'town/scene_a'
        home, targets = sweep.reader_home(source, target)
        self.assertEqual(home, Location('town', 0x1080))
        self.assertEqual(targets, {home, Location('town', 0x1070)})
        sweep.rows_by_file[source].append({'id': 'other'})
        with self.assertRaisesRegex(ValueError, 'fully registered'):
            sweep.reader_home(source, target)
        sweep.rows_by_file[source].clear()
        copy['bindings'][target] = target + 0x100
        with self.assertRaisesRegex(ValueError, 'outside its image'):
            sweep.reader_home(source, target)

    def test_evidence_file_copies_in_several_scene_images_are_each_copy(self):
        sweep, target = self.scene_copies_sweep()
        expected = sweep.expected(target, 'D_80016080', 'fallback', 'src/town/scene/a.c: fallback', '', None)
        self.assertEqual(expected, {Location('town', 0x1080), Location('town', 0x3070)})
        self.assertEqual(list(sweep.disagreements('D_80016080', target, expected, ['src/town/scene/a.c'])), [])

    def test_a_copy_bound_outside_its_image_leaves_the_copies_unresolved(self):
        sweep, target = self.scene_copies_sweep(shift=0x100)
        self.assertEqual(sweep.expected(target, 'D_80016080', 'fallback', 'src/town/scene/a.c: fallback', '', None),
                         set())


class VisibilityTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        for folder in ('src', 'include'):
            (self.root / folder).mkdir()
        self.caller = self.root / 'src/caller.c'
        self.header = self.root / 'include/target.h'
        self.symbol = 'func_800A2000'
        self.pair = ('src/caller.c', self.symbol)
        self.caller.write_text('#include "target.h"\nint use(void) { return func_800A2000(); }\n')
        self.header.write_text('extern int func_800A2000(void);\n')

    def test_header_rename_that_leaves_the_caller_breaks_preflight(self):
        changes = {self.header: 'extern int get_value(void);\n'}
        self.assertEqual(P.check_restored(self.root, changes, retained=[self.pair]),
                         {self.pair: P.MISSING_DECLARATION})
        with self.assertRaisesRegex(ValueError, 'restored-use rename precheck'):
            P.validate_plan(self.root, [('0x800A2000', self.symbol, 'get_value', 'Returns a state value.')],
                            {self.header: self.header.read_text()}, changes)

    def test_bulk_visibility_agrees_with_independent_checks(self):
        pairs = [self.pair, ('src/caller.c', 'D_80000200')]
        for body in ('return 0;', 'return func_800A2000();', 'return D_80000200;',
                     '\n#ifdef OPTIONAL\nreturn D_80000200;\n#endif\n',
                     '\n#define READ() func_800A2000()\nreturn READ();'):
            with self.subTest(body=body):
                edits = {self.header: '', self.caller: 'int use(void) { ' + body + ' }\n'}
                separate = {}
                for pair in pairs:
                    separate.update(P.check_restored(self.root, edits, explicit=[pair]))
                self.assertEqual(P.check_restored(self.root, edits, explicit=pairs), separate)

    def test_changed_export_with_surviving_block_extern_breaks_preflight(self):
        local = ('static inline int local(void) {\n'
                 '    extern int func_800A2000(void); return func_800A2000();\n'
                 '}\n')
        previous = self.header.read_text() + local
        self.header.write_text(previous)
        changes = {self.header: 'extern int get_value(void);\n' + local}
        self.assertEqual(P.DeclarationVisibility(self.root, changes).issue(*self.pair),
                         P.MISSING_DECLARATION)
        with self.assertRaisesRegex(ValueError, 'restored-use rename precheck'):
            P.validate_plan(self.root, [('0x800A2000', self.symbol, 'get_value', 'Returns a state value.')],
                            {self.header: previous}, changes)

    def test_rename_into_an_existing_name_still_checks_the_image(self):
        (self.root / 'ledger').mkdir()
        (self.root / 'ledger/rows.jsonl').touch()
        previous = ('extern int get_value(void);\n'
                    'int use(void) { return func_800A2000() + get_value(); }\n')
        current = previous.replace(self.symbol, 'get_value')
        sweep = Mock()
        sweep.expected.return_value = {Location('town', 0x100)}
        sweep.disagreements.return_value = ['caller belongs to a different image']
        with self.assertRaisesRegex(ValueError, 'per-image rename precheck'):
            P.validate_plan(self.root, [('0x800A2000', self.symbol, 'get_value', 'Returns a state value.')],
                            {self.caller: previous}, {self.caller: current}, sweep=sweep)
        sweep.disagreements.assert_called_once_with(
            self.symbol, 0x800a2000, {Location('town', 0x100)}, {'src/caller.c'})

    def test_header_origin_rename_checks_transitive_consumers(self):
        (self.root / 'ledger').mkdir()
        (self.root / 'ledger/rows.jsonl').touch()
        wrapper = self.root / 'include/wrapper.h'
        wrapper.write_text('#include "target.h"\n')
        self.caller.write_text('#include "wrapper.h"\nint use(void) { return read_value(); }\n')
        previous = ('extern int func_800A2000(void);\n'
                    'static inline int read_value(void) { return func_800A2000(); }\n')
        self.header.write_text(previous)
        current = previous.replace(self.symbol, 'get_value')
        sweep = Mock()
        sweep.expected.return_value = {Location('town', 0x100)}
        sweep.disagreements.return_value = []
        P.validate_plan(self.root, [('0x800A2000', self.symbol, 'get_value', 'Returns a state value.')],
                        {self.header: previous}, {self.header: current}, sweep=sweep)
        sweep.disagreements.assert_called_once_with(
            self.symbol, 0x800a2000, {Location('town', 0x100)}, {'src/caller.c'})

    def check_inline_rename_image(self, caller_before, caller_after):
        (self.root / 'ledger').mkdir()
        (self.root / 'ledger/rows.jsonl').touch()
        self.caller.write_text(caller_before)
        previous = ('extern int func_800A2000(void);\n'
                    'static inline int read_value(void) { return func_800A2000(); }\n')
        self.header.write_text(previous)
        before = {self.header: previous}
        changes = {self.header: previous.replace(self.symbol, 'get_value')}
        if caller_after is not None:
            before[self.caller] = caller_before
            changes[self.caller] = caller_after
        sweep = Mock()
        sweep.expected.return_value = {Location('town', 0x100)}
        sweep.disagreements.return_value = ['caller belongs to a different image']
        with self.assertRaisesRegex(ValueError, 'per-image rename precheck'):
            P.validate_plan(self.root, [('0x800A2000', self.symbol, 'get_value', 'Returns a state value.')],
                            before, changes, sweep=sweep)
        sweep.disagreements.assert_called_once_with(
            self.symbol, 0x800a2000, {Location('town', 0x100)}, {'src/caller.c'})

    def test_spliced_include_reaches_the_image_check(self):
        wrapper = self.root / 'include/wrapper.h'
        wrapper.write_text('#inc' + '\\' + '\nlude "target.h"\n')
        self.check_inline_rename_image(
            '#include "wrapper.h"\nint use(void) { return read_value(); }\n', None)

    def test_digraph_include_reaches_the_image_check(self):
        self.check_inline_rename_image(
            '%:include "target.h"\nint use(void) { return read_value(); }\n', None)

    def test_spliced_digraph_include_reaches_the_image_check(self):
        caller = '%' + chr(92) + '\n:include "target.h"\nint use(void) { return read_value(); }\n'
        self.check_inline_rename_image(caller, None)

    def test_include_with_multiline_comment_reaches_the_image_check(self):
        self.check_inline_rename_image(
            '#/* before\ninclude */include "target.h"\n'
            'int use(void) { return read_value(); }\n', None)

    def test_directive_diagnostics_preserve_comment_lines(self):
        self.caller.write_text('/* before\n*/ %:/* after\n*/include TARGET_HEADER\n'
                               '#include OTHER_HEADER\n')
        _, unresolved = P.staged_include_graph(self.root, {})
        self.assertEqual(unresolved, {('src/caller.c', 2), ('src/caller.c', 4)})

    def test_comment_newline_after_code_does_not_start_a_directive(self):
        text = 'int value; /* across\n*/ #include "target.h"\n'
        self.assertEqual(P.cscan.scan_directives(text).directives, [])

    def test_added_include_reaches_the_image_check(self):
        before = 'int use(void) { return read_value(); }\n'
        self.check_inline_rename_image(before, '#include "target.h"\n' + before)

    def test_unresolved_include_blocks_header_image_check(self):
        previous = self.header.read_text()
        self.caller.write_text('#include TARGET_HEADER\nint use(void) { return read_value(); }\n')
        with self.assertRaisesRegex(ValueError, r'src/caller.c:1: unresolved include'):
            P.validate_plan(self.root, [('0x800A2000', self.symbol, 'get_value', 'Returns a state value.')],
                            {self.header: previous}, {self.header: previous.replace(self.symbol, 'get_value')})

    def test_active_macro_replacement_needs_preprocessing(self):
        define = '#define GET_VALUE() func_800A2000()\n#define READ_VALUE GET_VALUE\n'
        body = 'int use(void) { return READ_VALUE(); }\n'
        self.caller.write_text(define + body)
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]),
                         {self.pair: P.UNRESOLVED_DECLARATION})
        self.caller.write_text(define + '#if 0\n' + body + '#endif\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {})
        self.caller.write_text(define + '#undef READ_VALUE\n' + body)
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {})

    def test_possible_include_cannot_hide_a_restored_use(self):
        self.header.write_text('static inline int read_value(void) { return func_800A2000(); }\n')
        self.caller.write_text('#ifdef BUILD_FLAG\n#include "target.h"\n#endif\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]),
                         {self.pair: P.UNRESOLVED_DECLARATION})
        self.caller.write_text('#if 0\n#include "target.h"\n#endif\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {})

    def test_header_block_extern_is_not_exported(self):
        self.header.write_text('static inline int local(void) {\n'
                               '    extern int func_800A2000(void); return func_800A2000();\n'
                               '}\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {self.pair: P.MISSING_DECLARATION})

    def test_include_obeys_the_block_and_guard_at_its_first_expansion(self):
        self.header.write_text('#ifndef TARGET_H\n#define TARGET_H\n'
                               'extern int func_800A2000(void);\n#endif\n')
        self.caller.write_text('int first(void) {\n#include "target.h"\n'
                               'return func_800A2000();\n}\n'
                               '#include "target.h"\n'
                               'int use(void) { return func_800A2000(); }\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {self.pair: P.MISSING_DECLARATION})

    def test_nested_guard_with_an_active_declaration(self):
        self.header.write_text('#ifndef TARGET_H\n#define TARGET_H\n'
                               '#if 0\n#else\nextern int func_800A2000(void);\n#endif\n#endif\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {})

    def test_inactive_declaration_and_uncertain_include_are_not_credited(self):
        self.header.write_text('#if 0\nextern int func_800A2000(void);\n#endif\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {self.pair: P.MISSING_DECLARATION})
        self.header.write_text('extern int func_800A2000(void);\n')
        self.caller.write_text('#ifdef UNKNOWN_FLAG\n#include "target.h"\n#endif\n'
                               'int use(void) { return func_800A2000(); }\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]),
                         {self.pair: P.UNRESOLVED_DECLARATION})

    def test_later_declaration_on_same_line_does_not_cover_a_use(self):
        self.caller.write_text('int use(void) { return func_800A2000(); } extern int func_800A2000(void);\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {self.pair: P.MISSING_DECLARATION})

    def test_visible_old_declaration_in_an_included_header(self):
        nested = self.root / 'include/nested.h'
        nested.write_text(self.header.read_text())
        self.header.write_text('#include "nested.h"\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {})

    def test_commented_include_and_later_declaration_do_not_count(self):
        self.caller.write_text('/*\n#include "target.h"\n*/\n'
                               'int use(void) { return func_800A2000(); }\n'
                               'extern int func_800A2000(void);\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {self.pair: P.MISSING_DECLARATION})

    def test_data_restore_requires_a_declaration_too(self):
        pair = ('src/caller.c', 'D_800A2000')
        self.caller.write_text('int use(void) { return D_800A2000; }\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[pair]), {pair: P.MISSING_DECLARATION})
        change = {self.caller: 'extern int D_800A2000;\n' + self.caller.read_text()}
        self.assertEqual(P.check_restored(self.root, change, explicit=[pair]), {})

    def test_declaration_in_a_different_block_is_not_visible(self):
        self.caller.write_text('int first(void) {\n extern int func_800A2000(void);\n return 0;\n}\n'
                               'int use(void) {\n return func_800A2000();\n}\n')
        self.assertEqual(P.check_restored(self.root, {}, explicit=[self.pair]), {self.pair: P.MISSING_DECLARATION})


if __name__ == '__main__':
    unittest.main()
