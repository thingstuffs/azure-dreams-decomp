import csv
import gzip
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'headers'))
import home_sweep as H  # noqa: E402


def header(content, guard='API_H'):
    return f'#ifndef {guard}\n#define {guard}\n{content}#endif\n'


class Tree(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def write(self, files):
        for rel, text in files.items():
            p = self.root / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text)

    def census(self, rows):
        d = self.root / 'census'
        d.mkdir(exist_ok=True)
        with gzip.open(d / 'units.tsv.gz', 'wt', newline='') as fh:
            w = csv.writer(fh, delimiter='\t', lineterminator='\n')
            w.writerow(('clause', 'name', 'file', 'state', 'class', 'all_classes'))
            for r in rows:
                w.writerow(r)
        return d

    def git(self, *args):
        return subprocess.run(['git', '-c', 'user.name=t', '-c', 'user.email=t@t', *args], cwd=self.root,
                              check=True, capture_output=True, text=True).stdout.strip()

    def wrappers(self):
        """A directory holding stand-ins for the worker wrappers (prove only checks rcompare is there)."""
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        for name in ('rcompare', 'rcheck'):
            (Path(tmp.name) / name).write_text('exit 75\n')
        return tmp.name


class Pure(unittest.TestCase):
    def test_owning_folder_and_membership(self):
        self.assertEqual(H.owning_folder('src/dungeon/effect/a.c'), 'src/dungeon/effect')
        self.assertEqual(H.owning_folder('include/engine/audio.h'), 'src/engine/audio')
        self.assertTrue(H.in_folder('src/engine/audio', 'include/engine/audio.h'))
        self.assertTrue(H.in_folder('src/engine/audio', 'src/engine/audio/x.c'))
        self.assertTrue(H.in_folder('src/engine/audio', 'include/engine/audio/x.h'))
        self.assertFalse(H.in_folder('src/engine/audio', 'include/engine/audiox.h'))
        self.assertFalse(H.in_folder('src/engine/audio', 'src/engine/node/a.c'))

    def test_window(self):
        self.assertTrue(H.window_match([], 'src/x'))
        self.assertTrue(H.window_match(['src/dungeon/effect*'], 'src/dungeon/effect/particle'))
        self.assertTrue(H.window_match(['src/engine/*'], 'src/engine/audio'))
        self.assertFalse(H.window_match(['src/engine/*'], 'src/dungeon/item'))

    def test_homing_class_order_and_disagree(self):
        row = dict(classes=['several_signatures', 'local_redeclaration'])
        self.assertEqual(H.homing_class(row), 'local_redeclaration')


class LayoutTest(Tree):
    def test_existing_path_is_kept_and_unknown_old_path_passes_through(self):
        self.write({'src/a.c': ''})
        table = self.root / 't.tsv'
        table.write_text('file\tsource_layout_id\n')
        lay = H.Layout(self.root, table)
        self.assertEqual(lay.resolve('src/a.c'), 'src/a.c')
        self.assertEqual(lay.resolve('src/gone.c'), 'src/gone.c')

    def test_old_path_follows_the_tree_move_table_through_chains(self):
        self.write({'src/town/scene/set_flag.c': '',
                    'ledger/file_moves.tsv': 'old_path\tnew_path\nsrc/town/func_80001000.c\tsrc/town/set_flag.c\n'
                                             'src/town/set_flag.c\tsrc/town/scene/set_flag.c\n'})
        lay = H.Layout(self.root)
        self.assertEqual(lay.resolve('src/town/func_80001000.c'), 'src/town/scene/set_flag.c')
        self.assertEqual(lay.resolve('src/town/set_flag.c'), 'src/town/scene/set_flag.c')


class RemoteTest(Tree):
    def test_prove_needs_the_wrapper_directory(self):
        self.write({'src/a.c': 'int a;\n'})
        self.git('init', '-q')
        self.git('add', '-A')
        self.git('commit', '-q', '-m', 'base')
        out = self.root / 'out'
        out.mkdir()
        (out / 'commits.tsv').write_text('name\tcommit\tfiles\tdepends\tnote\n')
        env = H.os.environ.pop(H.REMOTE_ENV, None)
        try:
            with self.assertRaises(SystemExit) as e:
                H.main(['prove', '--root', str(self.root), '--out', str(out), '--base', 'HEAD'])
            self.assertIn('--remote DIR', str(e.exception))
        finally:
            if env is not None:
                H.os.environ[H.REMOTE_ENV] = env


class ApplyTest(Tree):
    def test_one_commit_per_name_and_local_copy_replaced_by_include(self):
        self.write({
            'include/town/menu.h': header('void open_menu(int);\nvoid close_menu(int);\n', 'TOWN_MENU_H'),
            'src/town/menu/menu.c': '#include "town/menu.h"\nvoid open_menu(int a) {}\nvoid close_menu(int a) {}\n',
            'src/dungeon/user.c': '#include "common.h"\nextern void open_menu(int);\nextern void close_menu(int);\n'
                                  'void use(void) { open_menu(1); close_menu(2); }\n',
            'include/common.h': header('', 'COMMON_H'),
        })
        census = self.census([
            ('prototype', 'open_menu', 'src/town/menu/menu.c', 'NOT', 'local_redeclaration', 'local_redeclaration'),
            ('prototype', 'close_menu', 'src/town/menu/menu.c', 'NOT', 'local_redeclaration', 'local_redeclaration'),
        ])
        self.git('init', '-q')
        self.git('add', '-A')
        self.git('commit', '-q', '-m', 'base')
        base = self.git('rev-parse', 'HEAD')
        out = self.root / 'out'
        rc = H.main(['apply', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', str(out),
                     '--expect-head', base[:10]])
        self.assertEqual(rc, 0)
        log = self.git('log', '--format=%s', base + '..HEAD').splitlines()
        self.assertEqual(sorted(log), ['home close_menu: local_redeclaration (cross-folder)',
                                       'home open_menu: local_redeclaration (cross-folder)'])
        user = (self.root / 'src/dungeon/user.c').read_text()
        self.assertNotIn('extern', user)
        self.assertEqual(user.count('#include "town/menu.h"'), 1)
        commits = H.read_tsv_gz(out / 'commits.tsv')
        first, second = [c for c in commits if c['commit']]
        self.assertEqual(second['depends'], first['name'])     # it relies on the include the first one added
        wl = H.read_tsv_gz(out / 'worklist.tsv')
        self.assertEqual({r['status'] for r in wl}, {'applied'})
        claims = H.read_tsv_gz(out / 'sweep_claims.tsv')
        self.assertIn('src/dungeon/user.c', {c['file'] for c in claims})
        # drift: a second run refuses a stale HEAD
        with self.assertRaises(SystemExit):
            H.main(['apply', '--root', str(self.root), '--census', str(census), '--codemap', '',
                    '--out', str(out), '--expect-head', base[:10]])

    def test_window_and_exclusion(self):
        self.write({
            'include/town/menu.h': header('void open_menu(int);\n', 'TOWN_MENU_H'),
            'src/town/menu/menu.c': '#include "town/menu.h"\nvoid open_menu(int a) {}\n',
            'src/dungeon/user.c': 'extern void open_menu(int);\nvoid use(void) { open_menu(1); }\n',
        })
        census = self.census([('prototype', 'open_menu', 'src/town/menu/menu.c', 'NOT', 'local_redeclaration',
                               'local_redeclaration')])
        out = self.root / 'out'
        H.main(['worklist', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', str(out),
                '--only-folders', 'src/dungeon/*'])
        self.assertEqual(H.read_tsv_gz(out / 'worklist.tsv')[0]['status'], 'outside_window')
        ex = self.root / 'ex.txt'
        ex.write_text('src/dungeon/user.c\n')
        H.main(['worklist', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', str(out),
                '--exclude-files', str(ex)])
        self.assertEqual(H.read_tsv_gz(out / 'worklist.tsv')[0]['status'], 'excluded')

    def test_disagreeing_rows_are_not_homing(self):
        self.write({'src/a/a.c': 'void f(int x) {}\n', 'include/a.h': header('void f(int);\n')})
        census = self.census([('prototype', 'f', 'src/a/a.c', 'NOT', 'several_signatures',
                               'several_signatures+local_redeclaration')])
        out = self.root / 'out'
        H.main(['worklist', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', str(out)])
        self.assertEqual([r['name'] for r in H.read_tsv_gz(out / 'disagree.tsv')], ['f'])
        self.assertEqual(H.read_tsv_gz(out / 'worklist.tsv'), [])


class ProveTest(Tree):
    def test_blamed_name_reverted_others_kept_and_loop_ends_clean(self):
        self.write({
            'include/common.h': header('', 'COMMON_H'),
            'include/town/menu.h': header('void open_menu(int);\n', 'TOWN_MENU_H'),
            'include/dungeon/map.h': header('void draw_map(int);\n', 'DUNGEON_MAP_H'),
            'src/town/menu/menu.c': '#include "town/menu.h"\nvoid open_menu(int a) {}\n',
            'src/dungeon/map/map.c': '#include "dungeon/map.h"\nvoid draw_map(int a) {}\n',
            'src/frontend/a.c': '#include "common.h"\nextern void open_menu(int);\nvoid a(void) { open_menu(1); }\n',
            'src/frontend/b.c': '#include "common.h"\nextern void draw_map(int);\nvoid b(void) { draw_map(1); }\n',
        })
        census = self.census([
            ('prototype', 'open_menu', 'src/town/menu/menu.c', 'NOT', 'local_redeclaration', 'local_redeclaration'),
            ('prototype', 'draw_map', 'src/dungeon/map/map.c', 'NOT', 'local_redeclaration', 'local_redeclaration')])
        self.git('init', '-q')
        self.git('add', '-A')
        self.git('commit', '-q', '-m', 'base')
        base = self.git('rev-parse', 'HEAD')
        out = self.root / 'out'
        H.main(['apply', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', str(out),
                '--expect-head', base])
        calls = []

        def fake_remote(root, rt_args, log, check=False, remote=None):
            calls.append(rt_args)
            if len(calls) == 1:     # round 1: a.c changed (open_menu's file)
                res = Path(rt_args[rt_args.index('--results') + 1])
                res.parent.mkdir(parents=True, exist_ok=True)
                res.write_text('{"source": "src/frontend/a.c", "raw_equal": false, "canonical_object_equal": false,'
                               ' "canonical_assembly_equal": false}\n{"source": "src/frontend/b.c", "raw_equal": true,'
                               ' "canonical_object_equal": true, "canonical_assembly_equal": true}\n')
                return 1
            return 0
        real, H.run_remote = H.run_remote, fake_remote
        try:
            rc = H.main(['prove', '--root', str(self.root), '--out', str(out), '--base', base,
                         '--remote', self.wrappers()])
        finally:
            H.run_remote = real
        self.assertEqual(rc, 0)
        self.assertEqual(len(calls), 2)
        refused = H.read_tsv_gz(out / 'refused.tsv')
        self.assertEqual([(r['name'], r['diff_class']) for r in refused], [('open_menu', 'assembly_differs')])
        self.assertIn('extern void open_menu(int);', (self.root / 'src/frontend/a.c').read_text())
        self.assertNotIn('extern', (self.root / 'src/frontend/b.c').read_text())
        # a re-plan skips the refused name
        H.main(['worklist', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', str(out),
                '--refused', str(out / 'refused.tsv')])
        st = {r['name']: r['status'] for r in H.read_tsv_gz(out / 'worklist.tsv')}
        self.assertEqual(st['open_menu'], 'refused_before')

    def test_collateral_goes_to_retry_and_is_proven_again_after_reapply(self):
        self.write({
            'include/aa.h': header('void alpha(int);\n', 'AA_H'),
            'include/bb.h': header('void beta(int);\n', 'BB_H'),
            'src/aa/a.c': '#include "aa.h"\nvoid alpha(int a) {}\n',
            'src/bb/b.c': '#include "bb.h"\nvoid beta(int a) {}\n',
            'src/cc/x.c': 'extern void alpha(int);\nextern void beta(int);\nvoid x(void) { alpha(1); beta(2); }\n',
            'src/cc/y.c': 'extern void alpha(int);\nvoid y(void) { alpha(1); }\n',
        })
        census = self.census([
            ('prototype', 'alpha', 'src/aa/a.c', 'NOT', 'local_redeclaration', 'local_redeclaration'),
            ('prototype', 'beta', 'src/bb/b.c', 'NOT', 'local_redeclaration', 'local_redeclaration')])
        self.git('init', '-q')
        self.git('add', '-A')
        self.git('commit', '-q', '-m', 'base')
        base = self.git('rev-parse', 'HEAD')
        out = self.root / 'out'
        H.main(['apply', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', str(out),
                '--expect-head', base])
        calls = []

        def fake_remote(root, rt_args, log, check=False, remote=None):
            calls.append(rt_args)
            if len(calls) == 1:     # y.c (alpha only) changed; beta shares x.c with alpha
                res = Path(rt_args[rt_args.index('--results') + 1])
                res.parent.mkdir(parents=True, exist_ok=True)
                res.write_text('{"source": "src/cc/y.c", "error": "compile failed"}\n')
                return 1
            return 0
        real, H.run_remote = H.run_remote, fake_remote
        try:
            wrappers = self.wrappers()
            self.assertEqual(H.main(['prove', '--root', str(self.root), '--out', str(out), '--base', base,
                                     '--remote', wrappers]), 0)
            self.assertEqual([r['name'] for r in H.read_tsv_gz(out / 'refused.tsv')], ['alpha'])
            self.assertEqual([r['name'] for r in H.read_tsv_gz(out / 'retry.tsv')], ['beta'])
            self.assertEqual((self.root / 'src/cc/x.c').read_text().count('extern'), 2)
            head = self.git('rev-parse', 'HEAD')
            H.main(['apply', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', str(out),
                    '--expect-head', head, '--refused', str(out / 'refused.tsv')])
            self.assertEqual((self.root / 'src/cc/x.c').read_text().count('extern'), 1)
            live = [c for c in H.read_tsv_gz(out / 'commits.tsv') if c['name'] == 'beta']
            self.assertEqual(len(live), 2)          # the retried name has a new commit, which prove sees
            self.assertEqual(H.main(['prove', '--root', str(self.root), '--out', str(out), '--base', base,
                                     '--remote', wrappers]), 0)
            self.assertEqual(len(calls), 3)
        finally:
            H.run_remote = real

    def test_refuse_on_gate_evidence(self):
        self.write({
            'include/town/menu.h': header('void open_menu(int);\n', 'TOWN_MENU_H'),
            'include/dungeon/map.h': header('void draw_map(int);\n', 'DUNGEON_MAP_H'),
            'src/town/menu/menu.c': '#include "town/menu.h"\nvoid open_menu(int a) {}\n',
            'src/dungeon/map/map.c': '#include "dungeon/map.h"\nvoid draw_map(int a) {}\n',
            'src/frontend/a.c': 'extern void open_menu(int);\nvoid a(void) { open_menu(1); }\n',
            'src/frontend/b.c': 'extern void draw_map(int);\nvoid b(void) { draw_map(1); }\n',
        })
        census = self.census([
            ('prototype', 'open_menu', 'src/town/menu/menu.c', 'NOT', 'local_redeclaration', 'local_redeclaration'),
            ('prototype', 'draw_map', 'src/dungeon/map/map.c', 'NOT', 'local_redeclaration', 'local_redeclaration')])
        self.git('init', '-q')
        self.git('add', '-A')
        self.git('commit', '-q', '-m', 'base')
        out = self.root / 'out'
        H.main(['apply', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', str(out),
                '--expect-head', self.git('rev-parse', 'HEAD')])
        H.main(['refuse', '--root', str(self.root), '--out', str(out), '--name', 'draw_map',
                '--reason', 'lint:-Wint-conversion'])
        self.assertIn('extern void draw_map(int);', (self.root / 'src/frontend/b.c').read_text())
        self.assertNotIn('extern', (self.root / 'src/frontend/a.c').read_text())
        self.assertEqual([r['diff_class'] for r in H.read_tsv_gz(out / 'refused.tsv')], ['lint:-Wint-conversion'])

    def test_apply_needs_expect_head_and_codemap(self):
        census = self.census([])
        with self.assertRaises(SystemExit):
            H.main(['apply', '--root', str(self.root), '--census', str(census), '--no-codemap', '--out', 'x'])
        with self.assertRaises(SystemExit):
            H.main(['worklist', '--root', str(self.root), '--census', str(census), '--codemap', 'missing.db',
                    '--out', str(self.root / 'o')])


if __name__ == '__main__':
    unittest.main()
