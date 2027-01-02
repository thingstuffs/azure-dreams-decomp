"""Tests of spell_files.py on a small tree of their own."""
import contextlib, io, json, shutil, subprocess, sys, tempfile, unittest
from unittest import mock
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import spell_files as S

A, B, LATER, OUTSIDE = 0x1834800, 0x183A800, 0x19B4800, 0x100000
EMPTY = 0x1948800, 0x194E800, 0x195A800, 0x1984800, 0x19AE800, 0x19D8800   # the banks without a spell, by their place on the disc


class Tree(unittest.TestCase):
    """Every bank with one file, one of them behind the 63 of the loader's table, and a routine outside every bank"""
    def setUp(self):
        t = tempfile.TemporaryDirectory(); self.addCleanup(t.cleanup); self.R = Path(t.name)
        self.rows = {'b%d' % n: (A + n * 0x6000, 'src/dungeon/spell/s%d.c' % n) for n in range(1, 72) if A + n * 0x6000 not in (*EMPTY, LATER)}
        self.rows |= {'a1': (A, 'src/dungeon/spell/fire.c'), 'a2': (A + 0x100, 'src/dungeon/spell/fire.c'), 'l1': (LATER, 'src/dungeon/effect/wave.c'), 'o': (OUTSIDE, 'src/dungeon/spell/cast.c')}
        self.regions = [(A + n * 0x6000, n + 1, 0x6000) for n in range(63)]; self.write(); self.known(); subprocess.run(['git', '-C', str(self.R), 'init', '-q'], check=True); self.commit()

    def put(self, p, t): (self.R/p).parent.mkdir(parents=True, exist_ok=True); (self.R/p).write_text(t)
    def write(self):
        self.put('ledger/instance_load_regions.jsonl', ''.join(json.dumps(dict(container='dungeon', foff=a, size=z, **({'selector': s} if s else {}))) + '\n' for a, s, z in [*self.regions, (0, None, 64)]))
        self.put('ledger/rows.jsonl', ''.join(json.dumps(dict(id=i, container='dungeon', foff=a, size=16)) + '\n' for i, (a, _) in self.rows.items()) + json.dumps(dict(id='t', container='town', foff=None, size=16)) + '\n')
        self.put('ledger/layout.jsonl', ''.join(json.dumps(dict(id=i, path=p)) + '\n' for i, (_, p) in self.rows.items() if p))
        for _, p in self.rows.values():
            if p: self.put(p, 'x\n')
        if (self.R/'.git').exists(): subprocess.run(['git', '-C', str(self.R), 'add', '-A', 'src'], check=True)
    def commit(self):
        for a in (('add', '-A'), ('-c', 'user.name=t', '-c', 'user.email=t@t', 'commit', '-qm', 'x')): subprocess.run(['git', '-C', str(self.R), *a], check=True, capture_output=True)
    def known(self, *rows): self.put(S.KNOWN, '# list\n' + S.HEAD + '\n' + ''.join('\t'.join(r) + '\n' for r in rows))
    def go(self, *a):
        o = io.StringIO()
        with contextlib.redirect_stdout(o), contextlib.redirect_stderr(o): rc = S.main(['--root', str(self.R), *a])
        return rc, o.getvalue()
    def refused(self, text, *a): rc, out = self.go(*a); self.assertEqual(rc, 1, out); self.assertIn(text, out)
    ROW = ('0x1834800', '1', 'src/dungeon/spell/fire.c src/dungeon/spell/fire/ring.c', 'a routine of another program')
    def apart(self):
        """The first bank has two files and a routine without one, and the list says so"""
        self.rows.update(a3=(A + 0x200, 'src/dungeon/spell/fire/ring.c'), a4=(A + 0x300, None)); self.write()

    def test_one_file_for_each_bank_passes(self): self.assertEqual(self.go()[0], 0)

    def test_a_second_file_is_refused_wherever_it_stands(self):
        for bank, path in ((A, 'src/dungeon/spell/fire_ring.c'), (A, 'src/dungeon/effect/ring.c'), (A + 0x5FF0, 'src/dungeon/spell/fire/ring.c'), (LATER + 0x20, 'src/dungeon/spell/wave.c')):
            with self.subTest(path=path): self.setUp(); self.rows['x'] = bank, path; self.write(); self.refused('is not one file')

    def test_a_routine_without_a_source_is_refused(self): self.rows['x'] = A + 0x200, None; self.write(); self.refused('1 rows without a source of their own')

    def test_a_folder_for_one_file_is_refused(self):
        self.rows.update(a1=(A, 'src/dungeon/spell/fire/fire.c'), a2=(A + 0x100, 'src/dungeon/spell/fire/fire.c')); self.write(); self.refused('fire/fire.c: a spell is one file, without a folder')
        self.rows.update(x=(B + 0x100, 'src/dungeon/spell/fire/fire.c')); self.write(); self.known(('0x183A800', '0', 'src/dungeon/spell/fire/fire.c src/dungeon/spell/s1.c', 'x')); self.refused('fire/fire.c: a spell is one file, without a folder')

    def test_a_listed_bank_passes_and_has_to_fit(self):
        self.apart(); self.refused('is not one file'); self.known(self.ROW); self.assertEqual(self.go()[0], 0); self.commit(); self.assertEqual(self.go('--base', 'HEAD')[0], 0)
        self.rows['x'] = A + 0x400, 'src/dungeon/spell/fire_more.c'; self.write(); self.refused('has a further source: src/dungeon/spell/fire_more.c')
        self.rows['x'] = A + 0x400, None; self.write(); self.refused('has 2 rows without a source of their own, not 1')
        del self.rows['x'], self.rows['a3']; self.write(); self.refused('no longer has src/dungeon/spell/fire/ring.c')
        del self.rows['a4']; (self.R/'src/dungeon/spell/fire/ring.c').unlink(); self.write(); self.refused('is one file now: the row goes')
        self.assertEqual(self.go('--write-known')[0], 0); self.assertEqual((self.R/S.KNOWN).read_text(), '# list\n' + S.HEAD + '\n')

    def test_write_known_adds_nothing(self):
        self.apart(); self.known(); self.refused('is not one file', '--write-known'); self.assertNotIn('0x', (self.R/S.KNOWN).read_text())
        self.known(('0x1834800', '0', 'src/dungeon/spell/fire.c', 'x')); self.refused('has a further source', '--write-known'); self.assertIn('0x1834800\t0\tsrc/dungeon/spell/fire.c\tx\n', (self.R/S.KNOWN).read_text())

    def test_the_list_only_gets_shorter(self):
        self.apart(); self.known(self.ROW); self.refused('is a new row', '--base', 'HEAD'); self.commit()
        self.rows['x'] = A + 0x400, None; self.write(); self.known((self.ROW[0], '2', *self.ROW[2:])); self.refused('has 2 rows without a source and had 1', '--base', 'HEAD')
        self.rows['x'] = A + 0x400, 'src/dungeon/spell/more.c'; self.write(); self.known((*self.ROW[:2], self.ROW[2] + ' src/dungeon/spell/more.c', 'x')); self.refused('has src/dungeon/spell/more.c and had not', '--base', 'HEAD')

    def test_a_source_that_is_only_renamed_is_the_same(self):
        ring, glow, more = ('src/dungeon/spell/fire/%s.c' % n for n in ('ring', 'glow', 'more'))
        def renamed(text, *new):      # ring.c goes; the list and the bank name the new files
            self.setUp(); self.apart(); self.put(ring, 'ring\n'); self.known(self.ROW); self.commit(); (self.R/ring).unlink()
            del self.rows['a3']; self.rows.update({'n%d' % i: (A + 0x400 + 16 * i, f) for i, f in enumerate(new)}); self.write(); [self.put(f, text) for f in new]
            self.known((*self.ROW[:2], ' '.join(('src/dungeon/spell/fire.c', *new)), self.ROW[3])); return self.go('--base', 'HEAD')
        self.assertEqual(renamed('ring\n', glow), (0, mock.ANY))
        rc, out = renamed('other\n', glow); self.assertEqual(rc, 1); self.assertIn('has %s and had not' % glow, out)          # other bytes
        rc, out = renamed('ring\n', glow, more); self.assertEqual(rc, 1); self.assertIn('has %s and had not' % more, out)       # one file stands for one
        self.assertNotIn('has %s and had not' % glow, out)
        renamed('ring\n', glow); self.put(ring, 'ring\n'); self.refused('has %s and had not' % glow, '--base', 'HEAD')          # a copy: the old file is still there

    def test_what_only_looks_renamed_is_refused(self):
        ring, other = 'src/dungeon/spell/fire/ring.c', 'src/dungeon/effect/common.c'
        def start(new): self.setUp(); self.apart(); self.put(ring, 'ring\n'); self.put(other, 'ring\n'); self.known(self.ROW); self.commit(); (self.R/ring).unlink(); self.rows['a3'] = A + 0x200, new; self.known((*self.ROW[:2], 'src/dungeon/spell/fire.c ' + new, self.ROW[3]))
        start(other); self.write(); self.put(other, 'ring\n'); self.refused('has %s and had not' % other, '--base', 'HEAD')                     # it stood there before
        glow = 'src/dungeon/spell/fire/glow.c'; start(glow); self.write(); (self.R/glow).unlink(); (self.R/glow).symlink_to(self.R/other); self.refused('has %s and had not' % glow, '--base', 'HEAD')      # a link
        start(glow); self.write(); self.put(glow, 'ring\n'); self.assertEqual(self.go('--base', 'HEAD')[0], 0)
        (self.R/ring).symlink_to('nowhere'); self.refused('has %s and had not' % glow, '--base', 'HEAD')                                      # the old name is a link to nothing

    def test_another_reason_is_shown(self):
        self.apart(); self.known(self.ROW); self.commit(); self.known((*self.ROW[:3], 'other')); rc, out = self.go('--base', 'HEAD'); self.assertEqual(rc, 0); self.assertIn('another reason, read it: other', out)

    def test_a_row_of_the_list_that_says_too_little_is_refused(self):
        self.apart()
        for row in ((*self.ROW[:3], ''), self.ROW[:3], ('0x1834800', '', *self.ROW[2:]), ('0x1834800', '1', 'fire.c', 'x'), ('0x1834800', '1', 'src/a.c src/a.c', 'x'), ('A', *self.ROW[1:])):
            with self.subTest(row=row): self.known(row); self.refused('a row is bank')
        self.known(self.ROW, self.ROW); self.refused('stands twice')

    def test_nothing_is_decided_without_the_tables(self):
        for name in ('instance_load_regions', 'rows', 'layout'):
            for text in (None, '', '{"id": 1}\n', '{"container": "dungeon"}\n', '{x\n'):
                with self.subTest(name=name, text=text):
                    self.setUp(); p = self.R/('ledger/%s.jsonl' % name); p.unlink() if text is None else p.write_text(text); self.assertEqual(self.go()[0], 2)
        self.setUp(); self.assertEqual(self.go('--base', 'nothing')[0], 2)

    def test_banks_that_are_not_the_known_ones_decide_nothing(self):
        r = self.regions
        for regions in (r[:25] + r[26:], r[:62] + [(LATER, 63, 0x6000)], [(A, 1, 0x5000)] + r, r + [r[0]], [(B, 1, 0x6000), (A, 2, 0x6000)] + r[2:], [(A, None, 0x6000)]):
            with self.subTest(regions=regions[:2]): self.regions = regions; self.write(); self.assertEqual(self.go()[0], 2)

    def test_a_bank_that_lost_its_rows_is_refused(self):
        for i in [i for i in self.rows if i[0] == 'b']:
            with self.subTest(row=i): r = self.rows.pop(i); self.write(); self.refused('bank 0x%X has no row' % r[0]); self.rows[i] = r

    def test_a_row_in_a_bank_without_a_spell_is_refused(self):
        self.apart(); self.known(self.ROW); self.commit(); text = (self.R/S.KNOWN).read_text(); path = self.rows.pop('a3')[1]
        for a in EMPTY:
            with self.subTest(bank=hex(a)):
                self.rows['a3'] = a, path; self.write(); self.refused('bank 0x%X has a row: no spell' % a, '--write-known', '--base', 'HEAD'); self.assertEqual((self.R/S.KNOWN).read_text(), text)

    def test_write_known_keeps_the_row_of_a_bank_without_rows(self):
        self.apart(); self.known(self.ROW); self.commit(); text = (self.R/S.KNOWN).read_text(); self.rows = {i: r for i, r in self.rows.items() if i[0] != 'a'}; self.write()
        self.refused('bank 0x1834800 has no row', '--write-known', '--base', 'HEAD'); self.assertEqual((self.R/S.KNOWN).read_text(), text); self.refused('has no row to compare with')

    def test_a_source_is_a_tracked_c_file(self):
        (self.R/'src/dungeon/spell/s1.c').unlink(); self.assertEqual(self.go()[0], 2)
        for path in ('', 'src/dungeon/spell/fire.h', 'src/dungeon/spell/./fire.c', 'src/dungeon/spell/new.c'):
            with self.subTest(path=path):
                self.setUp(); self.put('src/dungeon/spell/fire.h', 'x\n'); subprocess.run(['git', '-C', str(self.R), 'add', '-A'], check=True); self.put('src/dungeon/spell/new.c', 'x\n')
                p = self.R/'ledger/layout.jsonl'; p.write_text(p.read_text().replace('src/dungeon/spell/s1.c', path)); self.assertEqual(self.go()[0], 2)
        p.write_text(p.read_text().replace('"src/dungeon/spell/new.c"', 'null')); self.assertEqual(self.go()[0], 2)

    def test_every_line_of_a_ledger_counts_once(self):
        for name, line in (('layout', dict(id='a2', path='src/dungeon/spell/s1.c')), ('rows', dict(id='a2', container='dungeon', foff=B, size=16)), ('rows', dict(id=None, container='town'))):
            with self.subTest(line=line): self.setUp(); p = self.R/('ledger/%s.jsonl' % name); p.write_text(p.read_text() + json.dumps(line) + '\n'); self.assertEqual(self.go()[0], 2)
        self.setUp(); p = self.R/'ledger/rows.jsonl'; p.write_text('# rows\n\n' + p.read_text()); self.assertEqual(self.go()[0], 0)
        p.write_text(p.read_text() + ' ' + json.dumps(dict(id='x', container='dungeon', foff=A + 0x200, size=16)) + '\n'); self.refused('1 rows without a source')
        p.write_text(p.read_text() + '[]\n'); self.assertEqual(self.go()[0], 2)

    def test_places_and_sizes_are_whole_and_stay_in_their_bank(self):
        for foff, size in ((A - 8, 16), (A + 0x5FF8, 16), (LATER + 7 * 0x6000 + 0x5FF8, 16), (A - 8, 0x100000), (A + 0x200, 0), (A + 0x200, -4), (A + 0x200, 1.5), (A + 0x200, True), (None, 16), (-4, 4)):
            with self.subTest(foff=foff, size=size): self.write(); p = self.R/'ledger/rows.jsonl'; p.write_text(p.read_text() + json.dumps(dict(id='x', container='dungeon', foff=foff, size=size)) + '\n'); self.assertEqual(self.go()[0], 2)
        self.write(); p.write_text(p.read_text() + ''.join(json.dumps(dict(id=i, container='dungeon', foff=f, size=16)) + '\n' for i, f in (('x', A - 16), ('y', A + 72 * 0x6000)))); self.assertEqual(self.go()[0], 0)

    def test_an_exception_takes_no_other_source(self):
        self.apart(); self.known(self.ROW); self.commit(); self.rows['a3'] = A + 0x200, 'src/dungeon/spell/snow.c'; self.write(); self.known((*self.ROW[:2], 'src/dungeon/spell/fire.c src/dungeon/spell/snow.c', self.ROW[3])); self.commit()
        self.refused('has src/dungeon/spell/snow.c and had not', '--base', 'HEAD~1')

    def test_a_list_that_is_missing_decides_nothing(self):
        (self.R/S.KNOWN).unlink(); self.assertEqual(self.go()[0], 2); self.commit(); self.known()
        rc, out = self.go('--base', 'HEAD'); self.assertEqual(rc, 0); self.assertIn('neither this check nor its list', out)
        (self.R/S.KNOWN).unlink(); self.put(S.PROGRAM, 'x\n'); self.commit(); self.known(); self.assertEqual(self.go('--base', 'HEAD')[0], 2)

    def test_the_list_is_written_after_everything_was_read(self):
        self.apart(); self.known((self.ROW[0], '2', *self.ROW[2:])); text = (self.R/S.KNOWN).read_text()
        for base in ('nothing', ''):
            with self.subTest(base=base): self.assertEqual(self.go('--write-known', '--base', base)[0], 2); self.assertEqual((self.R/S.KNOWN).read_text(), text)
        with mock.patch.object(S.os, 'replace', side_effect=OSError('no space')): self.assertEqual(self.go('--write-known')[0], 2)
        self.assertEqual((self.R/S.KNOWN).read_text(), text); self.assertEqual([p.name for p in (self.R/S.KNOWN).parent.iterdir()], ['spell_files_known.tsv'])
        self.assertEqual(self.go('--write-known')[0], 0); self.assertIn('\t1\t', (self.R/S.KNOWN).read_text())
        with mock.patch.object(S, 'replace') as same: self.assertEqual(self.go('--write-known')[0], 0); same.assert_not_called()

    def test_a_folder_is_no_fault(self):
        (self.R/'src/dungeon/spell/fire/ring.c').mkdir(parents=True); self.assertEqual(self.go()[0], 0)
        self.rows = {i: (a, p.replace('/spell/', '/effect/')) for i, (a, p) in self.rows.items()}; shutil.rmtree(self.R/'src/dungeon/spell'); self.write(); self.commit(); self.assertEqual(self.go()[0], 0)


if __name__ == '__main__': unittest.main()
