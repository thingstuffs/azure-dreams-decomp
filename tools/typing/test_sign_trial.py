"""sign_trial: the opposite-sign compile trial and the per-cast removal trial, with a stand-in compiler.

    python3 -m unittest tools.typing.test_sign_trial
"""
from pathlib import Path
import re
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import sign_trial as T  # noqa: E402

HEADER = '''typedef struct Rec {
    int pad;
    u16 timer;   /* the field under trial */
    u16 other;
} Rec;
'''


def fake_compile(root):
    """Stand-in 'compiler': a function's code is a lh when its field read is signed (field declared s16
    or a (s16) cast is present) and an lhu otherwise; a compare of the field always needs the sign."""
    def compile_tus(tus):
        out = {}
        header = (Path(root) / 'include/rec.h').read_text()
        declared = 's16' if re.search(r's16\s+timer;', header) else 'u16'
        for tu in tus:
            text = (Path(root) / tu).read_text()
            funcs = {}
            for m in re.finditer(r'(\w+)\(Rec \*r\)\s*\{(.*?)\n\}', text, re.S):
                lines = []
                for stmt in m[2].split(';'):
                    if 'timer' not in stmt:
                        continue
                    cast = '(s16)' in stmt
                    signed = declared == 's16' or cast
                    if '<' in stmt:                       # a compare needs a signed load whatever the declaration
                        lines.append('lh' if signed else 'lhu')
                    else:                                 # a copy is sign-neutral
                        lines.append('lhu')
                funcs[m[1]] = lines
            out[tu] = funcs
        return out
    return compile_tus


class Base(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / 'include').mkdir()
        (self.root / 'src').mkdir()
        (self.root / 'include/rec.h').write_text(HEADER)

    def source(self, name, text):
        (self.root / 'src' / name).write_text('#include "rec.h"\n' + text)
        return 'src/' + name


TWO = '''typedef struct Inner { u16 timer; } Inner;
typedef struct Rec {
    int pad;
    u16 timer;
    Inner inner;
    struct Rec *next;
} Rec;
typedef struct Other { int pad; u16 timer; } Other;
'''


def two_record_compile(root):
    """Code of a function: its statements on Rec.timer follow Rec's declared sign (or a cast); statements on
    any other record's timer are a fixed opaque marker plus whether a (s16) cast sits on them."""
    def compile_tus(tus):
        out = {}
        header = (Path(root) / 'include/rec.h').read_text()
        rec = header.split('} Rec;')[0]
        declared = 's16' if re.search(r's16\s+timer;', rec) else 'u16'
        for tu in tus:
            text = (Path(root) / tu).read_text()
            funcs = {}
            for m in re.finditer(r'(\w+)\([^)]*\)\s*\{(.*?)\n\}', text, re.S):
                lines = []
                for stmt in m[2].split(';'):
                    if 'timer' not in stmt:
                        continue
                    if re.search(r'\bo->timer|\bi->timer', stmt):
                        lines.append('other' + (' cast' if '(s16)' in stmt else ''))
                    else:
                        lines.append('lh' if (declared == 's16' or '(s16)' in stmt) and '<' in stmt else 'lhu')
                funcs[m[1]] = lines
            out[tu] = funcs
        return out
    return compile_tus


class TypeResolutionTests(Base):
    def setUp(self):
        super().setUp()
        (self.root / 'include/rec.h').write_text(TWO)
        self.index = T.TypeIndex(self.root)

    def kind(self, text, base, field='timer', owner='Rec'):
        offset = text.index(base + '->' + field) if base + '->' + field in text else text.index(base)
        return self.index.resolver(owner)(text, offset, base)

    def test_locals_params_globals_chains_and_casts(self):
        text = ('static Other *gother;\nRec *grec;\n'
                'void f(Rec *r, Other *o, void *v)\n{\n    Rec *l;\n    x = r->timer + o->timer + l->timer;\n'
                '    y = l->next->timer + r->inner.timer + gother->timer + grec->timer;\n'
                '    z = ((Rec *)v)->timer + ((Other *)v)->timer + w->timer;\n}\n')
        self.assertEqual(self.kind(text, 'r'), 'match')
        self.assertEqual(self.kind(text, 'o'), 'other')
        self.assertEqual(self.kind(text, 'l'), 'match')
        self.assertEqual(self.kind(text, 'l->next'), 'match')
        self.assertEqual(self.kind(text, 'r->inner'), 'other')          # Inner.timer is another record's member
        self.assertEqual(self.kind(text, 'gother'), 'other')
        self.assertEqual(self.kind(text, 'grec'), 'match')
        self.assertEqual(self.kind(text, '((Rec *)v)'), 'match')
        self.assertEqual(self.kind(text, '((Other *)v)'), 'other')
        self.assertEqual(self.kind(text, 'w'), 'unresolved')           # undeclared: skipped, not stripped

    def test_header_globals_resolve_unless_the_tu_declares_the_name(self):
        self.index.add('typedef struct Twin {\n    u16 timer;\n} Twin;\n'
                       'extern struct Rec *header_rec;\nextern Other *header_other;\n'
                       'extern Rec *two_types;\nextern Twin *two_types;\n', 'g.h')
        text = 'void f(void)\n{\n    x = header_rec->timer + header_other->timer + two_types->timer;\n}\n'
        self.assertEqual(self.kind(text, 'header_rec'), 'match')
        self.assertEqual(self.kind(text, 'header_other'), 'other')
        self.assertEqual(self.kind(text, 'two_types'), 'unresolved')   # both types have the member: not guessed
        self.index.add('typedef struct Wrap { Rec rec; } Wrap;\nextern Rec *wrapped;\nextern Wrap *wrapped;\n', 'w.h')
        self.assertEqual(self.kind('void f(void)\n{\n    x = wrapped->timer;\n}\n', 'wrapped'), 'match')
        local = 'void f(void)\n{\n    Other *header_rec;\n    x = header_rec->timer;\n}\n'
        self.assertEqual(self.kind(local, 'header_rec'), 'other')

    def test_header_record_object_global_resolves(self):
        self.index.add('extern Rec placed_rec;\nextern Other placed_other;\n', 'p.h')
        text = 'void f(void)\n{\n    x = placed_rec.timer + placed_other.timer;\n}\n'
        self.assertEqual(self.kind(text, 'placed_rec'), 'match')
        self.assertEqual(self.kind(text, 'placed_other'), 'other')

    def test_bare_local_named_like_the_field_is_not_a_member_cast(self):
        self.assertEqual(T.field_casts('x = (s16)timer; y = (s16)r->timer;', T.SPELLINGS['s16'], 'timer'),
                         [(20, 5, 'r', 'match')])

    def test_tag_and_typedef_names_are_one_record(self):
        self.index.add('typedef struct RecTag { int a; u16 timer; } RecAlias;\n', 'x.h')
        self.assertTrue(self.index.same('RecTag', 'RecAlias'))
        self.assertFalse(self.index.same('Rec', 'RecAlias'))

    def test_base_before_walks_primaries(self):
        text = 'v = (s16)a->b[i + 1].timer;'
        pos = text.index('.timer')
        self.assertEqual(text[T.base_before(text, pos):pos], 'a->b[i + 1]')
        text = 'v = ((Rec *)p)->timer;'
        pos = text.index('->timer')
        self.assertEqual(text[T.base_before(text, pos):pos], '((Rec *)p)')


class CastChainTests(Base):
    """Casts on accesses through an explicit pointer cast, wrapped or stacked casts (the ACCURACY 139 review found
    identity casts like `(s16) (s16)((ActorRecord *)x)->action_timer` the trial did not see)."""

    def setUp(self):
        super().setUp()
        (self.root / 'include/rec.h').write_text(TWO)
        self.resolve = T.TypeIndex(self.root).resolver('Rec')

    def casts(self, text, spellings='s16'):
        return [(text[o:o + n], base, status)
                for o, n, base, status in T.field_casts(text, T.SPELLINGS[spellings], 'timer', self.resolve)]

    def test_base_stops_at_a_cast_and_a_keyword(self):
        for text, base in (('v = (s16)((Rec *)p)->timer;', '((Rec *)p)'),
                           ('return ((Rec *)p)->timer;', '((Rec *)p)'),
                           ('v = (u16) (s16)((Rec *)p)->timer;', '((Rec *)p)'),
                           ('v = get(x)->timer;', 'get(x)'),
                           ('v = (s16)((Rec *)p)[2].timer;', '((Rec *)p)[2]')):
            pos = text.index('timer') - (2 if text[text.index('timer') - 1] == '>' else 1)
            self.assertEqual(text[T.base_before(text, pos):pos], base, text)

    def test_casts_on_cast_chains_resolve_the_cast_record(self):
        text = ('void f(void *v)\n{\n    a = (s16)((Rec *)v)->timer;\n    b = (s16)((Other *)v)->timer;\n'
                '    c = (s16)((Rec *)v)->next->timer;\n    d = (s16)((Rec *)v)->inner.timer;\n'
                '    e = (s16)(((Rec *)v)->timer);\n    g = (s16)(((Rec *)v)->timer + 1);\n}\n')
        self.assertEqual(self.casts(text), [('(s16)', '((Rec *)v)', 'match'), ('(s16)', '((Other *)v)', 'other'),
                                            ('(s16)', '((Rec *)v)->next', 'match'),
                                            ('(s16)', '((Rec *)v)->inner', 'other'),
                                            ('(s16)', '((Rec *)v)', 'match')])

    def test_stacked_casts_count_once_each(self):
        text = 'void f(Rec *r)\n{\n    x = (u16) (s16)r->timer - 1;\n    y = (s16) (s16)((Rec *)r)->timer;\n}\n'
        self.assertEqual(self.casts(text), [('(s16)', 'r', 'match'), ('(s16)', '((Rec *)r)', 'match'),
                                            ('(s16)', '((Rec *)r)', 'match')])
        self.assertEqual(self.casts(text, 'u16'), [('(u16)', 'r', 'match')])
        stripped, count = T.strip_casts(text, T.SPELLINGS['s16'], 'timer', self.resolve)
        self.assertEqual(count, 3)
        self.assertIn('x = (u16) r->timer - 1;', stripped)
        self.assertIn('y =  ((Rec *)r)->timer;', stripped)

    def test_check_removal_sees_cast_chains_and_identity_casts(self):
        (self.root / 'include/rec.h').write_text(HEADER)
        self.source('a.c', 'void f(Rec *r) {\n    if ((s16)((Rec *)r)->timer < 0) g();\n}\n'
                           'void h(Rec *r) {\n    x = (s16)((Rec *)r)->timer;\n    y = (u16)((Rec *)r)->timer;\n}\n')
        result = T.check_removal(self.root, 'include/rec.h::Rec.timer', fake_compile(self.root))
        self.assertEqual([(r['line'], r['kind'], r['verdict']) for r in result['casts']],
                         [(3, 'opposite', 'NEEDED'), (6, 'opposite', 'NO-OP')])
        result = T.check_removal(self.root, 'include/rec.h::Rec.timer', fake_compile(self.root), identity=True)
        self.assertEqual([(r['line'], r['kind'], r['verdict']) for r in result['casts']],
                         [(3, 'opposite', 'NEEDED'), (6, 'opposite', 'NO-OP'), (7, 'identity', 'NO-OP')])
        self.assertIn('NO-OP   src/a.c:7 (u16) identity', T.format_removal(result))
        self.assertIn('(u16)((Rec *)r)->timer', (self.root / 'src/a.c').read_text())

    def test_store_casts_cover_the_whole_stored_value(self):
        text = ('void f(Rec *r, void *v)\n{\n    r->timer = (u16) (a + 1);\n    r->timer = (u16)b;\n'
                '    r->timer = (u16)a + 1;\n    ((Rec *)v)->timer = (s16) c->d;\n    r->timer == (u16)e;\n'
                '    r->timer = (u16) (a) + (b);\n}\n')
        rows = T.store_casts(text, 'timer', self.resolve)
        self.assertEqual([(text[o:o + n], base, status) for o, n, base, status in rows],
                         [('(u16)', 'r', 'match'), ('(u16)', 'r', 'match'), ('(s16)', '((Rec *)v)', 'match')])

    def test_check_removal_stores(self):
        (self.root / 'include/rec.h').write_text(HEADER)
        self.source('a.c', 'void f(Rec *r) {\n    r->timer = (u16) (r->timer - 1);\n}\n')
        result = T.check_removal(self.root, 'include/rec.h::Rec.timer', fake_compile(self.root), stores=True)
        self.assertEqual([(r['line'], r['kind'], r['verdict']) for r in result['casts']], [(3, 'store', 'NO-OP')])
        self.assertIn('(u16) (r->timer - 1)', (self.root / 'src/a.c').read_text())

    def test_trial_strips_cast_chain_casts(self):
        (self.root / 'include/rec.h').write_text(HEADER)
        self.source('a.c', 'void f(Rec *r) {\n    if ((s16)((Rec *)r)->timer < 0) g();\n}\n')
        result = T.trial(self.root, 'include/rec.h::Rec.timer', fake_compile(self.root))
        self.assertEqual((result['casts_now'], result['differing'], result['unresolved']), (1, 0, []))
        self.assertEqual(result['recommendation'], 'FLIP_CLEAN')


NESTED = '''typedef struct Rec {
    struct { unsigned short low; unsigned short high; } halves;
    union {
        int value;
        struct { unsigned short low; unsigned short high; } parts;
    } word;
    unsigned short high;
} Rec;
typedef struct Other { union { int value; struct { unsigned short low; unsigned short high; } parts; } word; } Other;
'''


class NestedPathTests(Base):
    """A member path into nested anonymous structs and unions: Rec.word.parts.high."""

    def setUp(self):
        super().setUp()
        (self.root / 'include/rec.h').write_text(NESTED)

    def test_declaration_is_the_nested_member(self):
        start, declared = T.field_declaration(NESTED, 'Rec.word.parts', 'high')
        self.assertEqual(declared, 'unsigned short')
        self.assertEqual(start, NESTED.index('unsigned short high; } parts'))
        flipped, _ = T.flip_declaration(NESTED, 'Rec.word.parts', 'high')
        self.assertIn('struct { unsigned short low; short high; } parts;', flipped)
        self.assertIn('struct { unsigned short low; unsigned short high; } halves;', flipped)
        self.assertEqual(T.field_declaration(NESTED, 'Rec', 'high')[0], NESTED.index('unsigned short high;\n} Rec'))
        with self.assertRaises(ValueError):
            T.field_declaration(NESTED, 'Rec.nothing', 'high')

    def test_only_the_path_on_the_record_resolves(self):
        resolve = T.TypeIndex(self.root).resolver('Rec.word.parts')
        text = ('void f(Rec *r, Other *o, void *v)\n{\n    a = (s16)r->word.parts.high;\n    b = (s16)r->halves.high;\n'
                '    c = (s16)o->word.parts.high;\n    d = (s16)((Rec *)v)->word.parts.high;\n    e = (s16)r->high;\n}\n')
        rows = [(base, status) for _, _, base, status in T.field_casts(text, T.SPELLINGS['s16'], 'high', resolve)]
        self.assertEqual(rows, [('r->word.parts', 'match'), ('r->halves', 'other'), ('o->word.parts', 'other'),
                                ('((Rec *)v)->word.parts', 'match'), ('r', 'other')])


def sign_compile(root):
    """Stand-in compiler that honours casts of both signs: a compare reads signed when a (s16) cast is
    present, or the field is declared s16 and no (u16) cast is present; copies are sign-neutral."""
    def compile_tus(tus):
        out = {}
        header = (Path(root) / 'include/rec.h').read_text()
        declared = 's16' if re.search(r's16\s+timer;', header) else 'u16'
        for tu in tus:
            text = (Path(root) / tu).read_text()
            funcs = {}
            for m in re.finditer(r'(\w+)\(Rec \*r\)\s*\{(.*?)\n\}', text, re.S):
                lines = []
                for stmt in m[2].split(';'):
                    if 'timer' not in stmt:
                        continue
                    signed = '(s16)' in stmt or (declared == 's16' and '(u16)' not in stmt)
                    lines.append(('lh' if signed else 'lhu') if '<' in stmt else 'lhu')
                funcs[m[1]] = lines
            out[tu] = funcs
        return out
    return compile_tus


class PlaceTests(Base):
    def test_place_counts_the_casts_the_flip_needs(self):
        # declared u16 with two needed (s16) compares and one unsigned compare: as s16 only the one unsigned
        # compare needs a (u16) cast, and the copy in h needs none
        self.source('a.c', 'void f(Rec *r) {\n    if ((s16)r->timer < 0) g();\n    if ((s16)r->timer < 1) g();\n}\n'
                           'void h(Rec *r) {\n    if (r->timer < 3) g();\n    x = r->timer;\n}\n')
        result = T.place(self.root, 'include/rec.h::Rec.timer', sign_compile(self.root))
        self.assertEqual(result['stripped'], {'s16': 2, 'u16': 0})
        self.assertEqual([(p['function'], p['line']) for p in result['placed']], [('h', 7)])
        self.assertEqual((result['unresolved'], result['still_differing'], result['applied']), ([], [], False))
        self.assertIn('u16 timer;', (self.root / 'include/rec.h').read_text())     # restored

    def test_place_apply_writes_the_flipped_tree(self):
        self.source('a.c', 'void f(Rec *r) {\n    if ((s16)r->timer < 0) g();\n}\n'
                           'void h(Rec *r) {\n    if (r->timer < 3) g();\n}\n')
        result = T.place(self.root, 'include/rec.h::Rec.timer', sign_compile(self.root), apply=True)
        self.assertTrue(result['applied'])
        self.assertIn('s16 timer;', (self.root / 'include/rec.h').read_text())
        text = (self.root / 'src/a.c').read_text()
        self.assertIn('if (r->timer < 0)', text)
        self.assertIn('if ((u16)r->timer < 3)', text)


class TwoRecordTrialTests(Base):
    def setUp(self):
        super().setUp()
        (self.root / 'include/rec.h').write_text(TWO)

    def test_only_the_named_records_casts_are_stripped(self):
        self.source('a.c', 'void f(Rec *r)\n{\n    if ((s16)r->timer < 0) g();\n}\n'
                           'void h(Other *o)\n{\n    x = (s16)o->timer;\n}\n')
        self.source('b.c', 'void k(Other *o)\n{\n    y = (s16)o->timer;\n}\n')
        result = T.trial(self.root, 'include/rec.h::Rec.timer', two_record_compile(self.root))
        self.assertEqual(result['tus'], ['src/a.c'])                     # b.c never touches Rec.timer
        self.assertEqual((result['casts_now'], result['differing']), (1, 0))
        self.assertEqual(result['recommendation'], 'FLIP_CLEAN')
        self.assertEqual(result['unresolved'], [])
        self.assertIn('(s16)o->timer', (self.root / 'src/a.c').read_text())

    def test_unresolved_sites_are_reported_and_not_stripped(self):
        self.source('a.c', 'void f(Rec *r)\n{\n    if ((s16)r->timer < 0) g();\n    x = (s16)mystery->timer;\n}\n')
        result = T.trial(self.root, 'include/rec.h::Rec.timer', two_record_compile(self.root))
        self.assertEqual(result['casts_now'], 1)
        self.assertEqual([(u['file'], u['base']) for u in result['unresolved']], [('src/a.c', 'mystery')])
        self.assertIn('unresolved base types', T.format_trial(result))

    def test_check_removal_ignores_other_records_casts(self):
        self.source('a.c', 'void f(Rec *r)\n{\n    if ((s16)r->timer < 0) g();\n}\n'
                           'void h(Other *o)\n{\n    x = (s16)o->timer;\n}\n')
        result = T.check_removal(self.root, 'include/rec.h::Rec.timer', two_record_compile(self.root))
        self.assertEqual([(r['line'], r['verdict']) for r in result['casts']], [(4, 'NEEDED')])


class DeclarationTests(unittest.TestCase):
    def test_spec_and_declaration(self):
        self.assertEqual(T.parse_spec('include/x.h::Rec.timer'), ('include/x.h', 'Rec', 'timer'))
        with self.assertRaises(ValueError):
            T.parse_spec('timer')
        start, declared = T.field_declaration(HEADER, 'Rec', 'timer')
        self.assertEqual(declared, 'u16')
        flipped, _ = T.flip_declaration(HEADER, 'Rec', 'timer')
        self.assertIn('s16 timer;', flipped)
        self.assertIn('u16 other;', flipped)
        with self.assertRaises(ValueError):
            T.field_declaration(HEADER.replace('int pad;', 'int pad[2];'), 'Rec', 'pad')

    def test_32_bit_field_types_and_casts(self):
        for declaration, opposite in (('int', 'unsigned int'), ('s32', 'u32')):
            header = HEADER.replace('int pad;', f'{declaration} pad;')
            flipped, declared = T.flip_declaration(header, 'Rec', 'pad')
            self.assertEqual(declared, declaration)
            self.assertIn(f'{opposite} pad;', flipped)
            self.assertEqual(T.flip_declaration(flipped, 'Rec', 'pad'), (header, opposite))

        text = 'a = (unsigned)p->pad; b = (uint32_t)p->pad; c = (int)p->pad;'
        stripped, count = T.strip_casts(text, T.SPELLINGS['u32'], 'pad')
        self.assertEqual((stripped, count), ('a = p->pad; b = p->pad; c = (int)p->pad;', 2))
        with self.assertRaises(ValueError):
            T.field_declaration(HEADER.replace('int pad;', 'long int pad;'), 'Rec', 'pad')

    def test_casts_on_the_field_only(self):
        text = ('a = (s16)r->timer; b = (s16)(r->timer); c = (s16)r->other; d = (s16)r->timer + 1;\n'
                'e = (s16)(r->timer + 1); f = (u16)r->timer; g = (short)p->q[2].timer;\n')
        stripped, count = T.strip_casts(text, T.SPELLINGS['s16'], 'timer')
        self.assertEqual(count, 4)
        self.assertEqual(stripped, 'a = r->timer; b = (r->timer); c = (s16)r->other; d = r->timer + 1;\n'
                                   'e = (s16)(r->timer + 1); f = (u16)r->timer; g = p->q[2].timer;\n')

    def test_split_functions_normalises_labels(self):
        asm = '\t.file "a.c"\nf:\n\tlhu $2,4($4)\n$L12:\n\tb $L12\ng:\n\tjr $31\n'
        self.assertEqual(T.split_functions(asm), {'f': ['\tlhu $2,4($4)', '$L:', '\tb $L'], 'g': ['\tjr $31']})


class TrialTests(Base):
    def test_clean_flip_when_every_cast_drops_and_code_is_identical(self):
        tu = self.source('a.c', 'void f(Rec *r) {\n    if ((s16)r->timer < 0) g();\n}\nvoid h(Rec *r) {\n    x = r->timer;\n}\n')
        result = T.trial(self.root, 'include/rec.h::Rec.timer', fake_compile(self.root))
        self.assertEqual(result['declared'], 'u16')
        self.assertEqual((result['casts_now'], result['differing']), (1, 0))
        self.assertEqual(result['recommendation'], 'FLIP_CLEAN')
        self.assertEqual(result['recommended_type'], 's16')
        self.assertEqual({(f['function'], f['status']) for f in result['functions']},
                         {('f', 'identical'), ('h', 'identical')})
        # everything is restored
        self.assertIn('u16 timer;', (self.root / 'include/rec.h').read_text())
        self.assertIn('(s16)r->timer', (self.root / tu).read_text())

    def test_keep_when_the_flip_needs_more_casts(self):
        # a declared u16 field compared unsigned: a signed declaration changes the code in every function
        # that compares it with no (s16) cast to strip
        self.source('a.c', 'void f(Rec *r) {\n    if (r->timer < 9) g();\n}\nvoid h(Rec *r) {\n    if (r->timer < 3) g();\n}\n')
        result = T.trial(self.root, 'include/rec.h::Rec.timer', fake_compile(self.root))
        self.assertEqual((result['casts_now'], result['differing']), (0, 2))
        self.assertEqual(result['recommendation'], 'KEEP')
        self.assertEqual({f['status'] for f in result['functions']}, {'differs'})
        self.assertEqual(result['recommended_type'], 'u16')

    def test_flip_better_when_fewer_functions_differ_than_casts_drop(self):
        self.source('a.c', 'void f(Rec *r) {\n    if ((s16)r->timer < 0) g();\n    if ((s16)r->timer < 1) g();\n}\n'
                           'void h(Rec *r) {\n    if (r->timer < 3) g();\n}\n')
        result = T.trial(self.root, 'include/rec.h::Rec.timer', fake_compile(self.root))
        self.assertEqual((result['casts_now'], result['differing']), (2, 1))
        self.assertEqual(result['recommendation'], 'FLIP_BETTER')

    def test_no_users(self):
        self.source('a.c', 'void f(Rec *r) {\n    x = r->other;\n}\n')
        result = T.trial(self.root, 'include/rec.h::Rec.timer', fake_compile(self.root), tus=['src/a.c'])
        self.assertEqual(result['recommendation'], 'NO_TUS')

    def test_restores_files_when_the_compile_fails(self):
        self.source('a.c', 'void f(Rec *r) {\n    x = (s16)r->timer;\n}\n')
        calls = []

        def broken(tus):
            calls.append(1)
            if len(calls) > 1:
                raise ValueError('boom')
            return fake_compile(self.root)(tus)
        with self.assertRaises(ValueError):
            T.trial(self.root, 'include/rec.h::Rec.timer', broken)
        self.assertIn('u16 timer;', (self.root / 'include/rec.h').read_text())
        self.assertIn('(s16)r->timer', (self.root / 'src/a.c').read_text())


class MemberAccessTests(Base):
    def setUp(self):
        super().setUp()
        (self.root / 'include/rec.h').write_text('typedef unsigned short u16;\n' + HEADER)

    def test_trial_only_with_unambiguous_member_and_safe_use(self):
        import cast_fold as F
        body = ('int f(Rec *p) {\n'
                '    *(short *)((char *)p + 4) += 3;\n'
                '    (*(short *)((char *)p + 4))--;\n'
                '    *(short *)((char *)p + 4) += 0x10000;\n'
                '    return *(short *)((char *)p + 4);\n}\n')
        rel = self.source('a.c', body)
        unit, error = F.A.clang_unit(str(self.root), rel, None)
        self.assertIsNone(error)
        (_, fn), = unit.functions({rel})
        ordinary, _ = F.scan_function(unit, rel, fn)
        self.assertEqual(ordinary, [])
        sites, _ = F.scan_function(unit, rel, fn, sign_candidate=T.sign_member)
        self.assertEqual([s['sign_use'] for s in sites], ['update', 'update', 'read'])
        self.assertEqual({s['new'] for s in sites}, {'p->timer'})
        for candidates in [[('x', 'u16'), ('y', 'u16')], [('x', 'u8')], [('x', 'volatile u16')]]:
            self.assertIsNone(T.sign_member(unit, 'short', candidates, {'castKind': 'LValueToRValue'}, {}))

    def test_outer_cast_removal_and_debt_guard(self):
        from unittest.mock import patch
        rel = self.source('a.c', 'int f(Rec *p) { return (short)(*(short *)((char *)p + 4)); }\n')
        requests = [dict(file=rel, function='f', record='Rec', offset='4')]

        def compile_tus(tus):
            return {rel: {'f': ['unchanged']}}

        with patch('cast_fold.physical_for', return_value=({rel: None}, {})):
            result = T.access_trials(self.root, requests, compile_tus)
            self.assertEqual(result[0]['new'], 'p->timer')
            self.assertTrue(result[0]['old'].startswith('(short)'))
            path = self.root / 'include/rec.h'
            path.write_text(path.read_text().replace('timer', 'as_u16'))
            result = T.access_trials(self.root, requests, compile_tus, apply=True)
            self.assertEqual(result[0]['reason'], 'new_sign_view')
            self.assertIn('*(short *)', (self.root / rel).read_text())
            path.write_text('#error damaged source\n' + path.read_text())
            result = T.access_trials(self.root, requests, compile_tus)
            self.assertEqual(result[0]['reason'], 'parse_error')

    def test_member_trial_restores_and_prunes(self):
        from unittest.mock import patch
        rel = self.source('a.c', 'int f(Rec *p) { return *(short *)((char *)p + 4); }\n')
        path = self.root / rel
        original = path.read_text()

        def compile_tus(tus):
            body = path.read_text()
            return {rel: {'f': ['(short)' in body or '*(short *)' in body]}}
        requests = [dict(file=rel, function='f', record='Rec', offset='4')]
        with patch('cast_fold.physical_for', return_value=({rel: None}, {})):
            result = T.access_trials(self.root, requests, compile_tus)
            self.assertEqual(result[0]['new'], '(short)p->timer')
            self.assertEqual(path.read_text(), original)
            T.access_trials(self.root, requests, compile_tus, apply=True)
            self.assertIn('return (short)p->timer;', path.read_text())
            self.assertEqual(T.access_trials(self.root, requests, compile_tus)[0]['status'], 'held')


class RemovalTests(Base):
    def test_noop_casts_are_found_one_at_a_time(self):
        self.source('a.c', 'void f(Rec *r) {\n    x = (s16)r->timer;\n}\n'
                           'void h(Rec *r) {\n    if ((s16)r->timer < 0) g();\n}\n')
        result = T.check_removal(self.root, 'include/rec.h::Rec.timer', fake_compile(self.root))
        self.assertEqual([(r['line'], r['verdict']) for r in result['casts']], [(3, 'NO-OP'), (6, 'NEEDED')])
        self.assertEqual(result['noops'], 1)
        self.assertEqual(result['casts'][1]['functions'], ['h'])
        self.assertIn('(s16)r->timer', (self.root / 'src/a.c').read_text().split('void h')[0])

    def test_main_formats(self):
        text = T.format_trial(dict(spec='s', declared='u16', flipped='s16', status='ok', tus=['a.c'],
                                   stripped={'a.c': 2}, casts_now=2, differing=0, functions=[], recommendation='FLIP_CLEAN',
                                   recommended_type='s16'))
        self.assertIn('recommendation: FLIP_CLEAN -> declare s16', text)


if __name__ == '__main__':
    unittest.main()
