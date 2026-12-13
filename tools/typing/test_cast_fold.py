"""Test the scope filters of the field-access folder."""

from collections import Counter
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from tools.typing import cast_fold


class CastFoldTests(unittest.TestCase):
    def folds(self, source, **kwargs):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / 'unit.c').write_text(source)
            unit, error = cast_fold.A.clang_unit(root, 'unit.c')
            self.assertIsNone(error)
            sites = []
            for file, fn in unit.functions():
                sites.extend(cast_fold.scan_function(unit, file, fn, **kwargs)[0])
            edits = cast_fold.select_edits(sites)
            cast_fold.apply_edits(root, edits)
            return (root / 'unit.c').read_text()

    def test_callback_signature_and_indirection(self):
        source = """\
typedef int Word;
typedef void (*Other)(void *);
typedef int (*Operation)(int);
typedef struct Table { int n; Operation op; } Table;
int call(Table *t) { return (*(Word (**)(Word))((char *)t + 4))(2); }
void wrong(Table *t, Other f) { *(Other *)((char *)t + 4) = f; }
void unprototyped(Table *t) { (*(int (**)())((char *)t + 4))(); }
"""
        self.assertEqual(self.folds(source), source.replace('(*(Word (**)(Word))((char *)t + 4))', 't->op'))

    def test_only_self_defined_identifier_can_supply_the_base(self):
        source = """\
typedef struct Table { int n; int value; } Table;
#define self self
#define alias self
#define get(p) (*(int *)((char *)p + 4))
int read(Table *self) {
    return *(int *)((char *)self + 4) + *(int *)((char *)alias + 4) + get(self);
}
"""
        self.assertEqual(self.folds(source), source.replace('*(int *)((char *)self + 4)', 'self->value'))

    def test_exact_addresses_and_redundant_object_view(self):
        source = """\
typedef unsigned char Byte;
typedef struct Table { int n; Byte data[8]; } Table;
void consume(Byte *, Table *);
void update(Table *t) {
    Table obj;
    Byte *p = (Byte *)t + 6;
    consume(((Byte *)&obj + 4), (void *)&obj);
    p = (Byte *)t + 7;
}
"""
        self.assertEqual(self.folds(source), source)
        expected = source.replace('(Byte *)t + 6', '&t->data[2]').replace('(Byte *)t + 7', '&t->data[3]')
        expected = expected.replace('((Byte *)&obj + 4), (void *)&obj', '&obj.data[0], &obj')
        self.assertEqual(self.folds(source, addresses=True), expected)
        self.assertEqual(self.folds(expected, addresses=True), expected)

    def test_address_refusals(self):
        source = """\
typedef struct Table { int n; unsigned char data[4]; char pad[8]; } Table;
void consume(void *);
void chars(char *);
#define OFFSET 4
void update(Table *t, const Table *c, int i) {
    chars((char *)t + 4);
    consume((unsigned char *)t + i);
    consume((unsigned char *)t + (_Bool)4);
    consume((unsigned char *)t + OFFSET);
    consume((unsigned char *)c + 4);
    consume((char *)t + 8);
    consume((unsigned char *)t + 16);
    consume((Table *)((unsigned char *)t + 4));
    consume((unsigned char *)t + 4 + i);
}
"""
        self.assertEqual(self.folds(source, addresses=True), source)

    def test_byte_address_converted_to_void_pointer(self):
        source = """\
typedef struct Table { int n; int data; } Table;
void consume(void *);
void update(Table *t) { consume((unsigned char *)t + 4); }
"""
        self.assertEqual(self.folds(source, addresses=True),
                         source.replace('(unsigned char *)t + 4', '&t->data'))

    def test_converted_byte_cursor_is_not_a_single_field(self):
        source = """\
typedef struct Table { int n; unsigned char r, g, b; } Table;
void fill(signed char *p) { p[0] = p[1] = p[2] = 0; }
void update(Table *t) { fill((unsigned char *)t + 4); }
"""
        self.assertEqual(self.folds(source, addresses=True), source)

    def test_review_does_not_depend_on_positions_or_add_duplicate_sites(self):
        site = dict(file='a.c', func='f', record='T', offset=4, old='a', new='b')
        moved = dict(site, start=50)
        review = cast_fold.reviewed_edits
        self.assertEqual(review({'a.c': [moved]}, [site]), {'a.c': [moved]})
        self.assertEqual(review({'a.c': [moved, site]}, [site]), {})
        self.assertEqual(review({'a.c': [dict(site, new='c')]}, [site]), {})

    def check_objects(self, differs, source=None, consumers=('unit.c', 'module.c')):
        import layout_compile_identity as compiler
        import sweep_bytes_trials as trials

        source = source or """\
typedef struct Table { int a, b; } Table;
int f(Table *p) {
    *(int *)((char *)p + 4) = 1;
    return *(int *)p;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            subprocess.check_call(['git', 'init', '-q'], cwd=root)
            path = root / 'unit.c'
            path.write_text(source)
            stamp = path.stat().st_mtime_ns
            unit, error = cast_fold.A.clang_unit(root, path.name)
            self.assertIsNone(error)
            sites = [s for file, fn in unit.functions() for s in cast_fold.scan_function(unit, file, fn)[0]]
            refused = {path.name: Counter()}

            def capture(root, tu, recipe):
                different = differs(tu, path.read_text())
                return dict(source=tu, raw_sha256='raw', canonical_object_sha256='obj',
                            canonical_assembly_sha256='asm', variant_raw_sha256={'other': str(different)})

            with patch.object(compiler, 'production_recipes', return_value={}), \
                    patch.object(compiler, 'recipes', return_value=(dict.fromkeys(consumers), {})), \
                    patch.object(trials, 'dependency_scope', return_value={path.name: consumers}), \
                    patch.object(compiler, 'capture_one', side_effect=capture):
                kept = cast_fold.checked_edits(root, {path.name: sites}, refused, 1)
            self.assertEqual(path.read_text(), source)
            self.assertEqual(path.stat().st_mtime_ns, stamp)
            return [s['new'] for s in kept.get(path.name, [])], dict(refused[path.name])

    def test_exact_store_changes_a_secondary_consumer(self):
        self.assertEqual(self.check_objects(lambda tu, text: tu == 'module.c' and 'p->b' in text),
                         (['p->a'], {'access:object_changed': 1}))

    def test_exact_load_changes_an_object(self):
        self.assertEqual(self.check_objects(lambda tu, text: 'p->a' in text),
                         (['p->b'], {'access:object_changed': 1}))

    def test_combined_folds_change_an_object(self):
        self.assertEqual(self.check_objects(lambda tu, text: text.count('p->') == 2),
                         ([], {'combined:object_changed': 2}))

    def test_uncompiled_source_does_not_pass(self):
        self.assertEqual(self.check_objects(lambda tu, text: False, consumers=()),
                         ([], {'no_consumer': 2}))

    def test_identical_update_cannot_add_a_sign_view(self):
        source = """\
typedef struct Timer { unsigned short u; } Timer;
typedef struct Table { int a; Timer timer; } Table;
void f(Table *p) { (*(unsigned short *)((char *)p + 4))--; }
"""
        self.assertEqual(self.check_objects(lambda tu, text: False, source),
                         ([], {'debt_increase': 1}))

    def test_function_scope(self):
        source = """\
typedef struct Record { int first; int second; } Record;
int update(Record *body) { return *(int *)((char *)body + 4); }
int update_other(Record *body) { return *(int *)((char *)body + 4); }
"""
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            file = 'effect.c'
            (root / file).write_text(source)
            args = (str(root), file, None, [file], True)
            full = cast_fold.scan_tu((*args, frozenset(), frozenset(), False))
            scoped = cast_fold.scan_tu((*args, frozenset({'update'}), frozenset(), False))

            self.assertIsNone(full['error'])
            self.assertIsNone(scoped['error'])
            self.assertEqual(len(full['sites']), 2)
            edits = cast_fold.select_edits(scoped['sites'])
            self.assertEqual(cast_fold.apply_edits(root, edits), {file: 1})
            self.assertEqual(
                (root / file).read_text(),
                source.replace(
                    'int update(Record *body) { return *(int *)((char *)body + 4); }',
                    'int update(Record *body) { return body->second; }',
                ),
            )

    def test_record_and_view_scope(self):
        source = """\
typedef struct Actor { int flags; } Actor;
typedef struct Sprite { int x; } Sprite;
typedef struct View { int word; } View;
int update(Actor *actor, Sprite *sprite) {
    return ((View *)actor)->word + *(int *)actor + ((View *)sprite)->word;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            file = 'effect.c'
            (root / file).write_text(source)
            args = (str(root), file, None, [file], False, frozenset(), frozenset({'Actor'}), True)
            scoped = cast_fold.scan_tu(args)

            self.assertIsNone(scoped['error'])
            edits = cast_fold.select_edits(scoped['sites'])
            self.assertEqual(cast_fold.apply_edits(root, edits), {file: 1})
            self.assertEqual((root / file).read_text(), source.replace('((View *)actor)->word', 'actor->flags'))


if __name__ == '__main__':
    unittest.main()
