"""Tests for one-site BYTES trials and their v6 census table."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sweep_bytes_trials as sweep
import tu_identity


class MarkerTests(unittest.TestCase):
    def test_census_keys_and_condition_bounds(self):
        text = ('int f(int x) {\n'
                '    /* BYTES: leading */\n'
                '    if (x) { x++; }\n'
                '    x++; /* BYTES: trailing */\n'
                '    x ++; /* BYTES: same statement */\n'
                '    return x;\n'
                '}\n')
        cond, first, second = sweep.markers('src/example.c', text)
        self.assertEqual((cond.site.routine, cond.site.line, cond.site.statement), ('f', 3, 'if ( x )'))
        self.assertEqual(first.site.key, ('src/example.c', 'x++;', 1))
        self.assertEqual(second.site.key, ('src/example.c', 'x++;', 2))
        self.assertEqual(sweep.debt.analyze('src/example.c', text)['markers'], 3)

    def test_marker_at_end_of_file(self):
        self.assertEqual(list(sweep.markers('src/example.c', '/* BYTES: missing */\n')), [])

    def unwrap(self, text):
        marker, = sweep.markers('src/example.c', text)
        spelling, _ = sweep.derive(marker, text, [])
        return spelling and sweep.trial_text(text, marker, spelling)

    def test_wrapper_refuses_loop_control(self):
        template = 'void f(int x) {\n    /* BYTES: reason */\n    do { %s } while (0);\n}\n'
        self.assertEqual(self.unwrap(template % 'x++;'), 'void f(int x) {\n    x++;\n}\n')
        self.assertIsNone(self.unwrap(template % 'continue;'))

    def test_wrapper_without_declarations_loses_its_braces(self):
        text = ('void f(int x, int *p) {\n'
                '    switch (x) {\n'
                '    case 0:\n'
                '        /* BYTES: reason */\n'
                '        do {\n'
                '            x = 1;\n'
                '            if (x) {\n'
                '                *p = x;\n'
                '            }\n'
                '\n'
                '            p[1] = x;\n'
                '        } while (0);\n'
                '    }\n'
                '}\n')
        self.assertEqual(self.unwrap(text), 'void f(int x, int *p) {\n'
                                            '    switch (x) {\n'
                                            '    case 0:\n'
                                            '        x = 1;\n'
                                            '        if (x) {\n'
                                            '            *p = x;\n'
                                            '        }\n'
                                            '\n'
                                            '        p[1] = x;\n'
                                            '    }\n'
                                            '}\n')

    def test_wrapper_keeps_braces_for_scope_or_single_statement_bodies(self):
        declared = ('void f(int x) {\n    /* BYTES: reason */\n    do {\n'
                    '        %s\n        x += y;\n    } while (0);\n}\n')
        for declaration in ('int y = x;', 'u16 y = x;', 'Record *y = 0;'):
            self.assertEqual(self.unwrap(declared % declaration),
                             'void f(int x) {\n    {\n        %s\n        x += y;\n    }\n}\n' % declaration)
        body = 'void f(int x) {\n    if (x)\n        /* BYTES: reason */\n        do { x++; x--; } while (0);\n}\n'
        self.assertEqual(self.unwrap(body), 'void f(int x) {\n    if (x)\n        { x++; x--; }\n}\n')
        empty = 'void f(void) {\n    /* BYTES: reason */\n    do { } while (0);\n}\n'
        self.assertEqual(self.unwrap(empty), 'void f(void) {\n    { }\n}\n')

    def test_literal_address_and_string_rows_are_withheld(self):
        self.assertFalse(sweep.publishable('label = "example";'))
        self.assertTrue(sweep.publishable('label = get_label();'))


class DeriveTests(unittest.TestCase):
    def derive(self, text):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            file = 'src/example.c'
            path = root / file
            path.parent.mkdir()
            path.write_text(text)
            selected = list(sweep.markers(file, text))
            edits = sweep.typed_edits(root, file, file, None, text, selected)
            self.assertIsNotNone(edits)
            return [sweep.derive(marker, text, edits)[0] for marker in selected]

    def test_exact_read_and_scalar_conversion_context(self):
        self.assertEqual(self.derive('''
unsigned short f(short x, unsigned short *p) {
    unsigned short y = (unsigned short)x; /* BYTES: initialization */
    y = ((unsigned short *)p)[0]; /* BYTES: unnecessary pointer cast */
    if ((short)y > 0) /* BYTES: promotion matters */
        return y;
    return 0;
}
'''), ['unsigned short y = x;', 'y = (p)[0];', None])

    def test_fold_uses_declared_record(self):
        self.assertEqual(self.derive('''
typedef struct R { int first; int second; } R;
int f(R *r) {
    return *(int *)((char *)r + 4); /* BYTES: member */
}
'''), ['return r->second;'])

    def test_packed_read_and_store_use_declared_adjacent_bytes(self):
        read, store, refused = self.derive('''
typedef struct R { unsigned char low; unsigned char high; } R;
typedef struct S { unsigned char low; volatile unsigned char high; } S;
unsigned short f(R *r, S *s, unsigned short value) {
    unsigned short result = *(unsigned short *)&r->low; /* BYTES: packed read */
    *(unsigned short *)&r->low = value; /* BYTES: packed store */
    *(unsigned short *)&s->low = value; /* BYTES: volatile member */
    return result;
}
''')
        self.assertIn('r->low | ((unsigned short)r->high << 8)', read)
        self.assertIn('unsigned short packed_value = value;', store)
        self.assertIn('r->high = packed_value >> 8;', store)
        self.assertIsNone(refused)

    def test_packed_store_spans_bytes_and_an_explicit_reserved_halfword(self):
        store, = self.derive('''
typedef struct R { unsigned char low, high; unsigned short reserved; } R;
void f(R *r, unsigned int value) {
    *(unsigned int *)&r->low = value; /* BYTES: mixed-width members */
}
''')
        self.assertIn('r->low = packed_value;', store)
        self.assertIn('r->high = packed_value >> 8;', store)
        self.assertIn('r->reserved = packed_value >> 16;', store)

    def test_index_by_declared_stride(self):
        self.assertEqual(self.derive('''
typedef struct Pair { short x, y; } Pair;
struct Row { Pair points[8]; };
int f(struct Row *r, int i) {
    Pair *p = (Pair *)((char *)r->points + i * sizeof(Pair)); /* BYTES: pointer */
    /* BYTES: repeated index */
    if (p->x == r->points[i].x && p->y ==
        ((Pair *)((unsigned char *)r->points + (i << 2)))->y)
        return 1;
    return 0;
}
'''), ['Pair *p = &r->points[i];', 'if (p->x == r->points[i].x && p->y == r->points[i].y)'])

    def test_index_refuses_different_stride_type_or_side_effects(self):
        self.assertEqual(self.derive('''
typedef struct Pair { short x, y; } Pair;
typedef struct Other { short x, y; } Other;
int f(Pair *p, Other *q, int i) {
    int x;
    x = ((Pair *)((char *)p + (i << 1)))->y; /* BYTES: wrong stride */
    x = ((Pair *)((char *)q + i * 4))->y; /* BYTES: unrelated record */
    x = ((Pair *)((char *)p++ + i * 4))->y; /* BYTES: changes base */
    x = ((Pair *)((char *)p + i++ * 4))->y; /* BYTES: changes index */
    return x;
}
'''), [None] * 4)

    def test_dead_local_removed_with_its_line(self):
        for marked in ('    /* BYTES: first */\n    tmp = p;\n', '    tmp = p; /* BYTES: first */\n'):
            start = 'void f(int *p) {\n    void *tmp;\n'
            end = '    p++;\n    tmp = p;\n}\n'
            text = start + marked + end
            marker, = sweep.markers('src/example.c', text)
            plain, = self.derive(text)
            self.assertEqual(plain, '')
            self.assertEqual(sweep.trial_text(text, marker, plain), start + end)

    def test_local_assignment_requires_unconditional_overwrite_without_escape(self):
        self.assertEqual(self.derive('''
int next(void);
void keep(int *);
int global;
void f(int x) {
    int tmp;
    static int saved;
    tmp = x; /* BYTES: read */
    x = tmp;
    tmp = next(); /* BYTES: call */
    tmp = x; /* BYTES: read by next write */
    tmp = tmp + 1;
    tmp = x; /* BYTES: conditional */
    if (x) tmp = 1;
    tmp = x; /* BYTES: final value */
    global = x; /* BYTES: global */
    global = 0;
    saved = x; /* BYTES: persistent */
    saved = 0;
}
void g(int x) {
    int tmp;
    keep(&tmp);
    tmp = x; /* BYTES: address taken */
    tmp = 0;
}
'''), [None] * 8)

    def test_packed_zero_uses_both_halfwords_and_preserves_grouping(self):
        self.assertEqual(self.derive('''
typedef struct Point { short vx, vy; } Point;
int f(Point *p, int i) {
    /* BYTES: zero */
    if (*(unsigned int *)&p[0] == 0)
        return 0;
    return i && *(int *)&p[i] != 0; /* BYTES: nonzero */
}
'''), ['if (p[0].vx == 0 && p[0].vy == 0)', 'return i && (p[i].vx != 0 || p[i].vy != 0);'])

    def test_packed_zero_refuses_partial_and_observable_reads(self):
        self.assertEqual(self.derive('''
typedef struct Point { short x, y; } Point;
typedef struct Gap { char x; short y; } Gap;
typedef struct Input { short x; volatile short y; } Input;
int f(Point *p, Gap *g, Input *s, int i) {
    int x;
    x = *(int *)&p[i] == 1; /* BYTES: different constant */
    x = *(unsigned short *)&p[i] == 0; /* BYTES: half word */
    x = *(int *)&p[i++] == 0; /* BYTES: changing subscript */
    x = *(int *)&g[i] == 0; /* BYTES: gap */
    x = *(int *)&s[i] == 0; /* BYTES: observable field */
    return x;
}
'''), [None] * 5)

    def test_discarded_cast_decrement(self):
        self.assertEqual(self.derive('''
struct Counter { signed char count; };
void f(struct Counter *p, short n) {
    p->count = (unsigned char)p->count - 1; /* BYTES: byte */
    n = (unsigned short)n - 1; /* BYTES: halfword */
}
'''), ['p->count--;', 'n--;'])

    def test_decrement_requires_the_same_narrow_object_and_a_discarded_result(self):
        self.assertEqual(self.derive('''
struct Counter { signed char count, other; signed char bits : 3; };
struct Counter *next(void);
int f(struct Counter *p, int x) {
    p->count = (unsigned char)p->other - 1; /* BYTES: another field */
    p->count = (unsigned short)p->count - 1; /* BYTES: wider cast */
    p->count = (unsigned char)p->count - 2; /* BYTES: different step */
    p->bits = (unsigned char)p->bits - 1; /* BYTES: bit field */
    next()->count = (unsigned char)next()->count - 1; /* BYTES: changing base */
    x = (unsigned int)x - 1; /* BYTES: no promotion */
    return p->count = (unsigned char)p->count - 1; /* BYTES: value used */
}
'''), [None] * 7)


    def rewrite(self, text):
        plain, = self.derive(text)
        marker, = sweep.markers('src/example.c', text)
        return sweep.trial_text(text, marker, plain) if plain is not None else None

    def test_narrow_subtraction_keeps_the_final_conversion(self):
        self.assertEqual(self.derive('''
int f(short x, unsigned char y) {
    return (short)((unsigned short)x - (y >> 1)); /* BYTES: difference */
}
'''), ['return (short)(x - (y >> 1));'])

    def test_narrow_subtraction_rejects_wide_math_and_other_conversions(self):
        self.assertEqual(self.derive('''
int f(short x, int wide, short y, volatile short z) {
    int n;
    n = (unsigned short)x - y; /* BYTES: wide result */
    n = (short)((unsigned short)x - wide); /* BYTES: overflow */
    n = (short)((unsigned char)x - y); /* BYTES: truncation */
    n = (short)((unsigned short)x + y); /* BYTES: different operation */
    n = (short)((unsigned short)z - y); /* BYTES: observable read */
    return n;
}
'''), [None] * 5)

    def test_low_part_store_uses_destination_width(self):
        self.assertEqual(self.derive('''
struct Slot { int value; short x; };
void f(struct Slot *s, unsigned int *out, volatile int *input) {
    s->x = *(unsigned short *)&s->value; /* BYTES: low part */
    *out = *(unsigned short *)&s->value; /* BYTES: wider store */
    s->x = *(unsigned char *)&s->value; /* BYTES: partial result */
    s->x = *(unsigned short *)input; /* BYTES: pointer conversion */
    s->x = *(unsigned short *)&*input; /* BYTES: observable */
}
'''), ['s->x = s->value;', None, None, None, None])

    def test_offset_after_index_selects_only_the_matching_byte_array(self):
        self.assertEqual(self.derive('''
typedef unsigned char Byte;
struct Data { int n; Byte slots[4]; unsigned short words[4]; };
void f(struct Data *p, int i) {
    Byte *s = (Byte *)p + i + 4; /* BYTES: array */
    s = (Byte *)p + i + 5; /* BYTES: interior offset */
    s = (Byte *)p + i + 8; /* BYTES: different stride */
    s = (Byte *)p + i++ + 4; /* BYTES: changing index */
}
'''), ['Byte *s = &p->slots[i];', None, None, None])

    def test_address_alias_preserves_repeated_global_reads(self):
        start = 'extern int *slot;\nvoid change(void);\nint f(void) {\n'
        text = start + ('    int **address = &slot; /* BYTES: address */\n'
                        '    int x = **address;\n    change();\n    return x + **address;\n}\n')
        self.assertEqual(self.rewrite(text), start + '    int x = *slot;\n    change();\n    return x + *slot;\n}\n')

    def test_duplicate_address_uses_inner_pointer_in_scope(self):
        start = ('struct Data { int n; } data;\n#define TWICE(x) ((x) + (x))\n'
                 'int f(void) {\n')
        tail = '    {\n        struct Data *local = &data;\n        return TWICE(alias->n);\n    }\n}\n'
        text = start + '    struct Data *alias = &data; /* BYTES: same address */\n' + tail
        self.assertEqual(self.rewrite(text), start + tail.replace('alias->n', 'local->n'))

    def test_alias_refuses_mutation_escape_shadow_and_missing_scope(self):
        template = '''
struct Data { int n; } data;
void save(struct Data **);
void f(struct Data *p) {
    struct Data *alias = &data; /* BYTES: address */
    %s
}
'''
        for body in ('alias = p; *alias = *p;', 'save(&alias);', '{ struct Data data; *alias = data; }',
                     'struct Data *local = &data; local = p; alias->n++;',
                     '{ struct Data *local = &data; } alias->n++;',
                     '\n#if 0\n*alias = *p;\n#endif\n*alias = *p;'):
            with self.subTest(body=body):
                self.assertIsNone(self.rewrite(template % body))

    def test_cursor_declaration_indexes_parallel_arrays(self):
        start = 'struct Data { int x[5], y[5]; };\nint f(struct Data *p, int i) {\n'
        text = start + ('    struct Data *q = (struct Data *)((char *)p + i * 4); /* BYTES: cursor */\n'
                        '    return q->x[0] + q->y[0];\n}\n')
        self.assertEqual(self.rewrite(text), start + '    return p->x[i] + p->y[i];\n}\n')

    def test_cursor_assignment_maps_by_offset_and_removes_separate_declaration(self):
        start = ('struct Data { int x[5], y[5]; };\nstruct View { int first, skip[4], second; };\n'
                 'int f(struct Data *p, int i) {\n')
        text = start + ('    struct View *q;\n'
                        '    q = (struct View *)((char *)p + ((i + 2) % 5) * 4); /* BYTES: cursor */\n'
                        '    return q->second;\n}\n')
        self.assertEqual(self.rewrite(text), start + '    return p->y[(i + 2) % 5];\n}\n')

    def test_cursor_requires_a_stable_local_base_index_and_exact_members(self):
        template = '''
struct Data { int x[5], y[5]; };
struct View { int first; unsigned int second; };
void save(int *);
int f(struct Data *p, int i) {
    struct Data *q = (struct Data *)((char *)p + i * 4); /* BYTES: cursor */
    return q->x[0];
}
'''
        for change in ('i++;', 'p++;', 'save(&i);', 'save(&(i));', 'q++;', 'if (q == p) return 0;'):
            with self.subTest(change=change):
                self.assertIsNone(self.rewrite(template.replace('return q', change + ' return q')))
        for old, new in (('i * 4', 'i * 2'), ('i * 4', 'i++ * 4'), ('x[0]', 'x[1]'),
                         ('int x[5]', 'volatile int x[5]')):
            with self.subTest(new=new):
                self.assertIsNone(self.rewrite(template.replace(old, new)))
        view = template.replace('struct Data *q = (struct Data *)', 'struct View *q = (struct View *)')
        self.assertIsNone(self.rewrite(view.replace('x[0]', 'second')))
        self.assertIsNone(self.rewrite(view.replace('x[0]', 'second').replace('int first;', 'int first[5];')))
        self.assertIsNone(self.rewrite(template.replace('return q->x[0];',
                                                        'while (i < 3) { q->x[0]++; i++; } return 0;')))

    def test_byte_buffer_counts_elements_with_the_original_type(self):
        self.assertEqual(self.derive('''
typedef unsigned char Byte;
typedef unsigned short Word;
void f(Byte *data, Word *words, int i) {
    *(Word *)(data + 6) = 9; /* BYTES: aligned offset */
    *(Word *)(data + 5) = 9; /* BYTES: unaligned offset */
    *(Word *)(data + i) = 9; /* BYTES: unknown offset */
    *(Word *)(data++ + 6) = 9; /* BYTES: modified base */
    *(int *)(words + 4) = 9; /* BYTES: not a byte buffer */
}
'''), ['((Word *)data)[3] = 9;', None, None, None, None])

    def test_node_removal_uses_the_preceding_flags_halfword(self):
        header = '''
typedef unsigned char u8;
typedef unsigned short u16;
typedef struct ObjectNodeHeader { u16 slot, flags; } ObjectNodeHeader;
#define NODE_HEADER(body) ((ObjectNodeHeader *)(body) - 1)
#define NODE_REMOVE 0x8000
'''
        code = '''
void f(void *p, void *other) {
    *(u16 *)((u8 *)p - 2) |= NODE_REMOVE; /* BYTES: byte distance */
    *((u16 *)p - 1) |= 0x8000; /* BYTES: halfword distance */
    (*(u16 *)((u8 *)p + -2)) = (u16)(NODE_HEADER(p)->flags | 0x8000); /* BYTES: read and store */
    *(u16 *)((u8 *)p - 4) |= NODE_REMOVE; /* BYTES: other field */
    *((u16 *)p - 1) |= 8; /* BYTES: another mask */
    *(u16 *)((u8 *)p - 2) = (u16)(NODE_HEADER(other)->flags | 0x8000); /* BYTES: other node */
}
'''
        self.assertEqual(self.derive(header + code),
                         ['NODE_HEADER(p)->flags |= NODE_REMOVE;', 'NODE_HEADER(p)->flags |= 0x8000;',
                          'NODE_HEADER(p)->flags |= 0x8000;', None, None, None])
        for wrong in (header.replace('slot, flags', 'flags, slot'), header.replace(' - 1', ' - 2')):
            self.assertEqual(self.derive(wrong + code), [None] * 6)
        self.assertEqual(self.derive(header + code.replace('void *p,', 'volatile void *p,')), [None] * 6)


class CompareTests(unittest.TestCase):
    def test_only_executable_offsets_get_reported(self):
        before = {None: {'.text': b'\0' * 16}}
        after = {None: {'.text': b'\0' * 7 + b'\1' + b'\0' * 8}}
        self.assertEqual(sweep.instruction_difference(before, after), ('.text', 4))
        self.assertIsNone(sweep.instruction_difference(after, after))

    def test_variant_must_match(self):
        same = dict(source='src/example.c', raw_sha256='r', canonical_assembly_sha256='a',
                    canonical_object_sha256='o', label_normalized_assembly_sha256='l')
        one = dict(same, variant_raw_sha256={'variant': 'before'})
        two = dict(same, variant_raw_sha256={'variant': 'after'})
        self.assertFalse(tu_identity.verdict(one, two, ignore_local_labels=True)[1])


class TrialTests(unittest.TestCase):
    source = 'void f(int x) {\n    /* BYTES: wrapper */\n    do { x++; } while (0);\n}\n'

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.file = 'src/example.c'
        self.path = self.root / self.file
        self.path.parent.mkdir()
        self.path.write_text(self.source)
        self.path.chmod(0o644)
        self.saved = self.root / 'trial.patch'
        self.sites = [m.site for m in sweep.markers(self.file, self.source)]
        subprocess.run(['git', 'init', '-q'], cwd=self.root, check=True)

    def run_trial(self, apply, matched, known=None):
        def capture(root, file, recipe):
            text = (root / file).read_text()
            a = 'same' if matched or 'while (0)' in text else 'different'
            hashes = dict(source=file, raw_sha256=a, canonical_assembly_sha256=a, canonical_object_sha256=a)
            return hashes, {None: {'.text': a.encode()}}
        with patch.object(sweep, 'capture_tu', side_effect=capture):
            return sweep.trial_file(self.root, self.file, self.sites, known or {}, [self.file],
                                    {self.file: {}}, self.saved, apply)

    def test_dry_run_reverses_and_apply_keeps(self):
        before = self.path.stat()
        self.assertEqual(self.run_trial(False, True)[0][1], 'would_drop')
        self.assertEqual(self.path.read_text(), self.source)
        self.assertEqual(self.path.stat().st_mtime_ns, before.st_mtime_ns)
        self.assertEqual(self.run_trial(True, True)[0][1], 'dropped')
        self.assertEqual(self.path.read_text(), 'void f(int x) {\n    x++;\n}\n')
        self.assertEqual(self.path.stat().st_mode & 0o777, 0o644)
        self.assertEqual(self.run_trial(True, True)[0][1], 'absent')

    def test_different_trial_appends_census_row_once(self):
        _, result, _, ledger = self.run_trial(True, False)[0]
        self.assertEqual(result, 'upheld')
        self.assertEqual(self.path.read_text(), self.source)
        self.assertIn(' .text+0x0', ledger[2])
        table, known = self.root / 'trials.tsv', {}
        sweep.append_trials(table, [ledger], known)
        sweep.append_trials(table, [ledger], known)
        row, = sweep.read_rows(table)
        self.assertEqual(sweep.from_row(row).key, self.sites[0].key)
        self.assertEqual(row['unit_result'], 'upheld')
        self.assertEqual(self.run_trial(True, False, known)[0][1], 'tried')

    def test_local_rewrite_preserves_separate_trial_keys(self):
        text = ('extern int *slot;\nint f(void) {\n    int **p = &slot; /* BYTES: address */\n'
                '    return **p; /* BYTES: value */\n}\n')
        self.path.write_text(text)
        alias, use = (m.site for m in sweep.markers(self.file, text))
        for self.sites, known in (([alias], {}), ([alias, use], {use.key: {}})):
            row = self.run_trial(True, True, known)[0]
            self.assertEqual(row[1:3], ('open', 'local rewrite touches another trial'))
            self.assertEqual(self.path.read_text(), text)

    def test_dead_assignment_must_match_every_consumer(self):
        text = ('int f(int x) {\n    int tmp;\n    /* BYTES: first */\n'
                '    tmp = x;\n    tmp = 0;\n    return tmp;\n}\n')
        self.path.write_text(text)
        sites = [m.site for m in sweep.markers(self.file, text)]
        consumers = {self.file: {}, 'src/other.c': {}}

        def capture(root, file, recipe):
            different = file != self.file and 'tmp = x;' not in self.path.read_text()
            raw = 'changed' if different else 'same'
            hashes = dict(source=file, raw_sha256=raw, canonical_assembly_sha256=raw, canonical_object_sha256=raw)
            return hashes, {None: {'.text': raw.encode()}}

        with patch.object(sweep, 'capture_tu', side_effect=capture):
            row, = sweep.trial_file(self.root, self.file, sites, {}, list(consumers), consumers, self.saved, True)
        self.assertEqual(row[1], 'upheld')
        self.assertIn('src/other.c .text+0x0', row[2])
        self.assertEqual(self.path.read_text(), text)

    def test_identical_duplicate_suffix_is_removed_in_one_pass(self):
        self.source = ('void f(int x) {\n'
                       '    /* BYTES: first */\n    do { x++; } while (0);\n'
                       '    /* BYTES: second */\n    do { x++; } while (0);\n'
                       '}\n')
        self.path.write_text(self.source)
        self.sites = [m.site for m in sweep.markers(self.file, self.source)]
        self.assertEqual([r[1] for r in self.run_trial(True, True)], ['dropped', 'dropped'])
        self.assertEqual(list(sweep.markers(self.file, self.path.read_text())), [])

    def test_reversal_runs_when_trial_raises(self):
        after = self.source.replace('x++', 'x--')
        with self.assertRaises(KeyboardInterrupt):
            with sweep.staged_edit(self.root, self.file, self.source, after, self.saved):
                self.assertEqual(self.path.read_text(), after)
                raise KeyboardInterrupt
        self.assertEqual(self.path.read_text(), self.source)


class BuildGraphTests(unittest.TestCase):
    def test_decoded_sources_include_shared_and_repeated_placements(self):
        a, b = 'src/a.c', 'src/b.c'
        ordinary = {a: dict(kind='row', cell='original')}
        units = [dict(source=f, compiler='other', flags='-G0') for f in (a, b, b)]
        with patch.object(sweep.compiler, 'recipes', return_value=(ordinary, set())), \
                patch.object(sweep.decoded_images, 'manifests', return_value=[dict(units=units)]):
            physical = sweep.physical_recipes(Path('.'))
        self.assertEqual(physical[a]['cell'], 'original')
        self.assertEqual(physical[b]['cell'], 'other')
        for file in (a, b):
            self.assertEqual(physical[file]['decoded'], [('other', '-G0')])

    def test_decoded_object_is_mandatory_even_when_primary_is_identical(self):
        file = 'src/shared.c'
        recipe = {'decoded': [('other', '-G0')]}

        def regular(*args, **kwargs):
            return dict(source=file, raw_sha256='a', canonical_assembly_sha256='a',
                        canonical_object_sha256='a', variant_raw_sha256={'first': 'a'})

        outputs = iter((b'1234', b'1235'))

        def compile_object(args, cwd):
            self.assertEqual(args[:3], ['bash', 'build_ovl/tools/cc.sh', file])
            self.assertEqual(args[4:], ['other', '-G0'])
            (cwd / args[3]).write_bytes(next(outputs))

        with tempfile.TemporaryDirectory() as tmp, patch.object(sweep.compiler, 'capture_one', regular), \
                patch.object(sweep.compiler, 'command', compile_object), \
                patch.object(sweep, 'executable_sections', lambda raw: {'.text': raw}):
            root = Path(tmp)
            (root / 'build_ovl').mkdir()
            before = sweep.capture_tu(root, file, recipe)
            self.assertIn('first', before[0]['variant_raw_sha256'])
            self.assertEqual(sweep.compare(root, [file], {file: recipe}, {file: before}),
                             (True, (file, '.text', 0)))

    def test_missing_build_graph_is_refused(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaisesRegex(SystemExit, 'missing build graph'):
                sweep.require_build_graph(Path(tmp))
            with patch.object(sweep.compiler, 'production_recipes', return_value={}):
                sweep.require_build_graph(Path(tmp))


if __name__ == '__main__':
    unittest.main()
