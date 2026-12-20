"""signature_evidence.py: definitions, declaration spellings (grouped by the census key canon_norm) and call sites
of one routine, read from a code map built with the code map's own schema."""
import contextlib
import io
import json
import sqlite3
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS / 'headers'))
sys.path.insert(0, str(TOOLS / 'codemap'))
import codemap  # noqa: E402
import signature_evidence as SE  # noqa: E402


class SignatureEvidence(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.db = Path(tmp.name) / 'codemap.db'
        db = sqlite3.connect(self.db)
        db.executescript(codemap.SCHEMA)
        db.execute("insert into defn(name, file, line, signature, canon_norm) values "
                   "('set_mix', 'src/engine/audio/mix.c', 4, 'void set_mix(unsigned char)', 'void(unsigned char)')")
        decls = [('include/engine/audio.h', 9, 'void set_mix(unsigned char)', 'void(unsigned char)', 0, 1),
                 ('src/town/a.c', 3, 'void set_mix(int)', 'void(int)', 0, 1),
                 ('src/town/b.c', 12, 'void set_mix(int)', 'void(int)', 1, 1),
                 ('src/dungeon/c.c', 2, 'void set_mix()', 'void()', 0, 0)]
        for f, l, s, cn, local, proto in decls:
            db.execute('insert into decl(name, kind, file, line, col, signature, canon_norm, local, has_proto) '
                       "values ('set_mix', 'function', ?, ?, 1, ?, ?, ?, ?)", (f, l, s, cn, local, proto))
        calls = [('src/town/a.c', 20, 1, 'int', 'int', 'discarded'),
                 ('src/town/b.c', 30, 1, 'int', 'int', 'discarded'),
                 ('src/engine/audio/x.c', 7, 1, 'unsigned char', 'unsigned char', 'discarded')]
        for f, l, n, at, pt, ru in calls:
            db.execute('insert into call_site(callee, file, line, nargs, arg_types, param_types, ret_use) '
                       "values ('set_mix', ?, ?, ?, ?, ?, ?)", (f, l, n, at, pt, ru))
        db.commit()
        db.close()

    def run_tool(self, *argv):
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            rc = SE.main(['--codemap', str(self.db), *argv])
        return rc, buf.getvalue()

    def test_groups_spellings_and_calls(self):
        out = Path(self.db).with_name('ev.json')
        rc, text = self.run_tool('set_mix', '--json', str(out))
        self.assertEqual(rc, 0)
        (e,) = json.loads(out.read_text())
        self.assertEqual(e['definitions'], [dict(file='src/engine/audio/mix.c', line=4,
                                                 signature='void set_mix(unsigned char)', canon='void(unsigned char)')])
        spell = {s['canon']: s['sites'] for s in e['spellings']}
        self.assertEqual(e['spellings'][0]['canon'], 'void(int)')            # most sites first
        self.assertEqual(spell['void(int)'], ['src/town/a.c:3', 'src/town/b.c:12 local'])
        self.assertEqual(spell['void()'], ['src/dungeon/c.c:2 no-proto'])
        self.assertEqual(e['calls'][0], dict(nargs=1, arg_types='int', param_types='int', ret_use='discarded',
                                             count=2))
        self.assertIn('def  src/engine/audio/mix.c:4  void set_mix(unsigned char)', text)
        self.assertIn('call x2 nargs=1 args=int params=int ret=discarded', text)

    def test_unknown_name_is_empty(self):
        rc, text = self.run_tool('no_such_routine')
        self.assertEqual(rc, 0)
        self.assertEqual(text.strip(), '== no_such_routine')

    def test_code_map_opened_read_only(self):
        with self.assertRaises(sqlite3.OperationalError):
            SE.main(['--codemap', str(Path(self.db).with_name('missing.db')), 'set_mix'])


if __name__ == '__main__':
    unittest.main()
