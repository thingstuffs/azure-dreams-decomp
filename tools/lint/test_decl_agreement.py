"""decl_agreement: stale declarations of retyped functions.

    python3 -m unittest tools.lint.test_decl_agreement
"""
from pathlib import Path
import io
import os
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import decl_agreement as D  # noqa: E402

ALIASES = D.scalar_aliases(HERE.parents[1])


def git(root, *args):
    env = dict(os.environ, GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@invalid',
               GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@invalid')
    return subprocess.run(['git', *args], cwd=root, env=env, check=True,
                          capture_output=True, text=True).stdout.strip()


class TypedefAwareTests(unittest.TestCase):
    """two spellings of one type through typedef names agree; different types, ambiguous names and cycles do not"""
    HEADERS = {
        'types.h': (
            'typedef signed int s32;\ntypedef short s16;\ntypedef unsigned char u8;\n'
            'typedef s32 Fixed;\ntypedef Fixed Fixed2;\n'
            'struct Tag { int a; };\ntypedef struct Tag Name;\ntypedef Name Other;\n'
            'typedef struct Body { int b; } Bodied;\ntypedef struct { int c; } Anon;\n'
            'typedef u8 *Ptr;\ntypedef s16 Half;\ntypedef struct Mon MonsterStats;\ntypedef MonsterStats EntityStats;\n'
            'typedef Cyc2 Cyc1;\ntypedef Cyc1 Cyc2;\n'
            'typedef enum { RED, BLUE } Colour;\ntypedef int Pair, *PairPtr;\ntypedef u8 Buffer[16];\n'
            'typedef void (*Callback)(s32 a);\ntypedef Callback CallbackAlias;\n'),
        'a.h': 'typedef s16 Clash;\n',
        'b.h': 'typedef s32 Clash;\n',
        'c.h': 'typedef struct { int d; } Work;\n',           # Work is an anonymous record here and an alias of Tag in d.h
        'd.h': 'typedef struct Tag Work;\n',
        'e.h': 'typedef struct Cell { int e; } Cell;\ntypedef struct Item Cell2;\n',
        'f.h': 'typedef struct Item Cell;\n',                 # Cell: a self-tag record and an alias of Item
    }
    # (declaration A, declaration B, should agree)
    CASES = [
        ('void f(Fixed a);', 'void f(s32 a);', True),
        ('void f(Fixed a);', 'void f(int a);', True),
        ('void f(Fixed2 a);', 'void f(Fixed a);', True),
        ('Fixed f(void);', 's32 f(void);', True),
        ('void f(Name *a);', 'void f(struct Tag *a);', True),
        ('void f(Other *a);', 'void f(struct Tag *a);', True),
        ('void f(Other *a);', 'void f(Name *a);', True),
        ('void f(Bodied *a);', 'void f(struct Body *a);', True),
        ('void f(Anon *a);', 'void f(Anon *a);', True),
        ('void f(Ptr a);', 'void f(u8 *a);', True),
        ('void f(Ptr a);', 'void f(unsigned char *a);', True),
        ('void f(EntityStats *a);', 'void f(struct Mon *a);', True),
        ('void f(EntityStats *a);', 'void f(MonsterStats *a);', True),
        ('void f(const Name *a);', 'void f(const struct Tag *a);', True),
        ('void f(Callback cb);', 'void f(void (*cb)(s32 a));', True),
        ('void f(CallbackAlias cb);', 'void f(Callback cb);', True),
        ('void f(Fixed a, Name *b);', 'void f(int, struct Tag *);', True),
        ('void f(Half a);', 'void f(s32 a);', False),
        ('void f(Half a);', 'void f(s16 a);', True),
        ('void f(Name *a);', 'void f(struct Body *a);', False),
        ('void f(Ptr a);', 'void f(s32 *a);', False),
        ('void f(Anon *a);', 'void f(Colour *a);', False),
        ('void f(Clash a);', 'void f(s16 a);', False),      # defined two ways: no alias, never agrees with either
        ('void f(Clash a);', 'void f(s32 a);', False),
        ('void f(Clash a);', 'void f(Clash b);', True),
        ('void f(Cyc1 a);', 'void f(Cyc1 b);', True),         # cyclic typedefs terminate
        ('void f(Pair a);', 'void f(int a);', False),         # multi-declarator typedefs are not aliased
        ('void f(Buffer a);', 'void f(u8 *a);', False),       # array typedefs are not aliased
        ('void f(Work a);', 'void f(Tag a);', False),         # an anonymous record and an alias under one name: no alias
        ('void f(Work *a);', 'void f(struct Tag *a);', False),
        ('void f(Work a);', 'void f(Work b);', True),
        ('void f(Cell *a);', 'void f(Item *a);', False),      # self-tag record and alias under one name: no alias
        ('void f(Cell2 *a);', 'void f(struct Item *a);', True),
    ]

    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        inc = Path(cls.tmp.name) / 'include'
        inc.mkdir()
        for name, text in cls.HEADERS.items():
            (inc / name).write_text(text)
        cls.aliases = D.scalar_aliases(cls.tmp.name)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    def agree(self, a, b):
        da, db = (D.declarations(t, {'f'}, self.aliases)[0] for t in (a, b))
        return D.agrees(da, db) and D.agrees(db, da)

    def test_equivalence_table(self):
        got = [self.agree(a, b) for a, b, _ in self.CASES]
        want = [w for _, _, w in self.CASES]
        print('typedef-aware cases: %d/%d as expected (%d agree, %d differ)' % (
            sum(g == w for g, w in zip(got, want)), len(want), sum(want), len(want) - sum(want)))
        for (a, b, w), g in zip(self.CASES, got):
            self.assertEqual(g, w, '%s  vs  %s: expected %s' % (a, b, 'agree' if w else 'differ'))

    def test_alias_table_shapes(self):
        self.assertEqual(self.aliases['Fixed'], 's32')
        self.assertEqual(self.aliases['Name'], 'Tag')
        self.assertEqual(self.aliases['Bodied'], 'Body')
        self.assertEqual(self.aliases['Ptr'], 'u8 *')
        self.assertNotIn('Anon', self.aliases)
        self.assertNotIn('Clash', self.aliases)
        self.assertNotIn('Work', self.aliases)
        self.assertNotIn('Cell', self.aliases)
        self.assertNotIn('Colour', self.aliases)
        self.assertEqual(self.aliases['s32'], 'int')                # fixed-width names keep their spelling

    def test_a_typedef_under_src_contests_an_include_alias(self):
        with tempfile.TemporaryDirectory() as td:
            (Path(td) / 'include').mkdir()
            (Path(td) / 'src').mkdir()
            (Path(td) / 'include/t.h').write_text('typedef struct Tag Task;\ntypedef struct Tag Plain;\n')
            (Path(td) / 'src/x.c').write_text('typedef struct { int e; } Task;\ntypedef struct Tag Plain;\n')
            aliases = D.scalar_aliases(td)
        self.assertNotIn('Task', aliases)
        self.assertEqual(aliases['Plain'], 'Tag')                # the same typedef repeated is not a conflict

    def test_data_objects_use_the_same_aliases(self):
        a = D.scan_data_text('extern Fixed table[4];\n', self.aliases)
        b = D.scan_data_text('extern s32 table[4];\n', self.aliases)
        self.assertEqual(a, b)
        self.assertEqual(D.normalize_type('Other *', self.aliases), D.normalize_type('struct Tag *', self.aliases))

    def test_the_repository_headers_still_scan(self):
        real = D.scalar_aliases(HERE.parents[1])
        self.assertEqual(real['u32'], 'unsigned')
        self.assertEqual(D.normalize_type('u32', real), D.normalize_type('unsigned', real))


class NormalizeTests(unittest.TestCase):
    def sig(self, text, name='f'):
        return [D.show_signature(e) for e in D.declarations(text, {name}, ALIASES)]

    def test_names_whitespace_tags_and_aliases_do_not_matter(self):
        a = self.sig('extern s32 f(struct Actor *a, u8 b, unsigned int c);')
        b = self.sig('int f( Actor* , unsigned char x,unsigned  );')
        self.assertEqual(a, b)
        self.assertEqual(self.sig('void f(int a[4]);'), self.sig('void f(int *a);'))

    def test_different_types_differ(self):
        self.assertNotEqual(self.sig('void f(struct Actor *a);'), self.sig('void f(ActorRecord *a);'))
        self.assertNotEqual(self.sig('s16 f(void);'), self.sig('s32 f(void);'))
        self.assertNotEqual(self.sig('void f(const char *a);'), self.sig('void f(char *a);'))

    def test_a_call_behind_a_comparison_in_a_loop_head_is_not_a_declaration(self):
        for op in ('<', '>', '<=', '%', '^'):
            text = 'void g(void) { for (i = 0; i %s f(7); i++) { } }' % op
            self.assertEqual(D.declarations(text, {'f'}, ALIASES), [])

    def test_calls_comments_and_initializers_are_not_declarations(self):
        text = ('/* void f(int); */\nvoid g(void) {\n    int x = f(1);\n    f(2);\n    return f(3);\n'
                '    if (x) f(4);\n    else f(5);\n}\n')
        self.assertEqual(D.declarations(text, {'f'}, ALIASES), [])

    def test_block_scope_declaration_is_found(self):
        text = 'void g(void) {\n    extern s32 f(struct Actor *a);\n    f(0);\n}\n'
        found = D.declarations(text, {'f'}, ALIASES)
        self.assertEqual([(e[0], e[1], e[2]) for e in found], [('f', 2, 'decl')])

    def test_unprototyped_and_void_pointer_agree(self):
        entry = lambda t: D.declarations(t, {'f'}, ALIASES)[0]
        self.assertTrue(D.agrees(entry('void f();'), entry('void f(Actor *a) {}')))
        self.assertTrue(D.agrees(entry('void f(void *a);'), entry('void f(Actor *a) {}')))
        self.assertFalse(D.agrees(entry('void f(Actor *a, int b);'), entry('void f(Actor *a) {}')))

    def test_function_pointer_parameters_compare_by_shape(self):
        a = self.sig('void f(void (*cb)(struct Actor *a, s32 n), int x);')
        b = self.sig('void f(void (*)(Actor *, int), int);')
        c = self.sig('extern void f( void ( * handler )( Actor* p , int ) , s32 y );')
        self.assertEqual(a, b)
        self.assertEqual(a, c)
        self.assertNotEqual(a, self.sig('void f(void (*cb)(Rec *a, s32 n), int x);'))
        self.assertNotEqual(a, self.sig('void f(int (*cb)(Actor *a, s32 n), int x);'))

    def test_function_pointer_typedef_resolves(self):
        with tempfile.TemporaryDirectory() as td:
            (Path(td) / 'include').mkdir()
            (Path(td) / 'include/cb.h').write_text('typedef void (*ActorCallback)(struct Actor *a, s32 n);\n')
            aliases = D.scalar_aliases(td)
        spelled = [D.show_signature(e) for e in D.declarations('void f(void (*cb)(Actor *, int));', {'f'}, aliases)]
        named = [D.show_signature(e) for e in D.declarations('void f(ActorCallback cb);', {'f'}, aliases)]
        self.assertEqual(spelled, named)

    def test_unprototyped_function_pointer_agrees(self):
        entry = lambda t: D.declarations(t, {'f'}, ALIASES)[0]
        self.assertTrue(D.agrees(entry('void f(void (*cb)());'), entry('void f(void (*cb)(Actor *a)) {}')))
        self.assertFalse(D.agrees(entry('void f(void (*cb)(Rec *));'), entry('void f(void (*cb)(Actor *a)) {}')))

    def test_void_stale_params(self):
        entry = lambda t: D.declarations(t, {'f'}, ALIASES)[0]
        self.assertEqual(D.void_stale_params(entry('void f(void *a, int b);'), entry('void f(Rec *a, int b) {}')), [0])
        self.assertEqual(D.void_stale_params(entry('void f(Rec *a);'), entry('void f(Rec *a) {}')), [])
        self.assertEqual(D.void_stale_params(entry('void f(void *a);'), entry('void f(void *a) {}')), [])
        self.assertEqual(D.void_stale_params(entry('void f();'), entry('void f(Rec *a) {}')), [])


class DataTests(unittest.TestCase):
    """Data objects: extern declarations and definitions grouped by name."""

    def scan(self, files, symbols=''):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include').mkdir()
            (root / 'config').mkdir()
            (root / 'config/slus_006.14.symbols.txt').write_text(symbols)
            for path, text in files.items():
                (root / path).parent.mkdir(parents=True, exist_ok=True)
                (root / path).write_text(text)
            return D.data_census(root)[0]

    def test_incomplete_array_and_spelling_agree(self):
        found = self.scan({
            'src/m/a.c': 'extern u8 tab[32];\nextern struct Foo foo;\nextern unsigned int w[];\n',
            'src/m/b.c': 'void g(void) {\n    extern unsigned char tab[];\n    extern Foo foo;\n}\nextern u32 w[4];\n',
            'include/m/c.h': 'extern const u8 tab[0x20];\nextern int fn(int);\nextern void (*cb)(int);\n',
        })
        self.assertEqual(found, {})

    def test_classes(self):
        found = self.scan({
            'src/m/a.c': 'extern u8 sized[3];\nextern u8 sign[4];\nextern u32 words[8];\nextern MATRIX mat;\n'
                         'extern int *ptr;\nextern int arr[];\n',
            'src/m/b.c': 'extern u8 sized[32];\nextern s8 sign[4];\nextern u8 words[32];\nextern u8 mat[3];\n'
                         'extern int arr[];\n',
            'include/m/c.h': 'extern int ptr[];\n',
        })
        self.assertEqual({n: r['klass'] for n, r in found.items()},
                         {'sized': 'size mismatch', 'sign': 'element type only', 'words': 'incompatible type',
                          'mat': 'incompatible type', 'ptr': 'incompatible type'})
        self.assertEqual(len(found['sized']['rows']), 2)

    def test_definition_is_a_reference_and_static_is_local(self):
        found = self.scan({
            'src/m/def.c': 'u8 table[16] = {0};\nstatic u8 local[4];\n',
            'src/m/use.c': 'extern u8 table[8];\nextern s32 local[2];\nstatic u16 local[9];\n',
        })
        self.assertEqual(list(found), ['table'])
        self.assertEqual([r[0] for r in found['table']['rows']], ['def', 'decl'])

    def test_symbol_size_is_the_reference_without_definition(self):
        found = self.scan({'src/m/a.c': 'extern u8 sym[16];\nextern u8 ok[8];\nextern u8 open[];\n'},
                          'sym = 0x80010000; // type:u8 size:0x20\nok = 0x80010020; // type:u8 size:8\n'
                          'open = 0x80010030; // type:u8 size:0x20\n')
        self.assertEqual(list(found), ['sym'])
        self.assertIn(('symbol', 'config/slus_006.14.symbols.txt', '32 bytes'), found['sym']['rows'])

    def test_overlay_address_names_are_per_image(self):
        found = self.scan({'src/town/a.c': 'extern u8 D_80010000[4];\n', 'src/dungeon/a.c': 'extern int D_80010000;\n'})
        self.assertEqual(found, {})

    def test_new_disagreement_vs_base_and_tsv(self):
        base = self.scan({'src/m/a.c': 'extern u8 a[4];\nextern u8 b[4];\n', 'src/m/b.c': 'extern u16 b[2];\n'})
        head = self.scan({'src/m/a.c': 'extern u8 a[4];\nextern u8 b[4];\n',
                          'src/m/b.c': 'extern u16 b[2];\nextern u32 b[1];\n',
                          'src/m/c.c': 'extern u8 a[5];\n'})
        self.assertEqual(D.new_data_disagreements(head, base), ['a', 'b'])
        self.assertEqual(D.new_data_disagreements(base, base), [])

    def test_check_data_reports_and_writes_list(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            for sub, text in (('base', 'extern u8 m[32];\n'), ('head', 'extern u8 m[32];\n')):
                (root / sub / 'src/m').mkdir(parents=True)
                (root / sub / 'src/m/a.c').write_text(text)
            (root / 'head/src/m/b.c').write_text('extern u8 m[3];\n')
            (root / 'head/config').mkdir()
            (root / 'head/config/names.tsv').write_text('0x8006CD10\tD_8006CD10\tm\tnote\n')
            with redirect_stdout(io.StringIO()) as out:
                self.assertEqual(D.check_data(root / 'head', root / 'head', root / 'base'), 1)
                self.assertEqual(D.check_data(root / 'base', root / 'base', root / 'base'), 0)
            self.assertIn('data declaration agreement FAIL: 1 new', out.getvalue())
            rows = (root / 'head/build/decl_data.tsv').read_text().splitlines()
            self.assertEqual(len(rows), 3)
            self.assertTrue(rows[1].startswith('m\t0x8006CD10\tsize mismatch\tdecl\tsrc/m/a.c:1\t'))


    def test_a_respelled_disagreement_is_not_new(self):
        def run(base, head, rows):
            with tempfile.TemporaryDirectory() as td:
                for sub, files in (('base', base), ('head', head)):
                    for name, text in files.items():
                        (Path(td) / sub / 'src/m').mkdir(parents=True, exist_ok=True)
                        (Path(td) / sub / 'src/m' / name).write_text(text)
                    (Path(td) / sub / 'config').mkdir()
                (Path(td) / 'head/config/names.tsv').write_text(rows)
                with redirect_stdout(io.StringIO()):
                    return D.check_data(Path(td) / 'head', Path(td) / 'head', Path(td) / 'base')
        row = '0x80010000\tD_80010000\trecords\tnote\n'
        base = {'a.c': 'extern Old_Entry D_80010000[];\n', 'b.c': 'extern u8 D_80010000[];\n'}
        head = {'a.c': 'extern Record records[];\n', 'b.c': 'extern u8 records[];\n'}
        self.assertEqual(run(base, head, row), 0)
        self.assertEqual(run(base, head, ''), 1)                                          # no row: not the same object
        self.assertEqual(run(base, {**head, 'b.c': 'extern u16 records[];\n', 'c.c': 'extern u8 records[];\n'}, row), 1)
        self.assertEqual(run(base, {**head, 'b.c': 'extern u8 records[4];\n'}, row), 1)   # another size
        same = {'a.c': 'extern u8 D_80010000[];\n', 'b.c': 'extern u8 D_80010000[];\n'}
        self.assertEqual(run(same, head, row), 1)                                         # agreed on BASE


class TreeTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / 'src/m').mkdir(parents=True)
        (self.root / 'include/m').mkdir(parents=True)
        files = {
            'include/m/api.h': 'typedef struct Actor Actor;\ntypedef struct Rec Rec;\ns32 pick(Actor *a, s32 n);\n',
            'src/m/def.c': '#include "m/api.h"\ns32 pick(Actor *a, s32 n) { return n; }\n',
            'src/m/local.c': 's32 pick(struct Actor *a, s32 n);\nint use(struct Actor *a) { return pick(a, 1); }\n',
            'src/m/block.c': 'int use2(void *a) {\n    extern s32 pick(struct Actor *a, s32 n);\n    return pick(a, 1);\n}\n',
            'src/m/static_a.c': 'static void helper(int a) {}\n',
            'src/m/static_b.c': 'static void helper(Rec *a) {}\nvoid helper(Rec *a);\n',
        }
        for path, text in files.items():
            (self.root / path).write_text(text)
        git(self.root, 'init', '-q')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'base')
        self.base = git(self.root, 'rev-parse', 'HEAD')

    def retype(self):
        for path in ('include/m/api.h', 'src/m/def.c'):
            f = self.root / path
            f.write_text(f.read_text().replace('Actor *a', 'Rec *a').replace('pick(Actor', 'pick(Rec'))

    def test_consistent_tree_is_clean(self):
        self.assertEqual(D.check_tree(self.root, {'pick', 'helper'}), [])

    def test_retyped_definition_flags_stale_local_and_block_declarations(self):
        self.retype()
        problems = D.check_tree(self.root, {'pick'})
        self.assertEqual({(p['file'], p['line']) for p in problems},
                         {('src/m/local.c', 1), ('src/m/block.c', 2)})
        self.assertIn('Actor*', problems[0]['declared'])
        self.assertIn('Rec*', problems[0]['expected'])

    def test_changed_names_and_new_vs_existing(self):
        self.retype()
        self.assertEqual(D.changed_function_names(self.root, self.base, None), {'pick'})
        base_tree = D.C.materialize(self.root, self.base, self.root / 'out/base')
        new, existing = D.new_problems(base_tree, self.root, {'pick'})
        self.assertEqual(len(new), 2)
        self.assertEqual(existing, [])
        # an already-disagreeing declaration that does not change is not new
        git(self.root, 'commit', '-qam', 'retype')
        new2, existing2 = D.new_problems(base_tree, self.root, {'pick'})
        self.assertEqual(len(new2), 2)          # BASE agreed, so still new relative to BASE
        later = D.C.materialize(self.root, 'HEAD', self.root / 'out/later')
        new3, existing3 = D.new_problems(later, self.root, {'pick'})
        self.assertEqual((len(new3), len(existing3)), (0, 2))

    def test_a_return_width_the_floor_ledger_records_passes(self):
        import io
        import json
        for path in ('src/m/def.c', 'include/m/api.h', 'src/m/block.c'):
            f = self.root / path
            f.write_text('typedef int s32;\ntypedef short s16;\n' * path.startswith('include') + f.read_text().replace('s32 pick', 's16 pick'))
        ledger = self.root / 'ledger/prototype_floors.jsonl'
        ledger.parent.mkdir()

        def run(name='pick', path='src/m/local.c', reason='return_width', spelling='extern s32 pick(struct Actor *, s32)', head=None):
            row = {'name': name, 'blocking': [{'path': path, 'reason': reason, 'spelling': spelling}]}
            ledger.write_text(json.dumps(row) + '\n' if name else '')
            out = io.StringIO()
            return D.check_change(self.root, self.base, head or self.root, {'pick'}, out=out, data=False), out.getvalue()
        code, said = run()
        self.assertEqual(code, 0, said)
        self.assertIn('RECORDED RETURN WIDTH src/m/local.c:1: pick', said)
        self.assertIn('0 new disagreeing', said)
        for other in (dict(name=''), dict(name='other'), dict(path='src/m/block.c'), dict(reason='param_width'),
                      dict(spelling='void *pick()')):
            code, said = run(**other)
            self.assertEqual(code, 1, (other, said))
            self.assertIn('STALE DECLARATION src/m/local.c:1', said)
        # the rows of the commit when the tree has only src/ and include/
        run()
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'narrow')
        self.assertEqual(run(name='', head=D.C.materialize(self.root, 'HEAD', self.root / 'out/head'))[0], 0)
        # a parameter that disagrees too, and a sign: the row says nothing about them
        local = self.root / 'src/m/local.c'
        text = local.read_text()
        for wrong, spelling in (('s32 pick(struct Actor *a, u8 *n)', 's32 pick()'), ('unsigned short pick(struct Actor *a, s32 n)', 'unsigned short pick()')):
            local.write_text(text.replace('s32 pick(struct Actor *a, s32 n)', wrong))
            code, said = run(spelling=spelling)
            self.assertEqual(code, 1, said)

    def test_fixing_the_declaration_passes(self):
        self.retype()
        for path in ('src/m/local.c', 'src/m/block.c'):
            f = self.root / path
            f.write_text(f.read_text().replace('struct Actor *a', 'Rec *a'))
        self.assertEqual(D.check_tree(self.root, {'pick'}), [])

    def test_sdk_prototype_is_the_reference_for_a_library_function(self):
        (self.root / 'include/sdk').mkdir()
        (self.root / 'include/sdk/libgte.h').write_text('s32 rcos(s32);\n')
        (self.root / 'include/m/old.h').write_text('s32 rcos(s32, ...);\n')        # a stale module copy
        (self.root / 'src/m/trig.c').write_text('s32 rcos(s32, ...);\nint f(void) { return rcos(1, 2); }\n')
        problems = D.check_tree(self.root, {'rcos'})
        self.assertEqual({p['file'] for p in problems}, {'include/m/old.h', 'src/m/trig.c'})
        self.assertTrue(all(p['expected_at'].startswith('include/sdk/libgte.h') for p in problems))
        (self.root / 'include/sdk/libgte.h').unlink()           # without an SDK header every include/ prototype counts
        self.assertEqual(D.check_tree(self.root, {'rcos'}), [])

    def test_static_definitions_are_per_file(self):
        self.assertEqual(D.check_tree(self.root, {'helper'}), [])
        f = self.root / 'src/m/static_b.c'
        f.write_text('static void helper(Actor *a) {}\nvoid helper(Rec *a);\n')
        problems = D.check_tree(self.root, {'helper'})
        self.assertEqual([(p['file'], p['line']) for p in problems], [('src/m/static_b.c', 2)])

    def test_lint_closure_hook_fails_on_stale_declaration(self):
        import argparse
        import lint_closure
        self.retype()
        args = argparse.Namespace(base=self.base)
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(lint_closure.decl_check(args, self.root, self.root, ['pick'], {}), 1)
            self.assertEqual(lint_closure.decl_check(args, self.root, self.root, [], {}), 0)
        self.assertIn('declaration agreement FAIL', out.getvalue())

    def test_void_pointer_stale_is_reported_not_failing_by_default(self):
        (self.root / 'src/m/voidp.c').write_text('s32 pick(void *a, s32 n);\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'void decl')
        base = git(self.root, 'rev-parse', 'HEAD')
        self.retype()
        base_tree = D.C.materialize(self.root, base, self.root / 'out/base')
        self.assertEqual(D.check_tree(self.root, {'pick'}) and [p['file'] for p in D.check_tree(self.root, {'pick'})],
                         ['src/m/block.c', 'src/m/local.c'])
        stale = D.void_pointer_stale(base_tree, self.root, {'pick'})
        self.assertEqual([p['file'] for p in stale], ['src/m/voidp.c'])
        with redirect_stdout(io.StringIO()) as out:
            code = D.check_change(self.root, base, self.root, {'pick'}, base_tree=base_tree)
        self.assertIn('VOID POINTER STALE src/m/voidp.c:1', out.getvalue())
        self.assertIn('void_pointer_stale 1 (report-only)', out.getvalue())
        self.assertEqual(code, 1)         # the two plain disagreements still fail
        for path in ('src/m/local.c', 'src/m/block.c'):
            f = self.root / path
            f.write_text(f.read_text().replace('struct Actor *a', 'Rec *a'))
        with redirect_stdout(io.StringIO()):
            self.assertEqual(D.check_change(self.root, base, self.root, {'pick'}, base_tree=base_tree), 0)
            self.assertEqual(D.check_change(self.root, base, self.root, {'pick'}, base_tree=base_tree,
                                            fail_void=True), 1)
            self.assertEqual(D.main([base, '--root', str(self.root), '--fail-void']), 1)
            self.assertEqual(D.main([base, '--root', str(self.root)]), 0)

    def test_unchanged_void_declaration_is_not_reported(self):
        (self.root / 'src/m/voidp.c').write_text('s32 pick(void *a, s32 n);\n')
        self.retype()
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'retyped with stale void decl')
        later = git(self.root, 'rev-parse', 'HEAD')
        (self.root / 'src/m/def.c').write_text(
            (self.root / 'src/m/def.c').read_text() + '/* comment only */\n')
        git(self.root, 'commit', '-qam', 'comment')
        base_tree = D.C.materialize(self.root, later, self.root / 'out/later')
        self.assertEqual(D.void_pointer_stale(base_tree, self.root, {'pick'}), [])

    def test_base_tree_is_reused_not_rematerialised(self):
        self.retype()
        base_tree = D.C.materialize(self.root, self.base, self.root / 'out/base')
        calls = []
        original = D.C.materialize
        D.C.materialize = lambda *a, **k: calls.append(a) or original(*a, **k)
        try:
            with redirect_stdout(io.StringIO()):
                D.check_change(self.root, self.base, self.root, {'pick'}, base_tree=base_tree)
                self.assertEqual(calls, [])
                D.check_change(self.root, self.base, self.root, {'pick'})
        finally:
            D.C.materialize = original
        self.assertEqual(len(calls), 1)

    def test_renamed_file_keeps_existing_disagreement_existing(self):
        self.retype()
        git(self.root, 'commit', '-qam', 'retype')
        base = git(self.root, 'rev-parse', 'HEAD')
        base_tree = D.C.materialize(self.root, base, self.root / 'out/renamed_base')
        git(self.root, 'mv', 'src/m/local.c', 'src/m/local_moved.c')
        git(self.root, 'commit', '-qm', 'rename')
        new, existing = D.new_problems(base_tree, self.root, {'pick'}, {'src/m/local_moved.c': 'src/m/local.c'})
        self.assertEqual(sorted(p['file'] for p in existing), ['src/m/block.c', 'src/m/local_moved.c'])
        self.assertEqual(new, [])
        new, existing = D.new_problems(base_tree, self.root, {'pick'})        # rename unknown: looks new
        self.assertEqual([p['file'] for p in new], ['src/m/local_moved.c'])

    def test_first_name_of_an_address_symbol_maps_to_the_symbol(self):
        (self.root / 'config').mkdir(exist_ok=True)
        (self.root / 'config/names.tsv').write_text('0x80010000\tfunc_80010000\tpick\tthe function\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'names')
        base = git(self.root, 'rev-parse', 'HEAD')
        with (self.root / 'config/names.tsv').open('a') as table:
            table.write('0x80020000\tfunc_80020000\tchoose\tno name before\n')
        self.assertEqual(D.function_renames(self.root, base), {'choose': {'func_80020000'}})

    def test_per_image_function_rename_keeps_existing_disagreement_existing(self):
        self.retype()
        (self.root / 'config').mkdir(exist_ok=True)
        (self.root / 'config/names.tsv').write_text('0x80010000\tfunc_80010000\tpick\tthe function\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'retype')
        base = git(self.root, 'rev-parse', 'HEAD')
        base_tree = D.C.materialize(self.root, base, self.root / 'out/fn_base')
        for path in ('include/m/api.h', 'src/m/def.c', 'src/m/local.c', 'src/m/block.c'):
            f = self.root / path
            f.write_text(f.read_text().replace('pick(', 'choose('))
        with (self.root / 'config/names.tsv').open('a') as table:
            table.write('0x80010000\tfunc_80010000\tchoose\tanother image\'s function at this address\n')
        renames = D.function_renames(self.root, base)
        self.assertEqual(renames, {'choose': {'pick'}})
        new, existing = D.new_problems(base_tree, self.root, {'choose'}, None, renames)
        self.assertEqual((new, sorted(p['file'] for p in existing)), ([], ['src/m/block.c', 'src/m/local.c']))
        new, existing = D.new_problems(base_tree, self.root, {'choose'})      # rename unknown: looks new
        self.assertEqual(sorted(p['file'] for p in new), ['src/m/block.c', 'src/m/local.c'])
        (self.root / 'src/m/local.c').write_text('s32 choose(Actor *a);\nint use(void) { return 0; }\n')
        new, _ = D.new_problems(base_tree, self.root, {'choose'}, None, renames)   # a changed type is new
        self.assertEqual([p['file'] for p in new], ['src/m/local.c'])

    def kinds_case(self, base_decl, head_decl, head_def='void *alloc(s32 flags, Rec **head)', extra=None, names=None):
        """BASE: alloc defined as `void *alloc(s32 flags, Rec **head)`, src/m/user.c declares base_decl; HEAD
        changes the definition to head_def and the declaration to head_decl (one line lower).  (code, output);
        self.case_base is the BASE commit.  names: check these names instead of the changed ones."""
        (self.root / 'src/m/alloc.c').write_text('#include "m/api.h"\nvoid *alloc(s32 flags, Rec **head) { return 0; }\n')
        (self.root / 'src/m/user.c').write_text('/* allocator users */\n' + base_decl + '\nint user(void) { return 0; }\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'allocator')
        base = self.case_base = git(self.root, 'rev-parse', 'HEAD')
        (self.root / 'src/m/alloc.c').write_text('#include "m/api.h"\n' + head_def + ' { return 0; }\n')
        (self.root / 'src/m/user.c').write_text('/* allocator users */\n/* moved down */\n' + head_decl +
                                                '\nint user(void) { return 0; }\n' + (extra or ''))
        with redirect_stdout(io.StringIO()) as out:
            code = D.main([base, '--root', str(self.root), '--fail-new', '--no-data'] + (['--names', names] if names else []))
        return code, out.getvalue()

    def test_same_kinds_with_both_return_types_changed_is_already(self):
        # the node allocator case: the definition and the declaration both return the node header now; the
        # declaration's integer second parameter disagreed with the pointer on BASE and still does
        code, out = self.kinds_case('extern void *alloc(s32 flags, s32 head);',
                                    'extern ObjectNodeHeader *alloc(s32 flags, s32 head);',
                                    'ObjectNodeHeader *alloc(s32 flags, Rec **head)')
        self.assertEqual(code, 0, out)
        self.assertIn('declaration agreement PASS: 0 new disagreeing declarations (1 already disagreed', out)
        self.assertIn('ALREADY DISAGREED src/m/user.c:3: alloc', out)
        self.assertIn('[kinds: parameter 2; on BASE: parameter 2; on BASE `void* alloc(int, int)`]', out)
        self.assertNotIn('STALE DECLARATION', out)

    def test_a_kind_added_is_new(self):
        # the declaration's return type is left behind: return joins parameter 2
        code, out = self.kinds_case('extern void *alloc(s32 flags, s32 head);',
                                    'extern void *alloc(s32 flags, s32 head);',
                                    'ObjectNodeHeader *alloc(s32 flags, Rec **head)')
        self.assertEqual(code, 1, out)
        self.assertIn('STALE DECLARATION src/m/user.c:3: alloc', out)
        self.assertIn('[kinds: return, parameter 2] [on BASE: parameter 2]', out)
        self.assertIn('1 new disagreeing declarations (0 already', out)

    def test_another_position_going_wrong_is_new(self):
        code, out = self.kinds_case('extern void *alloc(s32 flags, s32 head);',
                                    'extern void *alloc(Rec *flags, s32 head);')
        self.assertEqual(code, 1, out)
        self.assertIn('[kinds: parameter 1, parameter 2] [on BASE: parameter 2]', out)

    def test_a_kind_removed_is_already(self):
        code, out = self.kinds_case('extern s16 alloc(s32 flags, s32 head);',
                                    'extern void *alloc(s32 flags, s32 head);')
        self.assertEqual(code, 0, out)
        self.assertIn('[kinds: parameter 2; on BASE: return, parameter 2; on BASE `short alloc(int, int)`]', out)

    def test_same_kind_with_another_wrong_type_is_a_failing_changed_disagreement(self):
        # the declaration's wrong integer at parameter 2 becomes another wrong integer: still `parameter 2`
        code, out = self.kinds_case('extern void *alloc(s32 flags, s32 head);', 'extern void *alloc(s32 flags, s16 head);')
        self.assertEqual(code, 1, out)
        self.assertIn('CHANGED DISAGREEMENT src/m/user.c:3: alloc', out)
        self.assertIn('[kinds: parameter 2; on BASE: parameter 2; on BASE `void* alloc(int, int)`] '
                      '[parameter 2: was int against Rec**, now short against Rec**] '
                      '[failing: a position still disagrees with another type]', out)
        self.assertIn('0 new disagreeing declarations (0 already disagreed on BASE, not failing); '
                      'unprototyped 0 new (0 already on BASE, not failing); changed disagreements 1 (1 failing)', out)
        self.assertNotIn('STALE DECLARATION', out)
        # the review's case: the declaration keeps its integer, the definition's pointer at that position is retyped
        (self.root / 'src/m/user.c').write_text('/* allocator users */\nextern void *alloc(s32 flags, s32 head);\n'
                                                'int user(void) { return 0; }\n')
        (self.root / 'src/m/alloc.c').write_text('#include "m/api.h"\nvoid *alloc(s32 flags, Actor **head) { return 0; }\n')
        with redirect_stdout(io.StringIO()) as more:
            self.assertEqual(D.main([self.case_base, '--root', str(self.root), '--fail-new', '--no-data']), 1)
        self.assertIn('[parameter 2: was int against Rec**, now int against Actor**] [failing', more.getvalue())

    def test_a_position_put_right_while_another_stays_wrong_is_printed_and_passes(self):
        code, out = self.kinds_case('extern void *alloc(Rec *flags, s32 head);', 'extern void *alloc(s32 flags, s32 head);')
        self.assertEqual(code, 0, out)
        self.assertIn('CHANGED DISAGREEMENT src/m/user.c:3: alloc', out)
        self.assertIn('[kinds: parameter 2; on BASE: parameter 1, parameter 2; on BASE `void* alloc(Rec*, int)`] '
                      '[parameter 1: was Rec* against int, now int against int] '
                      '[not failing: the changed positions now agree]', out)
        self.assertIn('declaration agreement PASS', out)
        self.assertIn('changed disagreements 1 (0 failing)', out)

    def test_an_unchanged_disagreement_is_already_not_changed(self):
        code, out = self.kinds_case('extern void *alloc(s32 flags, s32 head);', 'extern void *alloc(s32 flags, s32 head);',
                                    names='alloc')
        self.assertEqual(code, 0, out)
        self.assertIn('ALREADY DISAGREED src/m/user.c:3: alloc', out)
        self.assertIn('changed disagreements 0 (0 failing)', out)
        self.assertNotIn('CHANGED DISAGREEMENT', out)

    def test_several_definitions_compare_against_the_definition_base_used(self):
        # two definitions of one name, no image told: the declaration improves at parameters 2 and 3, so the
        # closest definition switches; against the one BASE was compared with nothing changed at its kinds
        (self.root / 'src/m/f1.c').write_text('#include "m/api.h"\nvoid twin(Rec *a) {}\n')
        (self.root / 'src/m/f2.c').write_text('#include "m/api.h"\ntypedef struct Other Other;\n'
                                              'void twin(Other *a, Rec *b, Rec *c) {}\n')
        (self.root / 'src/m/user.c').write_text('extern void twin(Actor *a, s16 b, s16 c);\n')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'twins')
        base = git(self.root, 'rev-parse', 'HEAD')
        (self.root / 'src/m/user.c').write_text('extern void twin(Actor *a, Rec *b, Rec *c);\n')
        with redirect_stdout(io.StringIO()) as out:
            code = D.main([base, '--root', str(self.root), '--fail-new', '--no-data'])
        self.assertEqual(code, 0, out.getvalue())
        self.assertIn('ALREADY DISAGREED src/m/user.c:1: twin', out.getvalue())
        self.assertIn('[reference: any definition (no image told)]', out.getvalue())
        # a wrong type changed at a position against that same definition still fails
        (self.root / 'src/m/user.c').write_text('extern void twin(Rec **a, s16 b, s16 c);\n')
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(D.main([base, '--root', str(self.root), '--fail-new', '--no-data']), 1)
        self.assertIn('[parameter 1: was Actor* against Rec*, now Rec** against Rec*] [failing', out.getvalue())

    def test_a_new_disagreeing_site_is_new(self):
        # a second declaration in the file where one already disagreed: the second is new, the first already
        code, out = self.kinds_case('extern void *alloc(s32 flags, s32 head);',
                                    'extern ObjectNodeHeader *alloc(s32 flags, s32 head);',
                                    'ObjectNodeHeader *alloc(s32 flags, Rec **head)',
                                    extra='int other(void) {\n    extern ObjectNodeHeader *alloc(s32 flags, s32 head);\n'
                                          '    return 0;\n}\n')
        self.assertEqual(code, 1, out)
        self.assertIn('STALE DECLARATION src/m/user.c:6: alloc', out)
        self.assertIn('[on BASE: no such site]', out)
        self.assertIn('ALREADY DISAGREED src/m/user.c:3: alloc', out)
        self.assertIn('1 new disagreeing declarations (1 already', out)
        # a disagreeing declaration in a file that had none
        (self.root / 'src/m/fresh.c').write_text('extern ObjectNodeHeader *alloc(s32 flags);\n')
        with redirect_stdout(io.StringIO()) as more:
            self.assertEqual(D.main([git(self.root, 'rev-parse', 'HEAD'), '--root', str(self.root),
                                     '--fail-new', '--no-data', '--names', 'alloc']), 1)
        self.assertIn('STALE DECLARATION src/m/fresh.c:1: alloc', more.getvalue())
        self.assertIn('[kinds: count] [on BASE: no such site]', more.getvalue())

    def test_a_declaration_moved_in_its_file_is_the_same_site(self):
        code, out = self.kinds_case('extern void *alloc(s32 flags, s32 head);', '/* nothing here */',
                                    'ObjectNodeHeader *alloc(s32 flags, Rec **head)',
                                    extra='int other(void) {\n    extern ObjectNodeHeader *alloc(s32 flags, s32 head);\n'
                                          '    return 0;\n}\n')
        self.assertEqual(code, 0, out)
        self.assertIn('ALREADY DISAGREED src/m/user.c:6: alloc', out)

    def test_the_closest_reference_gives_the_kinds(self):
        entry = lambda text: D.declarations(text, {'f'}, ALIASES)[0]
        decl = entry('s16 f(s32 a, s32 b);')
        self.assertEqual(D.disagreement_kinds(decl, entry('s16 f(s32 a, Rec *b) {}')), {'parameter 2'})
        self.assertEqual(D.disagreement_kinds(decl, entry('void f(Rec *a) {}')), {'return', 'count', 'parameter 1'})
        self.assertEqual(D.disagreement_kinds(entry('s16 f();'), entry('s16 f(Rec *a) {}')), frozenset())
        self.assertEqual(D.disagreement_kinds(entry('s16 f(void *a);'), entry('s16 f(Rec *a) {}')), frozenset())
        # several definitions: the kinds are those against the closest one
        (self.root / 'src/m/f1.c').write_text('void f(Rec *a) {}\n')
        (self.root / 'src/m/f2.c').write_text('s16 f(s32 a, Rec *b) {}\n')
        (self.root / 'src/m/f3.c').write_text('s16 f(s32 a, s32 b);\n')
        [problem] = D.check_tree(self.root, {'f'})
        self.assertEqual(problem['kinds'], {'parameter 2'})

    def block_case(self, base_decl, head_decl):
        """Only a block-scope declaration inside user() changes; the definition and every top-level line stay."""
        (self.root / 'src/m/alloc.c').write_text('#include "m/api.h"\nvoid *alloc(s32 flags, Rec **head) { return 0; }\n')
        body = 'int user(void) {\n    %s\n    return 0;\n}\n'
        (self.root / 'src/m/user.c').write_text(body % base_decl)
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'allocator')
        base = git(self.root, 'rev-parse', 'HEAD')
        (self.root / 'src/m/user.c').write_text(body % head_decl)
        with redirect_stdout(io.StringIO()) as out:
            code = D.main([base, '--root', str(self.root), '--fail-new', '--no-data'])
        return base, code, out.getvalue()

    def test_a_block_scope_declaration_made_unprototyped_is_checked(self):
        base, code, out = self.block_case('extern void *alloc(s32 flags, Rec **head);', 'extern void *alloc();')
        self.assertEqual(D.changed_function_names(self.root, base, None), {'alloc'})
        self.assertEqual(code, 1, out)
        self.assertIn('UNPROTOTYPED DECLARATION src/m/user.c:2: alloc', out)
        # the lint closure's plan carries the name to the same check
        plan = D.C.compute_closure(self.root, base, None, set())
        self.assertEqual((plan['functions'], plan['declaration_names']), ([], ['alloc']))

    def test_a_block_scope_declaration_made_to_disagree_is_checked(self):
        base, code, out = self.block_case('extern void *alloc(s32 flags, Rec **head);', 'extern void *alloc(s32 flags, s32 head);')
        self.assertEqual(code, 1, out)
        self.assertIn('STALE DECLARATION src/m/user.c:2: alloc', out)
        self.assertIn('[kinds: parameter 2] [on BASE: none]', out)
        _, code, out = self.block_case('extern void *alloc(s32 flags, s32 head);', 'extern void  *alloc(s32 flags, s32 head);')
        self.assertEqual(code, 0, out)       # spacing only: no shape changes, nothing to check

    def two_routines_case(self, base_text, head_text, names_rows=None, names=None):
        """src/m/user.c holds two routines; BASE and HEAD texts given; alloc's definition does not change.
        names_rows: config/names.tsv on BASE and HEAD; names: check these names, not the changed ones."""
        (self.root / 'src/m/alloc.c').write_text('#include "m/api.h"\nvoid *alloc(s32 flags, Rec **head) { return 0; }\n')
        (self.root / 'src/m/user.c').write_text(base_text)
        if names_rows:
            (self.root / 'config').mkdir(exist_ok=True)
            (self.root / 'config/names.tsv').write_text(names_rows[0])
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'two routines', '--allow-empty')
        base = git(self.root, 'rev-parse', 'HEAD')
        (self.root / 'src/m/user.c').write_text(head_text)
        if names_rows:
            (self.root / 'config/names.tsv').write_text(names_rows[1])
        with redirect_stdout(io.StringIO()) as out:
            code = D.main([base, '--root', str(self.root), '--fail-new', '--no-data'] + (['--names', names] if names else []))
        return code, out.getvalue()

    BAD = 'extern void *alloc(s32 flags, s32 head);'

    def test_a_block_scope_declaration_moved_into_another_routine_is_a_new_site(self):
        # the review's rewrite: a disagreeing block-scope extern deleted in one routine and the same text added in
        # another (with new calls through it) is another declaration, not the old one moved
        base = f'int first(void) {{\n    {self.BAD}\n    return 0;\n}}\nint second(void) {{\n    return 0;\n}}\n'
        head = f'int first(void) {{\n    return 0;\n}}\nint second(void) {{\n    {self.BAD}\n    return alloc(0, 0) != 0;\n}}\n'
        code, out = self.two_routines_case(base, head)
        self.assertEqual(code, 1, out)
        self.assertIn('STALE DECLARATION src/m/user.c:5: alloc', out)
        self.assertIn('[kinds: parameter 2] [on BASE: no such site]', out)
        # the same declaration taken out to file scope reaches every routine of the file: new as well
        code, out = self.two_routines_case(base, f'{self.BAD}\nint first(void) {{\n    return 0;\n}}\n'
                                                 'int second(void) {\n    return alloc(0, 0) != 0;\n}\n')
        self.assertEqual(code, 1, out)
        self.assertIn('[on BASE: no such site]', out)

    def test_block_scope_declarations_of_two_routines_pair_by_routine(self):
        # both routines declare alloc, the first one wrongly; HEAD puts the second routine first: in file order
        # the first routine's disagreeing declaration would take the second's agreeing BASE site and read as new
        good = 'extern void *alloc(s32 flags, Rec **head);'
        first = f'int first(void) {{\n    {self.BAD}\n    return 0;\n}}\n'
        second = f'int second(void) {{\n    {good}\n    return 1;\n}}\n'
        code, out = self.two_routines_case(first + second, second + first, names='alloc')
        self.assertEqual(code, 0, out)
        self.assertIn('ALREADY DISAGREED src/m/user.c:6: alloc', out)

    def test_a_renamed_enclosing_routine_keeps_its_block_scope_declaration(self):
        base = f'int first(void) {{\n    {self.BAD}\n    return 0;\n}}\n'
        head = 'int opening(void) {\n    extern void *alloc(s32 flag, s32 head);\n    return 0;\n}\n'
        rows = ('0x80010000\tfunc_80010000\tfirst\tthe routine\n',
                '0x80010000\tfunc_80010000\tfirst\tthe routine\n0x80010000\tfunc_80010000\topening\tits new name\n')
        code, out = self.two_routines_case(base, head, rows)
        self.assertEqual(code, 0, out)
        self.assertIn('ALREADY DISAGREED src/m/user.c:2: alloc', out)
        code, out = self.two_routines_case(base, head)            # the rename unknown: another routine's declaration
        self.assertEqual(code, 1, out)

    def test_a_new_unprototyped_declaration_fails(self):
        # a prototype replaced by `void *alloc();` hides the argument conversions at its calls
        code, out = self.kinds_case('extern void *alloc(s32 flags, Rec **head);', 'extern void *alloc();')
        self.assertEqual(code, 1, out)
        self.assertIn('UNPROTOTYPED DECLARATION src/m/user.c:3: alloc declared as `void* alloc()` (empty parentheses), '
                      'definition is `void* alloc(int, Rec**)` (src/m/alloc.c:2) [on BASE: none]', out)
        self.assertIn('0 new disagreeing declarations (0 already disagreed on BASE, not failing); '
                      'unprototyped 1 new (0 already on BASE, not failing)', out)
        self.assertNotIn('STALE DECLARATION', out)

    def test_an_unprototyped_declaration_already_on_base_is_counted_not_failing(self):
        code, out = self.kinds_case('extern void *alloc();', 'extern ObjectNodeHeader *alloc();',
                                    'ObjectNodeHeader *alloc(s32 flags, Rec **head)')
        self.assertEqual(code, 0, out)
        self.assertIn('unprototyped 0 new (1 already on BASE, not failing)', out)
        self.assertNotIn('UNPROTOTYPED DECLARATION', out)

    def test_an_unprototyped_declaration_that_also_disagrees_is_a_stale_declaration(self):
        code, out = self.kinds_case('extern void *alloc(s32 flags, Rec **head);', 'extern s16 alloc();')
        self.assertEqual(code, 1, out)
        self.assertIn('STALE DECLARATION src/m/user.c:3: alloc', out)
        self.assertIn('[kinds: return, unprototyped] [on BASE: none]', out)
        self.assertIn('unprototyped 0 new', out)

    def test_empty_parentheses_of_a_routine_without_parameters_and_void_are_not_unprototyped(self):
        entry = lambda text: D.declarations(text, {'f'}, ALIASES)[0]
        self.assertEqual(D.site_kinds(entry('s16 f();'), entry('s16 f(void) {}')), frozenset())
        self.assertEqual(D.site_kinds(entry('s16 f(void);'), entry('s16 f(Rec *a) {}')), {'count'})
        self.assertEqual(D.site_kinds(entry('s16 f();'), entry('s16 f(Rec *a) {}')), {'unprototyped'})
        self.assertEqual(D.site_kinds(entry('s16 f() {}'), entry('s16 f(Rec *a) {}')), frozenset())  # a definition
        # agreement itself is unchanged: C accepts the empty list, and it is no stale declaration
        self.assertTrue(D.agrees(entry('s16 f();'), entry('s16 f(Rec *a) {}')))
        (self.root / 'src/m/f1.c').write_text('s16 f(Rec *a) {}\n')
        (self.root / 'src/m/f2.c').write_text('s16 f();\n')
        self.assertEqual(D.check_tree(self.root, {'f'}), [])

    def test_unprototyped_census_lists_every_site(self):
        (self.root / 'src/m/f1.c').write_text('s16 f(Rec *a) {}\nvoid g(void) {}\n')
        (self.root / 'src/m/f2.c').write_text('s16 f();\nvoid g();\nint h(void) {\n    extern s16 f();\n    return f(0);\n}\n')
        found = D.unprototyped_census(self.root)
        self.assertEqual([(s['file'], s['line'], s['name']) for s in found], [('src/m/f2.c', 1, 'f'), ('src/m/f2.c', 4, 'f')])
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(D.main(['--unprototyped-census', '--root', str(self.root)]), 0)
        self.assertIn('unprototyped declarations: 2 sites of 1 names (0 also disagree otherwise)', out.getvalue())

    def test_disagreement_coverage_lists_sites_no_floor_or_hold_row_writes_down(self):
        import json
        self.retype()                                   # local.c and block.c now disagree with pick's definition
        (self.root / 'src/m/f1.c').write_text('s16 lone(Rec *a) {}\n')
        (self.root / 'src/m/f2.c').write_text('s16 lone(s32 a);\nint keep(Rec *a, s32 b) { return b; }\n')
        (self.root / 'src/m/f3.c').write_text('int keep(Rec *a, s16 b);\n')
        (self.root / 'ledger').mkdir()
        (self.root / 'ledger/prototype_floors.jsonl').write_text(json.dumps(dict(
            name='pick', blocking=[dict(declaration='src/m/local.c', spelling='s32 pick(Actor *, s32)')])) + '\n')
        holds = self.root / 'holds.tsv'
        holds.write_text('key\tfile\tfunction\tlink_address\toffset\treason_class\trelease\trt_checked\n'
                         'h1\tsrc/m/f3.c\tkeep\t\t\tother\t\tno evidence\n'
                         'h2\tsrc/m/elsewhere.c\tlone\t\t\tother\t\tno evidence\n')
        rows = D.disagreement_coverage(self.root, [holds])
        self.assertEqual([(p['file'], p['name'], p['floor'], p['floor_site'], bool(p['covered_by'])) for p in rows],
                         [('src/m/block.c', 'pick', True, False, True), ('src/m/f2.c', 'lone', False, False, False),
                          ('src/m/f3.c', 'keep', False, False, True), ('src/m/local.c', 'pick', True, True, True)])
        out_tsv = self.root / 'out/coverage.tsv'
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(D.main(['--disagreement-coverage', '--root', str(self.root), '--covered', str(holds),
                                     '--out', str(out_tsv)]), 0)
            self.assertEqual(D.main(['--disagreement-coverage', '--root', str(self.root), '--covered', str(holds),
                                     '--fail-uncovered']), 1)
        text = out.getvalue()
        self.assertIn('UNCOVERED DISAGREEMENT src/m/f2.c:1: lone declared as `short lone(int)`', text)
        self.assertIn('disagreement coverage PASS: 4 disagreeing declaration sites of 3 names; floor rows (by name) 2 '
                      "(1 citing the site's file); holds or accept rows 1; UNCOVERED 1 sites of 1 names (report-only)", text)
        self.assertIn('disagreement coverage FAIL', text)
        table = out_tsv.read_text().splitlines()
        self.assertEqual(table[0].split('\t')[-3:], ['floor_cites_site', 'covered_by', 'status'])
        self.assertEqual(sum(1 for line in table if line.endswith('\tUNCOVERED')), 1)

    def header_case(self, known=None, floor=False):
        """range_of returns u16 and takes two u32; level.h still declares it as before and no unit includes both"""
        (self.root / 'src/m/range.c').write_text('#include "m/range.h"\nu16 range_of(u32 a, u32 b) { return a + b; }\n')
        (self.root / 'include/m/range.h').write_text('u16 range_of(u32 a, u32 b);\nvoid same(Rec *a);\ns16 old();\n')
        (self.root / 'include/m/level.h').write_text('extern u16 range_of(s32 low, u16 high);\nvoid same(struct Rec *b);\n'
                                                     's16 old(s32 a);\n')
        if floor:
            (self.root / 'ledger').mkdir(exist_ok=True)
            (self.root / 'ledger/prototype_floors.jsonl').write_text('{"name": "range_of", "blocking": '
                                                                     '[{"path": "include/m/level.h"}]}\n')
        if known is not None:
            (self.root / 'config/lint').mkdir(parents=True, exist_ok=True)
            (self.root / 'config/lint/header_declarations.tsv').write_text(known)
        with redirect_stdout(io.StringIO()) as out:
            return D.main(['--headers', '--root', str(self.root)]), out.getvalue()

    def test_two_headers_that_declare_one_routine_differently_fail(self):
        code, out = self.header_case(floor=True)          # the floor row of the name excuses it elsewhere, not here
        self.assertEqual(code, 1, out)
        self.assertIn('HEADER DECLARATION include/m/level.h:1: `unsigned short range_of(int, unsigned short)`, but the '
                      'definition at src/m/range.c:2 is `unsigned short range_of(unsigned, unsigned)` '
                      '[kinds: parameter 1, parameter 2]', out)
        self.assertNotIn('same', out.split('header declarations')[0])      # `struct Rec` and `Rec` are one type
        self.assertNotIn(' old(', out)                                     # `()` is no difference by itself

    def test_a_known_header_disagreement_passes_and_a_settled_row_is_named(self):
        row = 'range_of\tinclude/m/level.h\tdefinition\tparameter 1'
        code, out = self.header_case(f'# routine\theader\n{row}, parameter 2\ngone\tinclude/m/level.h\tdefinition\treturn\n')
        self.assertEqual(code, 0, out)
        self.assertNotIn('HEADER DECLARATION', out)
        self.assertIn('SETTLED, remove from the known list: gone include/m/level.h', out)
        self.assertEqual(self.header_case(row + '\n')[0], 1)       # it now differs in more than the row allows

    def test_a_routine_without_a_definition_is_compared_between_headers_and_the_sdk_header_leads(self):
        (self.root / 'include/sdk').mkdir(parents=True)
        (self.root / 'include/sdk/lib.h').write_text('int Reset(void);\n')
        for name in 'xy':
            (self.root / f'include/m/{name}.h').write_text('void Reset(int a);\n')
        (self.root / 'include/m/z.h').write_text('int Other(int a);\n')
        found = D.header_conflicts(self.root)
        self.assertEqual([(c['site']['file'], c['how'], c['against_at'], sorted(c['kinds'])) for c in found],
                         [(f'include/m/{n}.h', 'header', 'include/sdk/lib.h:1', ['count', 'return']) for n in 'xy'])

    def test_a_header_is_compared_with_the_definition_of_its_own_image(self):
        # two overlays define one name with different parameters: neither header is wrong
        for name, kind in (('one', 's16'), ('two', 's32')):
            (self.root / f'src/m/{name}.c').write_text(f'void step({kind} a) {{}}\n')
            (self.root / f'include/m/{name}.h').write_text(f'void step({kind} a);\n')
        self.assertEqual(D.header_conflicts(self.root), [])
        (self.root / 'include/m/two.h').write_text('void step(s16 a);\n')
        self.assertEqual([(c['site']['file'], c['how']) for c in D.header_conflicts(self.root)],
                         [('include/m/two.h', 'definition')])

    def test_edited_callback_declaration_does_not_fail(self):
        (self.root / 'include/m/api.h').write_text(
            (self.root / 'include/m/api.h').read_text() + 'void on(void (*cb)(Actor *a, s32 n), s32 k);\n')
        (self.root / 'src/m/on.c').write_text('void on(void (*handler)(struct Actor *, int), int count) {}\n')
        self.assertEqual(D.check_tree(self.root, {'on'}), [])

    def test_main_exit_codes(self):
        self.retype()
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(D.main([self.base, '--root', str(self.root), '--fail-new']), 1)
            self.assertEqual(D.main([self.base, '--root', str(self.root)]), 0)
        self.assertIn('STALE DECLARATION src/m/local.c:1', out.getvalue())
        self.assertIn('declaration agreement FAIL: 2 new', out.getvalue())



class NameAddressTests(unittest.TestCase):
    def test_a_family_name_binds_its_canonical_address_not_a_placed_copy(self):
        # config/names.tsv is address-ordered, so a copy below its canonical row comes first
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'config').mkdir()
            (root / 'config/names.tsv').write_text(
                '0x80016000\tfunc_80016000\tfirst\tcopy_of=0x80040000; same words\n'
                '0x80040000\tfunc_80040000\tfirst\tcanonical\n')
            out = D.name_addresses(root)
            self.assertEqual(out['first'], '0x80040000')
            self.assertEqual(out['func_80016000'], '0x80016000')


if __name__ == '__main__':
    unittest.main()
