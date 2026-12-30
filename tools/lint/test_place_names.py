"""Tests of bound_names.py and callback_names.py on a small tree of their own."""
import contextlib, io, json, struct, subprocess, sys, tempfile, unittest
from pathlib import Path
from unittest import mock
sys.path.insert(0, str(Path(__file__).resolve().parent))
import bound_names as B
import callback_names as C

LINT = next((p for p in [Path(__file__).resolve().parent, *map(Path, sys.path)] if (p/'bare_ids.py').is_file()), None)
BASE = 0x7FFE5760


def entry(row, home, tu, image, foff, vma, bind=None): return dict(row=row, home=home, tu=tu, image=image, foff=foff, vma=vma, bind=bind or {})


class Tree(unittest.TestCase):
    """a source that calls set_bit; its further place takes clear_bit instead.  All of it stands in the program that stays in memory"""
    def setUp(self):
        self.t = tempfile.TemporaryDirectory(); self.addCleanup(self.t.cleanup); self.R = R = Path(self.t.name)
        self.put('src/dungeon/monster/frog/set_flag.c', 'void set_flag(void) {\n    set_bit();\n}\n'); self.put('src/dungeon/bits.c', 'void set_bit(void) {\n}\nvoid clear_bit(void) {\n}\n')
        self.names = [('80090000', 'set_flag', ''), ('80090100', 'set_bit', ''), ('80090200', 'clear_bit', '')]; self.write_names(); self.put('ledger/rows.jsonl', ''); self.put('ledger/layout.jsonl', ''); self.put('ledger/layout_inline.jsonl', '')
        for f in ('bare_ids.py', 'slot_copies.py'): self.put('tools/lint/' + f, (LINT/f).read_text())
        o = lambda a: a - BASE
        E = [entry('dungeon/a', 'dungeon/a', 'src/dungeon/monster/frog/set_flag.c', 'engine', o(0x80090000), 0x80090000), entry('dungeon/b', 'dungeon/a', 'src/dungeon/monster/frog/set_flag.c', 'engine', o(0x80090300), 0x80090300, {0x80090100: 0x80090200}),
             entry('dungeon/c', 'dungeon/c', 'src/dungeon/bits.c', 'engine', o(0x80090100), 0x80090100), entry('dungeon/d', 'dungeon/d', 'src/dungeon/bits.c', 'engine', o(0x80090200), 0x80090200)]
        self.E = {e['row']: e for e in E}; p = mock.patch.object(B, 'load', lambda root: self.E); p.start(); self.addCleanup(p.stop)
        q = mock.patch.object(C, 'load', lambda root: self.E); q.start(); self.addCleanup(q.stop); self.git('init', '-q'); self.commit()

    def put(self, p, t): (self.R/p).parent.mkdir(parents=True, exist_ok=True); (self.R/p).write_text(t)
    def write_names(self): self.put('config/names.tsv', ''.join('0x%s\tfunc_%s\t%s\t%s\n' % (a, a, n, e or 'x') for a, n, e in self.names))
    def git(self, *a): subprocess.run(['git', '-C', str(self.R), '-c', 'user.name=t', '-c', 'user.email=t@t', *a], check=True, capture_output=True)
    def commit(self): self.git('add', '-A'); self.git('commit', '-qm', 'x')
    def name(self, n): self.names = [x for x in self.names if x[0] != '80090300'] + [('80090300', n, 'a further place of src/dungeon/monster/frog/set_flag.c')]; self.write_names()
    def known(self, *rows, file=B.KNOWN, head='name\taddress\tcount\treason'): self.put(file, '# list\n' + head + '\n' + ''.join('\t'.join(r) + '\n' for r in rows))
    def go(self, tool, *a):
        o = io.StringIO()
        with contextlib.redirect_stdout(o): rc = tool.main(['--root', str(self.R), *a])
        return rc, o.getvalue()


class Bound(Tree):
    def test_place_without_a_name(self): self.assertEqual(self.go(B)[0], 0)
    def test_name_of_the_source_with_a_letter(self): self.name('set_flag_b'); rc, o = self.go(B); self.assertEqual(rc, 1); self.assertIn('set_flag_b at 0x80090300', o); self.assertIn('set_bit is clear_bit', o)
    def test_name_of_the_source_itself(self): self.name('set_flag'); self.assertEqual(self.go(B)[0], 1)
    def test_true_name(self): self.name('clear_flag'); self.assertEqual(self.go(B)[0], 0)
    def test_same_routine_bound(self): self.E['dungeon/b']['bind'] = {}; self.name('set_flag_b'); self.assertEqual(self.go(B)[0], 0)
    def test_other_name_of_one_source(self): self.E['dungeon/d']['home'] = 'dungeon/c'; self.name('set_flag_b'); self.assertEqual(self.go(B)[0], 0)
    def test_symbol_that_the_text_does_not_use(self): self.put('src/dungeon/monster/frog/set_flag.c', 'void set_flag(void) {\n    other();\n}\n'); self.name('set_flag_b'); self.assertEqual(self.go(B)[0], 0)
    def test_listed(self): self.name('set_flag_b'); self.known(('set_flag_b', '0x80090300', '1', 'why')); self.assertEqual(self.go(B)[0], 0)
    def test_row_that_names_no_source(self): self.names.append(('80090300', 'set_flag_b', 'a flag')); self.names.append(('80090300', 'other_flag', 'a flag')); self.E['dungeon/x'] = entry('dungeon/x', 'dungeon/x', 'src/dungeon/bits.c', 'e2', 5, 0x80090300); self.write_names(); rc, o = self.go(B); self.assertIn('2 names not asked', o)
    def test_row_without_a_reason(self): self.name('set_flag_b'); self.known(('set_flag_b', '0x80090300', '1', '')); rc, o = self.go(B); self.assertEqual(rc, 1); self.assertIn('has no reason', o)

    def test_row_no_longer_needed(self):
        self.name('clear_flag'); self.known(('set_flag_b', '0x80090300', '1', 'why')); rc, o = self.go(B); self.assertEqual(rc, 1); self.assertIn('run --write-known', o)
        self.assertEqual(self.go(B, '--write-known')[0], 0); self.assertEqual((self.R/B.KNOWN).read_text(), '# list\nname\taddress\tcount\treason\n')

    def test_the_list_does_not_grow(self):
        self.known(); self.commit(); self.name('set_flag_b'); self.known(('set_flag_b', '0x80090300', '1', 'why')); self.assertEqual(self.go(B)[0], 0); self.assertEqual(self.go(B, '--base', 'HEAD')[0], 1)

    def test_first_list(self): self.name('set_flag_b'); self.known(('set_flag_b', '0x80090300', '1', 'why')); self.assertEqual(self.go(B, '--base', 'HEAD')[0], 0)
    def test_no_tree(self):
        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stderr(io.StringIO()): self.assertEqual(B.main(['--root', d]), 2)


class Roles(unittest.TestCase):
    def test_words(self):
        for a, b, same in (('update_frog_turn', 'dispatch_toad_actions', True), ('update_carried_frog', 'update_frog_parent_motion', True), ('set_flag', 'clear_flag', False), ('update_pushed_frog', 'update_carried_frog', False)):
            self.assertEqual(B.role(a, ['frog', 'toad']) == B.role(b, ['frog', 'toad']), same, (a, b))

    def test_index(self):
        for role, name, ok in ((0x10, 'update_frog_hop_to_tile', True), (0x10, 'update_monster_hop_to_tile', True), (0x10, 'hop_frog_to_tile', False), (0xA, 'update_pushed_frog', True), (0xA, 'update_carried_frog', False), (0x11, 'update_frog_tongue_attack', True),
                               (0x11, 'update_frog_attack_b', True), (0x0D, 'update_sleeping_hovering_monster_with_landing', True), (8, 'remove_defeated_frog', True), (-1, 'update_frog_motion_and_facing', True), (-1, 'update_frog', False), (0x17, 'grab_frog_egg', True), (0x17, 'grab_egg', False),
                               (0x12, 'noop_frog_hook', True), (0x10, 'update_toad_hop_to_tile', False), (6, 'anything', True)): self.assertEqual(C.follows(role, 'frog', name), ok, (role, name))
        self.assertTrue(C.follows(5, 'kewne_uncached', 'wait_kewne_mp_recovery'))


class Tables(Tree):
    """a routine that runs the table each frame, its table with two callbacks"""
    def setUp(self):
        super().setUp(); o = lambda a: a - BASE; tu = 'src/dungeon/monster/frog/move.c'
        self.put(tu, 'void update_frog_motion_and_facing(ActorRecord *body) {\n    frog_callbacks[body->action_id](body);\n}\n'); self.put('src/dungeon/monster/frog/hop.c', 'void hop_frog(void) {\n}\n'); self.put('src/dungeon/monster/frog/pushed.c', 'void update_pushed_frog(void) {\n}\n')
        for r, f, a in (('m', tu, 0x80090400), ('h', 'src/dungeon/monster/frog/hop.c', 0x80090500), ('p', 'src/dungeon/monster/frog/pushed.c', 0x80090600)): self.E['dungeon/' + r] = entry('dungeon/' + r, 'dungeon/' + r, f, 'engine', o(a), a)
        self.names += [('80090400', 'update_frog_motion_and_facing', ''), ('80090500', 'hop_frog', ''), ('80090600', 'update_pushed_frog', '')]; self.write_names()
        with open(self.R/'config/names.tsv', 'a') as f: f.write('0x80090800\tD_80090800\tfrog_callbacks\tx\n')
        self.put('ledger/rows.jsonl', json.dumps({'id': 'dungeon/m', 'size': 16, 'container': 'dungeon'}) + '\n'); disc = bytearray(o(0x80090900)); self.disc = self.R/'disc.bin'
        struct.pack_into('<4I', disc, o(0x80090400), 0x3C028009, 0x24420800, 0, 0); struct.pack_into('<18I', disc, o(0x80090800), *[0] * 10, 0x80090600, *[0] * 5, 0x80090500, 1); self.disc.write_bytes(disc)

    def test_refused_and_listed(self):
        rc, o = self.go(C, '--disc', str(self.disc)); self.assertEqual(rc, 1, o); self.assertIn('index 0x10 of frog is hop_frog', o); self.assertNotIn('update_pushed_frog', o); self.assertIn('3 places in the tables of 1 monsters, 1 do not follow', o)
        self.known(('frog', '0x10', 'hop_frog', '1', 'why'), file=C.KNOWN, head='# places: 3\nmonster\tindex\tname\tcount\treason'); self.assertEqual(self.go(C, '--disc', str(self.disc))[0], 0)

    def test_a_table_that_is_no_longer_read(self):
        k = lambda n: self.put(C.KNOWN, '# list\n# places: %d\nmonster\tindex\tname\tcount\treason\nfrog\t0x10\thop_frog\t1\twhy\n' % n); go = lambda *a: self.go(C, '--disc', str(self.disc), *a)
        k(3); self.commit(); self.assertEqual(go('--base', 'HEAD')[0], 0); k(4); rc, o = go(); self.assertEqual(rc, 1); self.assertIn('4 callbacks were asked, now 3', o)
        self.commit(); k(3); self.assertEqual(go()[0], 0); rc, o = go('--base', 'HEAD'); self.assertEqual(rc, 1); self.assertIn('was 4 in the base', o)
        with open(self.R/'config/names.tsv') as f: t = f.read()
        self.put('config/names.tsv', t.replace('frog_callbacks', 'toad_callbacks')); rc, o = go(); self.assertEqual(rc, 1); self.assertIn('not read: src/dungeon/monster/frog/move.c', o)

    def test_table_file(self): self.go(C, '--disc', str(self.disc), '--table', str(self.R/'t.tsv')); self.assertIn('frog\t0x0A\tupdate_pushed_frog\tsrc/dungeon/monster/frog/pushed.c\t-\tyes', (self.R/'t.tsv').read_text())
    def test_without_the_disc(self): rc, o = self.go(C); self.assertEqual(rc, 0); self.assertTrue(o.startswith('NOT ASKED')); self.assertEqual(self.go(C, '--need-disc')[0], 3)


if __name__ == '__main__': unittest.main()
