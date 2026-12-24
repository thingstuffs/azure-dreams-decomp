"""unreferenced_routines.py: the rules of the searched columns, the wording its readers parse, and the refusals of --write."""
import contextlib
import io
import re
import sqlite3
import struct
import sys
import tempfile
import unittest
from collections import defaultdict
from pathlib import Path
from unittest import mock

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
import unreferenced_routines as U  # noqa: E402

VISIT = re.compile(r'^(yes|partly|no): ([\d,]+) of ([\d,]+) ')          # as the readers of the ledger parse the columns
SEARCH = re.compile(r'^0 .*\bin ([\d,]+) ')


class Values(unittest.TestCase):
    def test_script_calls_count_the_resolved_routine_or_every_candidate(self):
        sites = [dict(resolved='f:void:town/a', candidates='f:void:town/a|g:s32:town/b'),
                 dict(resolved='', candidates='f:void:town/a|h:void:town/c'), dict(resolved='', candidates='')]
        self.assertEqual([U.script_calls(sites, n) for n in 'fghx'], [2, 0, 1, 0])

    def test_scene_text(self):
        one = lambda label, total, entered: U.scene_text({(label, 0): (total, entered)})
        self.assertEqual(one('scene bar', 54, 39), 'partly: 39 of 54 scene-only source files of scene bar entered')
        self.assertEqual(one('scene gym', 2, 2), 'yes: 2 of 2 scene-only source files of scene gym entered')
        self.assertEqual(one('the resident town code', 9, 1), 'yes: 1 of 9 source files of the resident town code entered')
        self.assertEqual(one('the resident town code', 9, 0), 'no: 0 of 9 source files of the resident town code entered')
        self.assertEqual(one('its load unit', 3, 1), 'partly: 1 of 3 other source files of its load unit entered')
        many = {('scene a', 0): (3, 0), ('scene b', 8): (4, 2)}
        self.assertEqual(U.scene_text(many), 'partly: 2 of 7 scene-only source files of 2 scenes entered; 1 of the scenes visited')
        for text in (one('scene bar', 54, 39), U.scene_text(many)):
            self.assertTrue(VISIT.match(text))

    def test_risk_follows_the_other_columns(self):
        row = dict(scene_visited='yes: 2 of 2 x ', retail_load='yes', twins='none')
        self.assertEqual(U.risk(row), U.COMMON_RISK)
        self.assertIn('Only 1 of 2 were entered', U.risk(dict(row, scene_visited='partly: 1 of 2 x ')))
        self.assertIn('Nothing of its scene', U.risk(dict(row, scene_visited='no: 0 of 2 x ')))
        self.assertIn('cannot be loaded', U.risk(dict(row, retail_load='no: linked above')))
        self.assertIn('A copy of its code is called', U.risk(dict(row, twins='2 copies (0 byte-identical), 1 called: f.c in a (jump)')))
        self.assertEqual(U.risk(dict(row, twins='2 copies (0 byte-identical), none called')), U.COMMON_RISK)

    def test_data_tables(self):
        hit = lambda verdict, where='': dict(function='f', file='f.c', verdict=verdict, where=where)
        self.assertEqual(U.data_tables([], 'f', 'f.c', 262), '0 addresses in 267 disc files and packed streams')
        self.assertEqual(U.data_tables([hit('image of another scene')], 'f', 'f.c', 262),
                         '0 addresses in 267 disc files and packed streams; 1 equal values belong to other load images')
        self.assertEqual(U.data_tables([hit('image of another scene'), hit('packed data')], 'f', 'f.c', 262),
                         '0 addresses in 267 disc files and packed streams; 1 equal values belong to other load images; '
                         '1 equal values lie in packed data')
        for own in (hit('UNPLACED'), hit('SAME SCENE'), hit('another load window', 'slus')):
            self.assertTrue(U.data_tables([own], 'f', 'f.c', 262).startswith('1 addresses'))

    def test_body_ends_at_the_return_no_branch_passes(self):
        beq, nop = 0x10000003, 0
        self.assertEqual(U.body_length([nop, U.RETURN, nop], 0), 12)
        self.assertEqual(U.body_length([beq, nop, U.RETURN, nop, nop, U.RETURN, nop], 0), 28)
        self.assertIsNone(U.body_length([nop, nop], 0))

    def test_shape_ignores_what_a_load_address_changes(self):
        same = lambda a, b: U.shape(a) == U.shape(b)
        self.assertTrue(same(0x0C001234, 0x0C005678))         # jal
        self.assertTrue(same(0x3C028001, 0x3C028002))         # lui
        self.assertTrue(same(0x8C420010, 0x8C420020))         # lw v0,n(v0)
        self.assertFalse(same(0x8FBF0010, 0x8FBF0020))        # lw ra,n(sp)
        self.assertFalse(same(0x24020001, 0x24020002))        # li v0,n
        self.assertFalse(same(0x00431021, 0x00431023))        # addu, subu

    def test_a_moved_file_is_followed_and_an_ambiguous_one_is_not_guessed(self):
        find = lambda f, n: U.current_file(f, n, {'new.c', 'x.c', 'y.c'}, {'old.c': 'mid.c', 'mid.c': 'new.c', 'a.c': 'b.c', 'b.c': 'a.c'},
                                           {'f': {'x.c'}, 'g': {'x.c', 'y.c'}})
        self.assertEqual(find('new.c', 'any'), 'new.c')
        self.assertEqual(find('old.c', 'any'), 'new.c')
        self.assertEqual(find('gone.c', 'f'), 'x.c')
        self.assertIsNone(find('gone.c', 'g'))
        self.assertIsNone(find('a.c', 'none'))                # moves that lead round in a circle


class Inputs(unittest.TestCase):
    def play(self, entered, identity):
        with tempfile.TemporaryDirectory() as d:
            db = sqlite3.connect(d + '/p')
            db.execute('CREATE TABLE fn (file, function, entries)')
            db.execute('CREATE TABLE meta (key, value)')
            db.execute('CREATE TABLE identity (old_file, old_function, address, file, function)')
            db.executemany('INSERT INTO fn VALUES (?, ?, ?)', entered)
            db.executemany('INSERT INTO meta VALUES (?, ?)', [('runs', '3'), ('runs', '4')])
            db.executemany('INSERT INTO identity VALUES (?, ?, ?, ?, ?)', identity)
            db.commit()
            db.close()
            return U.Play(d + '/p', {'a.c', 'b.c'}, {'f': {'a.c'}, 'g': {'b.c'}}, {})

    def test_play_entries_by_name_and_by_address(self):
        p = self.play([('a.c', 'f', 5), ('b.c', 'g', 0), ('gone.c', 'was_g', 2)],
                      [('a.c', 'f', '80010000', 'a.c', 'f'), ('gone.c', 'was_g', '80020000', '', '')])
        self.assertEqual((p.sessions, p.files, p.unplaced), (7, {'a.c'}, [('gone.c', 'was_g')]))
        self.assertEqual(p.entries('a.c', 'f', [0x80010000]), 1)
        self.assertEqual(p.entries('b.c', 'g', [0x80020000]), 1)          # renamed and moved: found by its address
        self.assertEqual(p.entries('b.c', 'g', [0x80010000]), 0)          # another image's routine at the same address

    def test_a_reference_is_looked_for_in_the_image_around_the_copy(self):
        code = [0x3C028001, 0x24420010, 0x0C004004, 0, 0x80010010, 0, 0, 0]
        d = object.__new__(U.Disc)
        d.data = {'dungeon': struct.pack('<8I', *code) + struct.pack('<I', 0x80010018)}
        d.words = {'dungeon': U.array('I', d.data['dungeon'])}
        d.images, d.scenes, d.events, d._references = [U.Window(0, 32, 0x80010000, 'dungeon/bank')], [], {}, {}
        self.assertEqual(d.references('dungeon', 0x10), ('dungeon/bank', {'code', 'jump', 'table'}))
        self.assertEqual(d.references('dungeon', 0x18), ('dungeon/bank', set()))       # stored outside its image only
        self.assertEqual(d.references('dungeon', 0x40), (None, set()))


class Rows(unittest.TestCase):
    OLD = dict(zip(U.COLUMNS, ['f', 'a.c', 'f 0x80010000', '0 uses in 9 source files', '0 addresses in 6 disc files',
                               '0 calls in 2 decoded script calls', '0 calls in 3 bound calls', '0 entries in 7 recorded sessions',
                               'partly: 1 of 2 x entered', 'yes', 'none', 'c', 'r']))

    def run_main(self, change, problems=()):
        def fill(_self, row, _places):
            row.update(change)
            return list(problems)
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / U.LEDGER
            path.parent.mkdir()
            path.write_text('# head\n' + '\t'.join(U.COLUMNS) + '\n' + '\t'.join(self.OLD.values()) + '\n')
            before = path.read_text()
            search = mock.Mock(file_of={}, lost=[], streams=1)
            search.fill = lambda row, places: fill(None, row, places)
            search.play.unplaced = []
            out = io.StringIO()
            with mock.patch.object(U, 'Search', return_value=search), \
                    mock.patch.object(U, 'placements', return_value=defaultdict(list)), \
                    contextlib.redirect_stdout(out), contextlib.redirect_stderr(io.StringIO()):
                rc = U.main(['--root', d, '--map', 'm', '--play', 'p', '--scenes', 's', '--write'])
            return rc, out.getvalue(), before, path.read_text()

    def test_a_changed_value_is_printed_and_written_under_the_same_header(self):
        rc, out, before, after = self.run_main(dict(scene_visited='partly: 2 of 3 x entered'))
        self.assertEqual((rc, out), (0, 'CHANGE\tf\tscene_visited\tpartly: 1 of 2 x entered\tpartly: 2 of 3 x entered\n'))
        self.assertEqual(after, before.replace('partly: 1 of 2', 'partly: 2 of 3'))

    def test_nothing_is_written_when_the_strength_changes_or_a_reference_is_found(self):
        for change, problems in ((dict(scene_visited='no: 0 of 3 x entered'), ()), (dict(retail_load='no: linked above'), ()),
                                 (dict(bound_calls='1 calls in 3 bound calls'), ['bound_calls finds a reference'])):
            rc, out, before, after = self.run_main(change, problems)
            self.assertEqual((rc, after), (1, before))
            self.assertTrue(out.startswith('HELD\tf\ta.c\t'))


class Ledger(unittest.TestCase):
    def test_every_committed_row_is_a_complete_search_without_a_reference(self):
        rows = U.read_tsv(TOOLS.parent / U.LEDGER)
        self.assertTrue(rows)
        self.assertEqual(list(rows[0]), U.COLUMNS)
        for r in rows:
            with self.subTest(r['routine']):
                for c in ('source_files', 'data_tables', 'script_tables', 'bound_calls', 'play_sessions'):
                    self.assertGreater(int(SEARCH.match(r[c])[1].replace(',', '')), 0)
                word, entered, _ = U.visit(r['scene_visited'])
                self.assertEqual(word == 'no', entered == 0)
                self.assertEqual(r['risk'], U.risk(r))
                self.assertTrue(r['twins'] and r['search_covers'] and r['retail_load'].split(':')[0] in ('yes', 'no'))


if __name__ == '__main__':
    unittest.main()
