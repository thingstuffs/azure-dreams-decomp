"""ledger_refresh: stored paths, lines, callers, names and spellings re-derived after renames.

    python3 -m unittest tools.lint.test_ledger_refresh
"""
from contextlib import redirect_stdout
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import ledger_refresh as R  # noqa: E402

HEADER = '# names\n'
STAMP = '# BASE copy sha256: none (written by --write-accepted)\n'


def git(root, *args):
    env = dict(os.environ, GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@invalid',
               GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@invalid')
    return subprocess.run(['git', *args], cwd=root, env=env, check=True, capture_output=True, text=True).stdout


def names_text(rows):
    return HEADER + ''.join('\t'.join(row) + '\n' for row in rows)


def fn(name, body='    helper();\n'):
    return f'void {name}(void)\n{{\n{body}}}\n'


class Fixture(unittest.TestCase):
    """BASE: old_fn in src/town/old_fn.c, a caller, ledgers citing both.  HEAD: old_fn renamed new_fn and its
    file renamed after it (git mv), a per-image split and a merged file; the ledgers are left as BASE wrote them."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        git(self.root, 'init', '-q')
        self.write('src/town/old_fn.c', '#include "common.h"\n\n' + fn('old_fn'))
        self.write('src/town/caller.c', '#include "common.h"\n\nvoid caller(void)\n{\n    old_fn();\n    x();\n'
                   '    old_fn();\n}\n')
        self.write('src/town/twin.c', fn('shared_name'))
        self.write('src/dungeon/twin.c', fn('shared_name'))
        self.write('src/dungeon/piece_a.c', fn('piece_a'))
        self.write('src/dungeon/piece_b.c', fn('piece_b'))
        self.write('include/town/old.h', 'void old_fn(void);\n')
        self.write('config/names.tsv', names_text([
            ('0x80010000', 'func_80010000', 'old_fn', 'src/town/old_fn.c:4: calls helper'),
            ('0x80010100', 'func_80010100', 'caller', 'src/town/caller.c: calls old_fn twice (old_fn at '
             'src/town/old_fn.c:3-5)'),
            ('0x80020000', 'func_80020000', 'shared_name', 'src/town/twin.c: one name, two images'),
            ('0x80030000', 'func_80030000', 'piece_a', 'src/dungeon/piece_a.c: a piece'),
            ('0x80030100', 'func_80030100', 'piece_b', 'src/dungeon/piece_b.c: another piece'),
        ]))
        self.ledgers()
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'base')
        self.base = git(self.root, 'rev-parse', 'HEAD').strip()
        # HEAD: rename old_fn -> new_fn with its file; split shared_name per image; merge the two pieces.
        git(self.root, 'mv', 'src/town/old_fn.c', 'src/town/new_fn.c')
        self.write('src/town/new_fn.c', '#include "common.h"\n\n' + fn('new_fn'))
        self.write('src/town/caller.c', '#include "common.h"\n\n/* comment */\nvoid caller(void)\n{\n    new_fn();\n'
                   '    x();\n    new_fn();\n}\n')
        self.write('include/town/old.h', 'void new_fn(void);\n')
        self.write('src/town/twin.c', fn('town_twin'))
        self.write('src/dungeon/twin.c', fn('dungeon_twin'))
        git(self.root, 'rm', '-q', 'src/dungeon/piece_a.c', 'src/dungeon/piece_b.c')
        self.write('src/dungeon/pieces.c', fn('piece_a') + '\n' + fn('piece_b'))
        self.write('config/names.tsv', names_text([
            ('0x80010000', 'func_80010000', 'new_fn', 'src/town/new_fn.c:4: calls helper (renamed from old_fn)'),
            ('0x80010100', 'func_80010100', 'caller', 'src/town/caller.c: calls old_fn twice (old_fn at '
             'src/town/old_fn.c:3-5)'),
            ('0x80020000', 'func_80020000', 'town_twin', 'src/town/twin.c: the town one; previously shared_name'),
            ('0x80020000', 'func_80020000', 'dungeon_twin', 'src/dungeon/twin.c: the dungeon one'),
            ('0x80030000', 'func_80030000', 'piece_a', 'src/dungeon/piece_a.c: a piece'),
            ('0x80030100', 'func_80030100', 'piece_b', 'src/dungeon/piece_b.c: another piece'),
        ]))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'head')

    def tearDown(self):
        self.tmp.cleanup()

    def write(self, rel, text):
        path = self.root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def read(self, rel):
        return (self.root / rel).read_text()

    def jsonl(self, rel):
        return [json.loads(line) for line in self.read(rel).splitlines() if line.strip()]

    def ledgers(self):
        floor = dict(name='old_fn', definition=dict(path='src/town/old_fn.c', proto='void old_fn(void);'),
                     blocking=[dict(declaration='include/town/old.h', path='include/town/old.h',
                                    spelling='void old_fn(void)')],
                     arity_evidence=[dict(args=0, caller='caller', line=5, path='src/town/caller.c'),
                                     dict(args=0, caller='caller', line=7, path='src/town/caller.c')])
        self.write(R.FLOORS, json.dumps(floor) + '\n')
        bridges = [dict(cast_text='(void *)p', evidence='e', file='src/town/old_fn.c', function='old_fn',
                        legacy_line='4', ordinal=1, reason='r', retired_by='x', status='retired',
                        site_id='src/town/old_fn.c::old_fn@0123456789ab'),
                   dict(cast_text='(void *)q', evidence='e', file='src/dungeon/twin.c', function='shared_name',
                        legacy_line='2', ordinal=1, reason='r', retired_by='x', status='retired',
                        site_id='src/dungeon/twin.c::shared_name@ba9876543210')]
        self.write(R.BRIDGES, ''.join(json.dumps(b, sort_keys=True) + '\n' for b in bridges))
        self.write(R.ACCEPTED, '# accepted\n' + STAMP + 'warning\tfile\tfunction\tsites\tcallees\n'
                   '-Wincompatible-pointer-types\tsrc/town/old_fn.c\told_fn\t1\told_fn\n')
        self.write(R.PROTO_BASELINE, json.dumps(dict(candidate_sites=[
            'old_fn::src/town/old_fn.c::include/town/old.h::arity']), indent=2) + '\n')
        self.write(R.IDENTITIES, json.dumps(dict(contract='void old_fn(void);', contract_file='include/town/old.h',
                                                 contract_symbol='old_fn', file='src/town/caller.c',
                                                 symbol='func_80010000'), sort_keys=True) + '\n')

    def refresh(self, *only, write=False, base=None):
        with redirect_stdout(io.StringIO()):
            return R.run(self.root, base=base, only=list(only) or None, write=write)


class NameTests(Fixture):
    def test_stale_name_resolves_through_the_recorded_rename(self):
        r, _ = self.refresh('names')
        self.assertTrue(r.names.stale('old_fn'))
        self.assertEqual(r.names.resolve('old_fn'), ('new_fn', None))
        self.assertFalse(r.names.stale('new_fn'))

    def test_old_name_that_now_means_two_functions_needs_a_cited_file(self):
        r, _ = self.refresh('names')
        name, reason = r.names.resolve('shared_name')
        self.assertIsNone(name)
        self.assertIn('several live names', reason)
        self.assertEqual(r.names.resolve('shared_name', ['src/dungeon/twin.c']), ('dungeon_twin', None))

    def test_names_evidence_paths_lines_and_names(self):
        self.refresh('names', write=True)
        rows = {cols[2]: cols[3] for cols in (l.split('\t') for l in self.read(R.NAMES).splitlines())
                if len(cols) == 4}
        # the range was old_fn's definition (respelled, so not an unchanged line): it moves onto new_fn's
        self.assertEqual(rows['caller'], 'src/town/caller.c: calls new_fn twice (new_fn at src/town/new_fn.c:3-5)')
        # the rename record and `previously X` keep the old name
        self.assertTrue(rows['new_fn'].endswith('(renamed from old_fn)'))
        self.assertTrue(rows['town_twin'].endswith('previously shared_name'))
        # a deleted file follows its functions into the one file that defines them now
        self.assertEqual(rows['piece_a'], 'src/dungeon/pieces.c: a piece')

    def test_moved_line_that_changed_is_dropped_not_guessed(self):
        r, _ = self.refresh('names')
        new, how, old = r.paths.resolve('src/town/old_fn.c')
        self.assertEqual((new, how), ('src/town/new_fn.c', 'git rename'))
        self.assertEqual(r.paths.map_line(old, new, 1), 1)      # `#include` line: unchanged
        self.assertIsNone(r.paths.map_line(old, new, 3))        # the definition line was respelled
        self.assertEqual(r.paths.map_definition(old, new, 3), [3])   # ... but it is old_fn's definition
        self.assertIsNone(r.paths.map_definition(old, new, 5))       # a body line is no definition
        self.write('src/town/new_fn.c', '#include "common.h"\n/* moved */\n\n' + fn('new_fn', '    other();\n'))
        r, _ = self.refresh('names')
        self.assertIsNone(r.paths.map_line(old, new, 5))        # respelled, not a definition: dropped
        self.assertEqual(r.paths.map_definition(old, new, 3, 5), [4, 6])


class InPlaceLineTests(Fixture):
    """--base: line citations of files that still exist follow the batch's own edits."""

    EDIT_BASE = ('#include "common.h"\n\nvoid edit_me(s32 a)\n{\n    helper();\n    other();\n}\n\n'
                 'void second(void)\n{\n    helper();\n}\n')
    EDIT_HEAD = ('#include "common.h"\n#include "town/new.h"\n\nvoid edit_me(void *a)\n{\n    helper();\n'
                 '    changed();\n}\n\nvoid second(void)\n{\n    helper();\n}\n')

    def rows(self, second, third, fourth):
        return [
            ('0x80040400', 'func_80040400', 'fourth', fourth),
            ('0x80040000', 'func_80040000', 'edit_me', 'src/town/edit.c:3-7 defines it; helper at src/town/edit.c:5'),
            ('0x80040100', 'func_80040100', 'second', second),
            ('0x80040200', 'func_80040200', 'third', third),
            ('0x80040300', 'func_80040300', 'new_fn_alias',
             'src/town/new_fn.c: the alias (renamed from old_fn, earlier older_fn)'),
        ]

    def setUp(self):
        super().setUp()
        self.head_rows = self.read(R.NAMES)
        self.write('src/town/edit.c', self.EDIT_BASE)
        self.write(R.NAMES, self.head_rows + ''.join('\t'.join(row) + '\n' for row in self.rows(
            'src/town/edit.c:6 calls other; src/town/edit.c:9 is it', 'src/town/edit.c:5 and src/town/twin.c:1',
            'src/town/old_fn.c:4 opens it')))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'batch start')
        self.start = git(self.root, 'rev-parse', 'HEAD').strip()
        # the batch: edits edit.c in place (an include, a respelled definition, an edited body line); one row
        # was already rewritten against the new text (third's first citation); a refresh at the batch start
        # moved fourth's citation of a file renamed before it onto the renamed file's text at the start, and
        # then the batch edited that file too
        self.write('src/town/edit.c', self.EDIT_HEAD)
        self.write('src/town/new_fn.c', '/* the batch */\n' + self.read('src/town/new_fn.c'))
        self.write(R.NAMES, self.head_rows + ''.join('\t'.join(row) + '\n' for row in self.rows(
            'src/town/edit.c:6 calls other; src/town/edit.c:9 is it', 'src/town/edit.c:6 and src/town/twin.c:1',
            'src/town/new_fn.c:4 opens it')))

    def evidence(self):
        return {cols[2]: cols[3] for cols in (l.split('\t') for l in self.read(R.NAMES).splitlines())
                if len(cols) == 4}

    def test_lines_follow_the_line_diff_of_an_edited_file(self):
        self.refresh('names', write=True, base=self.start)
        rows = self.evidence()
        # a respelled definition line moves onto the definition's span; an unchanged line follows the diff
        self.assertEqual(rows['edit_me'], 'src/town/edit.c:4-8 defines it; helper at src/town/edit.c:6')
        # an edited body line is dropped (the path kept), the definition line of `second` follows the diff
        self.assertEqual(rows['second'], 'src/town/edit.c calls other; src/town/edit.c:10 is it')
        # a citation the batch already rewrote is left alone; an unchanged file keeps its lines
        self.assertEqual(rows['third'], 'src/town/edit.c:6 and src/town/twin.c:1')
        # a citation a refresh wrote against the batch start's text follows the batch's edits too
        self.assertEqual(rows['fourth'], 'src/town/new_fn.c:5 opens it')

    def test_without_base_in_place_lines_are_not_carried(self):
        self.refresh('names', write=True)
        self.assertEqual(self.evidence()['second'], 'src/town/edit.c:6 calls other; src/town/edit.c:9 is it')

    def test_several_name_rename_record_is_frozen(self):
        self.refresh('names', write=True, base=self.start)
        self.assertEqual(self.evidence()['new_fn_alias'],
                         'src/town/new_fn.c: the alias (renamed from old_fn, earlier older_fn)')
        r, _ = self.refresh('names', base=self.start)
        self.assertEqual(r.names.resolve('older_fn'), ('new_fn_alias', None))

    def test_write_is_a_fixpoint_after_the_commit(self):
        args = ['--root', str(self.root), '--only', 'names', '--base', self.start]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(R.main(args + ['--check']), 1)
            self.assertEqual(R.main(args + ['--write']), 0)
            self.assertEqual(R.main(args + ['--check']), 0)
            git(self.root, 'add', '-A')
            git(self.root, 'commit', '-qm', 'refresh')
            self.assertEqual(R.main(args + ['--check']), 0)


class LedgerTests(Fixture):
    def test_floor_name_definition_blocking_and_call_lines(self):
        self.refresh('floors', write=True)
        row = self.jsonl(R.FLOORS)[0]
        self.assertEqual(row['name'], 'new_fn')
        self.assertEqual(row['definition'], dict(path='src/town/new_fn.c', proto='void new_fn(void);'))
        self.assertEqual(row['blocking'][0]['spelling'], 'void new_fn(void)')
        self.assertEqual([e['line'] for e in row['arity_evidence']], [6, 8])

    def test_call_lines_are_not_guessed_when_the_counts_differ(self):
        self.write('src/town/caller.c', 'void caller(void)\n{\n    new_fn();\n}\n')
        r, _ = self.refresh('floors')
        self.assertTrue(any('1 calls of new_fn' in u[3] for u in r.unresolved))

    def test_floor_owner_follows_unique_declaration_from_umbrella(self):
        self.write('include/town/owner.h', '#include "town/moved.h"\n')
        self.write('include/town/moved.h', 'void new_fn(void);\n')
        floor = dict(name='new_fn', owner='include/town/owner.h',
                     definition=dict(path='src/town/new_fn.c', proto='void new_fn(void);'),
                     evidence=dict(header='include/town/owner.h'))
        self.write(R.FLOORS, json.dumps(floor) + '\n')
        self.refresh('floors', write=True)
        row = self.jsonl(R.FLOORS)[0]
        self.assertEqual(row['owner'], 'include/town/moved.h')
        self.assertEqual(row['evidence']['header'], 'include/town/moved.h')

    def test_moved_blocking_declaration_follows_its_spelling(self):
        self.write('include/town/moved.h', 'void new_fn(s32 a);\n')
        floor = dict(name='new_fn', definition=dict(path='src/town/new_fn.c', proto='void new_fn(void);'),
                     blocking=[dict(declaration='src/town/caller.c', path='src/town/caller.c', is_def=False,
                                    spelling='void new_fn(s32)'),
                               dict(declaration='src/town/caller.c', path='src/town/caller.c', is_def=False,
                                    spelling='s32 new_fn(char *)')])
        self.write(R.FLOORS, json.dumps(floor) + '\n')
        r, _ = self.refresh('floors', write=True)
        blocking = self.jsonl(R.FLOORS)[0]['blocking']
        self.assertEqual((blocking[0]['declaration'], blocking[0]['path']), ('include/town/moved.h', 'src/town/caller.c'))
        self.assertEqual(blocking[1]['declaration'], 'src/town/caller.c')
        self.assertTrue(any('no file declares this spelling' in u[3] for u in r.unresolved))

    def test_several_declaring_files_narrow_to_the_one_the_unit_includes(self):
        self.write('include/town/a.h', 'void new_fn(s32 a);\n')
        self.write('include/town/b.h', 'void new_fn(s32 b);\n')
        self.write('src/town/caller.c', '#include "town/b.h"\n' + self.read('src/town/caller.c'))
        floor = dict(name='new_fn', blocking=[dict(declaration='src/town/gone.c', path='src/town/caller.c',
                                                   is_def=False, spelling='void new_fn(s32)')])
        self.write(R.FLOORS, json.dumps(floor) + '\n')
        self.refresh('floors', write=True)
        self.assertEqual(self.jsonl(R.FLOORS)[0]['blocking'][0]['declaration'], 'include/town/b.h')

    def test_bridge_site_id_follows_and_legacy_line_is_frozen(self):
        self.refresh('bridges', write=True)
        rows = self.jsonl(R.BRIDGES)
        self.assertEqual((rows[0]['file'], rows[0]['function'], rows[0]['site_id'], rows[0]['legacy_line']),
                         ('src/town/new_fn.c', 'new_fn', 'src/town/new_fn.c::new_fn@0123456789ab', '4'))
        # per-image: the live name the dungeon file does not define becomes the address's dungeon name
        self.assertEqual((rows[1]['function'], rows[1]['site_id']),
                         ('dungeon_twin', 'src/dungeon/twin.c::dungeon_twin@ba9876543210'))

    def test_the_bridge_row_of_a_source_that_is_gone_goes_when_its_twin_has_it(self):
        first, other = self.jsonl(R.BRIDGES)
        there = dict(first, file='src/town/new_fn.c', function='new_fn', site_id='src/town/new_fn.c::new_fn@0123456789ab')
        text = lambda *rows: ''.join(json.dumps(row, sort_keys=True) + '\n' for row in rows)
        for rows in ((there, first, other), (first, there, other)):
            self.write(R.BRIDGES, text(*rows))
            self.refresh('bridges', write=True)
            self.assertEqual([row['site_id'] for row in self.jsonl(R.BRIDGES)], [there['site_id'], 'src/dungeon/twin.c::dungeon_twin@ba9876543210'])
        # a twin row that says something else stays beside it: the bridge gate names the pair
        self.write(R.BRIDGES, text(dict(there, reason='another'), first, other))
        self.refresh('bridges', write=True)
        self.assertEqual(len(self.jsonl(R.BRIDGES)), 3)
        # equal rows that were there before are not this change's business
        self.write(R.BRIDGES, text(there, there, first))
        self.refresh('bridges', write=True)
        self.assertEqual(len(self.jsonl(R.BRIDGES)), 2)

    def test_accepted_rows_keep_the_stamp(self):
        self.refresh('accepted', write=True)
        text = self.read(R.ACCEPTED)
        self.assertIn(STAMP, text)
        self.assertIn('-Wincompatible-pointer-types\tsrc/town/new_fn.c\tnew_fn\t1\tnew_fn\n', text)

    def test_baselines_and_identities(self):
        self.refresh('proto', 'identities', write=True)
        self.assertEqual(json.loads(self.read(R.PROTO_BASELINE))['candidate_sites'],
                         ['new_fn::src/town/new_fn.c::include/town/old.h::arity'])
        row = self.jsonl(R.IDENTITIES)[0]
        self.assertEqual((row['contract'], row['contract_symbol'], row['symbol']),
                         ('void new_fn(void);', 'new_fn', 'func_80010000'))

    def test_unchanged_rows_keep_their_bytes(self):
        extra = '{"b": 1, "a": "src/town/caller.c"}'
        self.write(R.BRIDGES, self.read(R.BRIDGES) + extra + '\n')
        self.refresh('bridges', write=True)
        self.assertTrue(self.read(R.BRIDGES).endswith(extra + '\n'))

    def test_check_exit_code_and_idempotence(self):
        with redirect_stdout(io.StringIO()):
            self.assertEqual(R.main(['--root', str(self.root), '--check', '--only',
                                     'names,floors,bridges,accepted,proto,identities']), 1)
            self.assertEqual(R.main(['--root', str(self.root), '--write', '--only',
                                     'names,floors,bridges,accepted,proto,identities']), 0)
            self.assertEqual(R.main(['--root', str(self.root), '--check', '--only',
                                     'names,floors,bridges,accepted,proto,identities']), 0)


class ContractRefreshTests(unittest.TestCase):
    """--refresh-contract: a reviewed identity contract follows its header only while its parameters are unchanged."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        git(self.root, 'init', '-q')
        (self.root / 'config').mkdir()
        (self.root / 'config/names.tsv').write_text(HEADER)
        (self.root / 'src').mkdir()
        for name in 'abc':
            (self.root / f'src/{name}.c').write_text('#include "node.h"\n')
        self.header('void *alloc_node(s32 flags, Node **head);\nvoid *other(s32);\n')
        rows = [dict(contract='void *alloc_node(s32 flags, Node **head);', contract_file='include/node.h',
                     contract_symbol='alloc_node', file='src/a.c', symbol='func_80010000'),
                dict(contract='void *other(s32);', contract_file='include/node.h', contract_symbol='other',
                     file='src/b.c', symbol='func_80020000'),
                dict(contract='s32 gone(void);', contract_file='include/node.h', contract_symbol='gone',
                     file='src/c.c', symbol='func_80030000')]
        path = self.root / R.IDENTITIES
        path.parent.mkdir(parents=True)
        path.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'base')

    def tearDown(self):
        self.tmp.cleanup()

    def header(self, text):
        path = self.root / 'include/node.h'
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text('typedef struct Node Node;\ntypedef int s32;\n' + text)

    def refresh(self, contract, write=True):
        with redirect_stdout(io.StringIO()):
            r, _ = R.run(self.root, only=['identities'], write=write, refresh_contract=contract)
        return r, [json.loads(line) for line in (self.root / R.IDENTITIES).read_text().splitlines()]

    def test_a_retyped_return_is_refreshed_only_with_the_flag(self):
        self.header('Node *alloc_node(s32 flags, Node **list_head);\nvoid *other(s32);\n')
        _, rows = self.refresh(False)
        self.assertEqual(rows[0]['contract'], 'void *alloc_node(s32 flags, Node **head);')
        r, rows = self.refresh(True)
        self.assertEqual(rows[0]['contract'], 'Node *alloc_node(s32 flags, Node **list_head);')
        self.assertEqual(rows[1]['contract'], 'void *other(s32);')   # unchanged text: untouched
        # the symbol the header no longer declares is reported, not rewritten
        self.assertEqual([(u[0], u[2]) for u in r.unresolved], [('identities', 'gone')])
        self.assertEqual(rows[2]['contract'], 's32 gone(void);')
        _, again = self.refresh(True)
        self.assertEqual(again, rows)   # a fixpoint

    def test_a_changed_parameter_is_reported_not_rewritten(self):
        self.header('void *alloc_node(s32 flags, void **head);\nvoid *other(s32, s32);\n')
        r, rows = self.refresh(True)
        self.assertEqual(rows[0]['contract'], 'void *alloc_node(s32 flags, Node **head);')
        self.assertEqual(rows[1]['contract'], 'void *other(s32);')
        reasons = {u[2]: u[3] for u in r.unresolved}
        self.assertIn('parameters changed', reasons['alloc_node'])
        self.assertIn('parameters changed', reasons['other'])

    def test_a_repeated_declaration_is_reported(self):
        self.header('void *alloc_node(s32 flags, Node **head);\nNode *alloc_node(s32, Node **);\nvoid *other(s32);\n')
        r, rows = self.refresh(True)
        self.assertEqual(rows[0]['contract'], 'void *alloc_node(s32 flags, Node **head);')
        self.assertIn('2 declarations', {u[2]: u[3] for u in r.unresolved}['alloc_node'])


class DataFileTests(Fixture):
    def test_deleted_data_file_follows_its_tables_in_the_same_commit(self):
        self.write('src/town/tables.c', 'static u32 town_table[2] = { 1, 2 };\nu8 *town_cursor = 0;\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'tables')
        git(self.root, 'rm', '-q', 'src/town/tables.c')
        self.write('src/town/caller.c', self.read('src/town/caller.c') +
                   '\nstatic u32 town_table[2] = { 1, 2 };\nu8 *town_cursor = 0;\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'fold tables')
        r, _ = self.refresh('names')
        self.assertEqual(r.paths.resolve('src/town/tables.c')[:2], ('src/town/caller.c', 'its data moved'))


class DebtTests(Fixture):
    def test_dead_rows_drop_with_their_class_counts_and_renamed_rows_move(self):
        import debt_check as D
        row = lambda n: [10, {'<global>': [10, n]}]                       # one local extern each
        record = dict(schema_version=D.SCHEMA, classes=list(D.CLASSES),
                      by_class=dict(dict.fromkeys(D.CLASSES, 0), local_externs=6),
                      by_file={'src/town': {'old_fn.c': row(1), 'caller.c': row(2)},
                               'src/dungeon': {'piece_a.c': row(3)}},
                      bad_label_sites=[])
        self.write(R.DEBT, D.baseline_text(record))
        self.refresh('debt', write=True)
        data = json.loads(self.read(R.DEBT))
        self.assertEqual(data['by_file'], {'src/town': {'caller.c': row(2), 'new_fn.c': row(1)}})
        self.assertEqual(data['by_class']['local_externs'], 3)
        D.validate_baseline(data)


class ExactMoveDebtTests(unittest.TestCase):
    """LL8: a row-homed file moved exactly (a row of the move table, the same blob) keeps its debt row under its new
    path even though the path resolver answers by row id; a move with an edit is no exact move (row dropped as before)."""
    OLD, NEW = 'src/town/func_80001000.c', 'src/town/scene/set_flag.c'

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        git(self.root, 'init', '-q')

    def write(self, rel, text):
        path = self.root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def build(self, new_text):
        import debt_check as D
        row = lambda n: [10, {'<global>': [10, n]}]
        record = dict(schema_version=D.SCHEMA, classes=list(D.CLASSES),
                      by_class=dict(dict.fromkeys(D.CLASSES, 0), local_externs=3),
                      by_file={'src/town': {'func_80001000.c': row(2), 'kept.c': row(1)}}, bad_label_sites=[])
        self.write('ledger/rows.jsonl', json.dumps({'id': 'town/func_80001000', 'container': 'town',
                                                    'c_path': 'src/func_80001000.c'}) + '\n')
        self.write(self.OLD, 'extern int a;\n' + fn('set_flag'))
        self.write('src/town/kept.c', 'extern int b;\n' + fn('kept'))
        self.write('config/names.tsv', names_text([('0x80001000', 'func_80001000', 'set_flag', self.OLD + ': sets')]))
        self.write(R.DEBT, D.baseline_text(record))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'base')
        base = git(self.root, 'rev-parse', 'HEAD').strip()
        (self.root / self.NEW).parent.mkdir(parents=True, exist_ok=True)
        git(self.root, 'mv', self.OLD, self.NEW)
        self.write(self.NEW, new_text)
        self.write('ledger/layout.jsonl', json.dumps({'id': 'town/func_80001000', 'path': self.NEW}) + '\n')
        self.write('ledger/file_moves.tsv', 'old_path\tnew_path\n%s\t%s\n' % (self.OLD, self.NEW))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'move')
        return base, row

    def refresh(self, base):
        with redirect_stdout(io.StringIO()):
            return R.run(self.root, base=base, only=['debt'], write=True)

    def test_exact_move_keeps_its_row(self):
        import debt_check as D
        base, row = self.build('extern int a;\n' + fn('set_flag'))
        self.assertEqual(R.exact_moves(self.root, base), {self.OLD: self.NEW})
        self.assertEqual(R.Paths(self.root, R.Tree(self.root), None).resolve(self.OLD)[1], 'row id')
        self.refresh(base)
        data = json.loads((self.root / R.DEBT).read_text())
        self.assertEqual(data['by_file'], {'src/town': {'kept.c': row(1)}, 'src/town/scene': {'set_flag.c': row(2)}})
        self.assertEqual(data['by_class']['local_externs'], 3)
        D.validate_baseline(data)

    def test_move_with_an_edit_is_no_exact_move(self):
        base, row = self.build('extern int a;\n/* edited */\n' + fn('set_flag'))
        self.assertEqual(R.exact_moves(self.root, base), {})
        self.refresh(base)
        data = json.loads((self.root / R.DEBT).read_text())
        self.assertEqual(data['by_file'], {'src/town': {'kept.c': row(1)}})
        self.assertEqual(data['by_class']['local_externs'], 1)


class UnionTests(Fixture):
    def test_union_id_moves_with_its_header_everywhere(self):
        self.write('include/town/old_view.h', 'typedef union { s16 s; u16 u; } V;\n')
        rid = 'include/town/old_view.h::V.x'
        self.write(R.UNIONS, json.dumps(dict(id=rid, file='include/town/old_view.h', owner='V', path='x',
                                             retired_to_cast=[], example_sites={'s': ['src/town/old_fn.c:4']},
                                             evidence='read by old_fn'), sort_keys=True) + '\n')
        self.write(R.UNION_BASELINE, json.dumps(dict(count=1, ids=[rid], reason='r', schema=1), indent=1) + '\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'union')
        git(self.root, 'mv', 'include/town/old_view.h', 'include/town/view.h')
        git(self.root, 'commit', '-qm', 'rename header')
        self.refresh('unions', write=True)
        row = self.jsonl(R.UNIONS)[0]
        self.assertEqual((row['id'], row['file'], row['owner'], row['path']),
                         ('include/town/view.h::V.x', 'include/town/view.h', 'V', 'x'))
        self.assertEqual(row['example_sites'], {'s': ['src/town/new_fn.c:4']})    # `{`: an unchanged line
        self.assertEqual(row['evidence'], 'read by new_fn')
        self.assertEqual(json.loads(self.read(R.UNION_BASELINE))['ids'], ['include/town/view.h::V.x'])


class UnionLineTests(Fixture):
    """A row's `line` is the `union` keyword of its definition: found again from the id, never guessed."""

    HEADER = ('/* one */\n/* two */\n'
              'typedef struct Rec {\n'
              '    int a;\n'
              '    union { s16 s; u16 u; } view;\n'
              '    struct {\n'
              '        union { s32 w; u8 b; } deep;\n'
              '    } inner;\n'
              '} Rec;\n'
              'union { int i; float f; } first;\n'
              'union { int i; float f; } first;\n')

    def row(self, rid, line, status='proven', file='include/town/rec.h'):
        owner, _, path = rid.split('::')[1].partition('.')
        return dict(id=rid, file=file, line=line, owner=owner, path=path, status=status, evidence='e',
                    members=[], retired_to_cast=[])

    def rows(self, *rows):
        self.write(R.UNIONS, ''.join(json.dumps(r, sort_keys=True) + '\n' for r in rows))

    def run_main(self, *args):
        out = io.StringIO()
        with redirect_stdout(out):
            code = R.main(['--root', str(self.root), '--only', 'unions', '--no-history', *args])
        return code, out.getvalue()

    def test_moved_unchanged_unlocatable_and_nested(self):
        self.write('include/town/rec.h', self.HEADER)
        h = 'include/town/rec.h::'
        rows = [self.row(h + 'Rec.view', 2),                 # moved: the union is on line 5
                self.row(h + 'inner.deep', 7),               # nested member union: unchanged
                self.row(h + 'Rec.first', 9),                # the first of a repeated id: moved to 10
                self.row(h + 'Rec.first#2', 11),             # the repeat: unchanged
                self.row(h + 'Rec.gone', 4, 'unproven'),     # not defined here: left, reported
                self.row(h + 'Rec.old', 4, 'retired'),       # retired: left, counted
                self.row('include/town/nofile.h::X.y', 3, 'proven', 'include/town/nofile.h')]
        rows[2]['id'] = h + 'first.first'
        rows[3]['id'] = h + 'first.first#2'
        self.rows(*rows)
        before = self.read(R.UNIONS)
        code, out = self.run_main('--check')
        self.assertEqual(code, 1)
        self.assertIn('union line (proven): line 2 -> line 5', out)
        self.assertEqual(self.read(R.UNIONS), before)       # --check writes nothing
        r, _ = self.refresh('unions', write=True)
        got = {row['id'].split('::')[1]: row for row in self.jsonl(R.UNIONS)}
        self.assertEqual({k: v['line'] for k, v in got.items()},
                         {'Rec.view': 5, 'inner.deep': 7, 'first.first': 10, 'first.first#2': 11, 'Rec.gone': 4,
                          'Rec.old': 4, 'X.y': 3})
        old = {row['id']: row for row in map(json.loads, before.splitlines())}
        for row in self.jsonl(R.UNIONS):                    # only `line` is ever rewritten
            self.assertEqual({k: v for k, v in row.items() if k != 'line'},
                             {k: v for k, v in old[row['id']].items() if k != 'line'})
        unresolved = {u[1]: u[3] for u in r.unresolved if u[0] == 'unions'}
        self.assertIn(h + 'Rec.gone', unresolved)
        self.assertIn('include/town/nofile.h::X.y', unresolved)
        self.assertIn('retired rows', ' '.join(u[2] for u in r.unresolved))
        self.assertNotIn(h + 'Rec.view', unresolved)

    def test_a_second_run_is_clean(self):
        self.write('include/town/rec.h', self.HEADER)
        self.rows(self.row('include/town/rec.h::Rec.view', 2))
        self.refresh('unions', write=True)
        code, out = self.run_main('--check')
        self.assertEqual(code, 0)
        self.assertIn('changes: none', out)


class UnionCastTests(Fixture):
    """--base: retired_to_cast entries follow their cast inside the function that held it at the batch start."""

    BASE = ('#include "common.h"\n\nvoid walk(Half *h, Spell *s)\n{\n    s->a = (u16)h[0] + 1;\n'
            '    s->b = (u16)h[1];\n    s->c = (u16)h[2];\n    s->d = (s16)h[3];\n}\n')

    def row(self, entries):
        return json.dumps(dict(id='include/town/half.h::Half.x', file='include/town/half.h', owner='Half', path='x',
                               retired_to_cast=entries, evidence='e'), sort_keys=True) + '\n'

    def start(self, entries, head):
        self.write('include/town/half.h', 'typedef s16 Half;\n')
        self.write('src/town/walk.c', self.BASE)
        self.write(R.UNIONS, self.row(entries))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'batch start')
        base = git(self.root, 'rev-parse', 'HEAD').strip()
        self.write('src/town/walk.c', head)
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'batch')
        return base

    def casts(self, base):
        self.refresh('unions', write=True, base=base)
        return self.jsonl(R.UNIONS)[0]['retired_to_cast']

    def test_witness_follows_the_renamed_operand_across_lines(self):
        old = '    s->a = (u16)h[0] + 1;'
        current = '    s->a = (u16)(h[0]\n        .vx) + 1;'
        base = self.start(['src/town/walk.c:5 (u16)'], self.BASE.replace(old, current))
        self.write(R.CAST_WITNESSES,
                   'union_id\tfile\tfunction\tcast\tmember\tspan\tanchor\n'
                   'include/town/half.h::Half.x\tsrc/town/walk.c\twalk\t(u16)\tvx\t2\ts->a = (u16)\n')
        self.assertEqual(self.casts(base), ['src/town/walk.c:5,2 (u16) of vx'])
        _, files = self.refresh('unions', base=base)
        self.assertFalse(files.changed())

    def test_cast_moved_one_line_follows(self):
        base = self.start(['src/town/walk.c:8 (s16)'],
                          self.BASE.replace('#include "common.h"\n', '#include "common.h"\n#include "town/half.h"\n'))
        self.assertEqual(self.casts(base), ['src/town/walk.c:9 (s16)'])

    def test_structured_cast_and_text_citations_follow_their_lines(self):
        entry = {'site': 'src/town/walk.c:6', 'cast': '(u16)', 'from': 'half', 'to': 'value'}
        base = self.start([entry, 'src/town/walk.c:8 (s16)'],
                          self.BASE.replace('#include "common.h"\n', '#include "common.h"\n#include "town/half.h"\n'))
        expected = [dict(entry, site='src/town/walk.c:7'), 'src/town/walk.c:9 (s16)']
        self.assertEqual(self.casts(base), expected)
        self.assertEqual(self.casts(base), expected)

    def test_several_identical_casts_pair_in_order(self):
        # every (u16) line moves down one; the line an old number now names still holds a (u16), so a check of the
        # cited line alone would keep the wrong one
        base = self.start(['src/town/walk.c:5 (u16)', 'src/town/walk.c:6 (u16)', 'src/town/walk.c:7 (u16)'],
                          self.BASE.replace('#include "common.h"\n', '#include "common.h"\n#include "town/half.h"\n'))
        self.assertEqual(self.casts(base), ['src/town/walk.c:6 (u16)', 'src/town/walk.c:7 (u16)',
                                            'src/town/walk.c:8 (u16)'])

    def test_cast_really_gone_is_marked(self):
        base = self.start(['src/town/walk.c:6 (u16)', 'src/town/walk.c:8 (s16)'],
                          self.BASE.replace('(s16)h[3]', 'h[3]'))
        self.assertEqual(self.casts(base), ['src/town/walk.c:6 (u16)', 'src/town/walk.c (s16) (cast gone)'])

    def test_carry_is_a_fixpoint_after_the_commit(self):
        base = self.start(['src/town/walk.c:6 (u16)'],
                          self.BASE.replace('#include "common.h"\n', '#include "common.h"\n\n'))
        args = ['--root', str(self.root), '--only', 'unions', '--base', base]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(R.main(args + ['--check']), 1)
            self.assertEqual(R.main(args + ['--write']), 0)
            git(self.root, 'add', '-A')
            git(self.root, 'commit', '-qm', 'refresh')
            self.assertEqual(R.main(args + ['--check']), 0)
        self.assertEqual(self.jsonl(R.UNIONS)[0]['retired_to_cast'], ['src/town/walk.c:7 (u16)'])

    # a line holding two identical casts, with a line deleted above them all
    TWO = ('#include "common.h"\n\nvoid walk(Half *h, Spell *s)\n{\n    s->a = (u16)h[0] + 1;\n'
           '    s->b = (u16)h[1];\n    s->c = (u16)h[2] + (u16)h[3];\n    s->d = (u16)h[4];\n}\n')
    TWO_HEAD = TWO.replace('#include "common.h"\n\n', '#include "common.h"\n')
    TWO_ENTRIES = ['src/town/walk.c:5 (u16)', 'src/town/walk.c:6 (u16)', 'src/town/walk.c:7 (u16)',
                   'src/town/walk.c:8 (u16)']
    TWO_CARRIED = ['src/town/walk.c:4 (u16)', 'src/town/walk.c:5 (u16)', 'src/town/walk.c:6 (u16)',
                   'src/town/walk.c:7 (u16)']

    def start_two(self, entries, head_entries=None):
        self.write('include/town/half.h', 'typedef s16 Half;\n')
        self.write('src/town/walk.c', self.TWO)
        self.write(R.UNIONS, self.row(entries))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'batch start')
        base = git(self.root, 'rev-parse', 'HEAD').strip()
        self.write('src/town/walk.c', self.TWO_HEAD)
        if head_entries is not None:
            self.write(R.UNIONS, self.row(head_entries))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'batch')
        return base

    def test_line_with_two_identical_casts_cited_once_follows_its_line(self):
        base = self.start_two(self.TWO_ENTRIES)
        self.assertEqual(self.casts(base), self.TWO_CARRIED)

    def test_write_then_check_is_clean_with_two_casts_on_a_line(self):
        base = self.start_two(self.TWO_ENTRIES)
        args = ['--root', str(self.root), '--only', 'unions', '--base', base]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(R.main(args + ['--write']), 0)
            git(self.root, 'add', '-A')
            git(self.root, 'commit', '-qm', 'refresh')
            self.assertEqual(R.main(args + ['--check']), 0)
        self.assertEqual(self.jsonl(R.UNIONS)[0]['retired_to_cast'], self.TWO_CARRIED)

    def test_already_correct_entries_are_not_moved(self):
        # the row already holds the carried citations; :5 and :6 equal BASE citations but are correct as they stand
        base = self.start_two(self.TWO_ENTRIES, self.TWO_CARRIED)
        self.assertEqual(self.casts(base), self.TWO_CARRIED)

    # a second function in the same file, holding the same cast
    RUN = '\nvoid run(Half *h, Spell *s)\n{\n    s->e = (u16)h[5];\n    s->f = (u16)h[6];\n}\n'
    SHIFTED = '#include "common.h"\n#include "town/half.h"\n'      # one line inserted above everything

    def start_text(self, base_text, head_text, entries, head_entries=None):
        self.write('include/town/half.h', 'typedef s16 Half;\n')
        self.write('src/town/walk.c', base_text)
        self.write(R.UNIONS, self.row(entries))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'batch start')
        base = git(self.root, 'rev-parse', 'HEAD').strip()
        self.write('src/town/walk.c', head_text)
        if head_entries is not None:
            self.write(R.UNIONS, self.row(head_entries))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'batch')
        return base

    def assert_write_then_check(self, base, expected):
        args = ['--root', str(self.root), '--only', 'unions', '--base', base]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(R.main(args + ['--write']), 0)
            git(self.root, 'add', '-A')
            git(self.root, 'commit', '-qm', 'refresh', '--allow-empty')
            self.assertEqual(R.main(args + ['--check']), 0)
            self.assertEqual(R.main(args + ['--write']), 0)
        self.assertEqual(self.jsonl(R.UNIONS)[0]['retired_to_cast'], expected)
        self.assertEqual(git(self.root, 'status', '--short'), '')

    def site(self, line):
        return f'src/town/walk.c:{line} (u16)'

    def test_lane_entry_in_a_shifted_file_does_not_stop_the_carry(self):
        # BASE :5 and :6; a line goes in at the top and a lane cites a new site at HEAD's :9. :6 equals the carried
        # target of :5, but the row still holds :5, so the group was never carried
        base = self.start_text(self.TWO, self.TWO.replace('#include "common.h"\n', self.SHIFTED),
                               [self.site(5), self.site(6)], [self.site(5), self.site(6), self.site(9)])
        self.assertEqual(self.casts(base), [self.site(6), self.site(7), self.site(9)])

    def test_lane_entry_in_a_shifted_file_write_then_check_is_clean(self):
        base = self.start_text(self.TWO, self.TWO.replace('#include "common.h"\n', self.SHIFTED),
                               [self.site(5), self.site(6)], [self.site(5), self.site(6), self.site(9)])
        self.assert_write_then_check(base, [self.site(6), self.site(7), self.site(9)])

    def test_same_cast_in_a_second_function_is_carried_on_its_own(self):
        # walk() :5 :6 and run() :13 at BASE; a lane adds run()'s other cast at HEAD's :15
        text = self.TWO + self.RUN
        base = self.start_text(text, text.replace('#include "common.h"\n', self.SHIFTED),
                               [self.site(5), self.site(6), self.site(13)],
                               [self.site(5), self.site(6), self.site(13), self.site(15)])
        self.assertEqual(self.casts(base), [self.site(6), self.site(7), self.site(14), self.site(15)])

    def test_lane_entry_in_a_second_function_does_not_stop_the_first(self):
        text = self.TWO + self.RUN
        base = self.start_text(text, text.replace('#include "common.h"\n', self.SHIFTED),
                               [self.site(5), self.site(6)], [self.site(5), self.site(6), self.site(15)])
        self.assert_write_then_check(base, [self.site(6), self.site(7), self.site(15)])

    def test_two_identical_casts_on_one_line_cited_twice(self):
        base = self.start_two([self.site(7), self.site(7), self.site(8)])
        self.assert_write_then_check(base, [self.site(6), self.site(6), self.site(7)])

    def test_two_casts_on_a_line_cited_twice_when_another_cast_goes(self):
        # the function loses a (u16) line, so the lines are paired by position; both citations of the two-cast line
        # stay on it
        base = self.start_text(self.TWO, self.TWO_HEAD.replace('(u16)h[0]', 'h[0]'),
                               [self.site(7), self.site(7), self.site(8)])
        self.assert_write_then_check(base, [self.site(6), self.site(6), self.site(7)])

    def test_partly_carried_row_carries_the_rest(self):
        # :5 and :6 were carried by hand (to :4 and :5); :7 and :8 still need to move
        base = self.start_two(self.TWO_ENTRIES, [self.site(4), self.site(5), self.site(7), self.site(8)])
        self.assert_write_then_check(base, self.TWO_CARRIED)

    def test_carried_row_is_left_alone_after_a_second_write(self):
        # the TransformHalf shape: the row is already carried, and two carried entries equal BASE citations
        base = self.start_two(self.TWO_ENTRIES, self.TWO_CARRIED)
        self.assert_write_then_check(base, self.TWO_CARRIED)


class UnionCastObjectTests(Fixture):
    """--base: a carried cast stays on its object.  The create_randomized_source_effect shape: one routine reads
    `z.unk_0A` through two pointers; the cited cast on one of them goes and a same-text cast of the same member on
    the other stays: the entry is not moved onto it."""

    BASE = ('#include "common.h"\n\nvoid seq(Pos *position, Pos *work_base, s32 *out)\n{\n'
            '    out[0] = (s16)work_base->z.unk_0A;\n    out[1] = (s16)position->z.unk_0A;\n'
            '    out[2] = (s16)position->y.unk_06;\n}\n')
    ID = 'include/town/pos.h::parts_0A.unk_0A'

    def start(self, head):
        self.write('include/town/pos.h', 'typedef struct Pos { s32 x; s32 y; s32 z; } Pos;\n')
        self.write('src/town/walk.c', self.BASE)
        self.write(R.UNIONS, json.dumps(dict(id=self.ID, file='include/town/pos.h', owner='parts_0A', path='unk_0A',
                                             retired_to_cast=['src/town/walk.c:6 (s16)'], evidence='e'),
                                        sort_keys=True) + '\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'batch start')
        base = git(self.root, 'rev-parse', 'HEAD').strip()
        self.write('src/town/walk.c', head)
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'batch')
        return base

    def casts(self, base):
        r, _ = self.refresh('unions', write=True, base=base)
        return self.jsonl(R.UNIONS)[0]['retired_to_cast'], r

    def test_another_objects_cast_is_not_adopted(self):
        # the other pointer's cast passes the field rule (same member name): the entry is neither moved onto it nor
        # marked gone; it stays stale and is reported
        base = self.start(self.BASE.replace('(s16)position->', 'position->'))
        casts, r = self.casts(base)
        self.assertEqual(casts, ['src/town/walk.c:6 (s16)'])
        reasons = [reason for _, where, _, reason in r.unresolved if where == self.ID]
        self.assertTrue(any('only on other objects' in x for x in reasons), r.unresolved)

    def test_a_renamed_pointer_in_a_shifted_file_is_carried(self):
        # a formal renamed with its retype and a line inserted above: as many (s16) casts as at BASE, paired in order
        base = self.start(self.BASE.replace('#include "common.h"\n', '#include "common.h"\n#include "town/pos.h"\n')
                          .replace('position', 'pos'))
        casts, r = self.casts(base)
        self.assertEqual(casts, ['src/town/walk.c:7 (s16)'])
        self.assertEqual([u for u in r.unresolved if u[1] == self.ID], [])

    def test_another_member_of_the_same_object_is_not_adopted(self):
        # the object keeps one (s16) on another member: counts differ, and no cast of the cited operand is left
        base = self.start(self.BASE.replace('(s16)position->z', 'position->z')
                          .replace('(s16)work_base', 'work_base'))
        casts, r = self.casts(base)
        self.assertEqual(casts, ['src/town/walk.c (s16) (cast gone)'])
        self.assertTrue(any(where == self.ID and 'cited operand' in reason for _, where, _, reason in r.unresolved),
                        r.unresolved)

    def test_the_objects_own_cast_follows_its_line(self):
        base = self.start(self.BASE.replace('#include "common.h"\n', '#include "common.h"\n#include "town/pos.h"\n')
                          .replace('(s16)work_base', 'work_base'))
        casts, _ = self.casts(base)
        self.assertEqual(casts, ['src/town/walk.c:7 (s16)'])


class SharedAddressTests(unittest.TestCase):
    """Images share addresses and config/names.tsv has no image column: a cited old name follows a rename
    recorded for that name, never the other images' functions at the same address."""

    ADDR = ('0x80158894', 'func_80158894')
    OTHER = ('0x8014c894', 'func_8014C894')

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        git(self.root, 'init', '-q')
        for rel, name in (('src/nyuel/spawn_nyuel.c', 'nyuel_slot_c'), ('src/viper/spawn_viper.c', 'viper_slot_c'),
                          ('src/nyuel/spawn_nyuel_a.c', 'nyuel_slot_a'), ('src/other/note.c', 'note')):
            self.write(rel, fn(name))
        self.write('config/names.tsv', names_text([
            (*self.ADDR, 'nyuel_slot_c', 'src/nyuel/spawn_nyuel.c: Nyuel (not viper_slot_c, another function at '
             'this address)'),
            (*self.ADDR, 'viper_slot_c', 'src/viper/spawn_viper.c: Viper (not nyuel_slot_c, another function at '
             'this address)'),
            (*self.OTHER, 'nyuel_slot_a', 'src/nyuel/spawn_nyuel_a.c: copy of Nyuel'),
            ('0x80000000', 'func_80000000', 'note', 'src/other/note.c: calls nyuel_slot_c and viper_slot_c'),
        ]))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'base')

    def tearDown(self):
        self.tmp.cleanup()

    def write(self, rel, text):
        path = self.root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def rename(self, clauses):
        for rel, name in (('src/nyuel/spawn_nyuel.c', 'spawn_nyuel'), ('src/viper/spawn_viper.c', 'spawn_viper'),
                          ('src/nyuel/spawn_nyuel_a.c', 'spawn_nyuel')):
            self.write(rel, fn(name))
        self.write('config/names.tsv', names_text([
            (*self.ADDR, 'spawn_nyuel', 'src/nyuel/spawn_nyuel.c: Nyuel (not viper_slot_c, another function at '
             'this address)' + (' (renamed from nyuel_slot_c)' if clauses else '')),
            (*self.ADDR, 'spawn_viper', 'src/viper/spawn_viper.c: Viper (not nyuel_slot_c, another function at '
             'this address)' + (' (renamed from viper_slot_c)' if clauses else '')),
            (*self.OTHER, 'spawn_nyuel', 'src/nyuel/spawn_nyuel_a.c: copy of Nyuel'
             + (' (renamed from nyuel_slot_a)' if clauses else '')),
            ('0x80000000', 'func_80000000', 'note', 'src/other/note.c: calls nyuel_slot_c and viper_slot_c'),
        ]))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'rename')

    def rows_now(self):
        out = {}
        for line in (self.root / R.NAMES).read_text().splitlines():
            cols = line.split('\t')
            if len(cols) == 4:
                out[(cols[0], cols[2])] = cols[3]
        return out

    def refresh(self, write=True):
        with redirect_stdout(io.StringIO()):
            return R.run(self.root, only=['names'], write=write)

    def test_images_sharing_an_address_keep_each_others_citations_without_a_rename_record(self):
        self.rename(clauses=False)
        before = (self.root / R.NAMES).read_text()
        r, _ = self.refresh()
        self.assertEqual((self.root / R.NAMES).read_text(), before)       # nothing wrongly respelled
        self.assertEqual(r.changes, [])
        self.assertTrue(any(value == 'viper_slot_c' and 'image unknown' in reason
                            for _, _, value, reason in r.unresolved), r.unresolved)
        self.assertTrue(any(value == 'nyuel_slot_c' for _, _, value, _ in r.unresolved))
        # the citing row's own file must not pick the row's own function for the other image's old name
        self.assertIsNone(r.names.resolve('viper_slot_c', ['src/nyuel/spawn_nyuel.c'])[0])

    def test_recorded_renames_follow_per_name_at_a_shared_address(self):
        self.rename(clauses=True)
        r, _ = self.refresh()
        rows = self.rows_now()
        self.assertIn('(not spawn_viper, another', rows[(self.ADDR[0], 'spawn_nyuel')])
        self.assertIn('(not spawn_nyuel, another', rows[(self.ADDR[0], 'spawn_viper')])
        self.assertIn('calls spawn_nyuel and spawn_viper', rows[('0x80000000', 'note')])
        self.assertEqual(r.unresolved, [])

    def test_copy_family_renamed_to_one_name_citations_follow_the_name(self):
        self.rename(clauses=True)
        text = (self.root / R.NAMES).read_text() + '\t'.join(
            ('0x80000100', 'func_80000100', 'noter', 'src/other/note.c: see nyuel_slot_a, a copy')) + '\n'
        (self.root / R.NAMES).write_text(text)
        r, _ = self.refresh()
        self.assertEqual(self.rows_now()[('0x80000100', 'noter')], 'src/other/note.c: see spawn_nyuel, a copy')
        self.assertNotIn('spawn_viper', self.rows_now()[('0x80000100', 'noter')])

    def test_one_old_name_split_across_images_still_narrows_by_cited_file(self):
        # shared_name left the address once and arrived as one name per image: the old name meant both
        self.write('config/names.tsv', names_text([
            (*self.ADDR, 'shared_name', 'src/nyuel/spawn_nyuel.c: the only one')]))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'one name')
        self.write('config/names.tsv', names_text([
            (*self.ADDR, 'spawn_nyuel', 'src/nyuel/spawn_nyuel.c: Nyuel; previously shared_name'),
            (*self.ADDR, 'spawn_viper', 'src/viper/spawn_viper.c: Viper')]))
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'split')
        self.write('src/nyuel/spawn_nyuel.c', fn('spawn_nyuel'))
        self.write('src/viper/spawn_viper.c', fn('spawn_viper'))
        r, _ = self.refresh(write=False)
        self.assertIsNone(r.names.resolve('shared_name')[0])                       # two images: files decide
        self.assertEqual(r.names.resolve('shared_name', ['src/viper/spawn_viper.c']), ('spawn_viper', None))


class NoHistoryTests(Fixture):
    def test_head_table_only(self):
        r = R.Refresher(self.root, history=False)
        self.assertFalse(r.names.history)
        self.assertEqual(r.names.resolve('old_fn'), ('new_fn', None))      # from `(renamed from old_fn)`
        self.assertEqual(r.paths.resolve('src/town/old_fn.c')[0], None)


if __name__ == '__main__':
    unittest.main()
