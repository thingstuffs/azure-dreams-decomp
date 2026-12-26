"""Tests of tools/lint/selected_unions.py: a union passes only when the source itself selects its arm, and all else is refused."""
import json
from pathlib import Path
import sys
import tempfile
import types
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools/lint'), str(ROOT / 'tools')]
import debt_check as D  # noqa: E402
import preflight as P  # noqa: E402
import selected_unions as S  # noqa: E402

H = 'include/shared/r.h'
SITE = H + '::Box.items#1'
MESSAGE = SITE + ': new bad-label union (%s)'
HEAD = """typedef struct Long { int flags; short icon; int more; } Long;
typedef struct Brief { short pad; short icon; } Brief;
typedef Long Again;
"""
UNION = '    union { Long *full; Brief *brief; } items;\n'
BOX = 'typedef struct Box {\n    u8 format;\n    u8 *names;\n    struct Long *header;\n    Long *(*call)(void);\n    union { Long *left; int right; } other;\n%s    int last;\n} Box;\ntypedef struct Other { u8 format; int n; } Other;\nextern Box boxes[];\n'
IF = """int %s(Box *box, Other *other, int i)
{
    int n;
    if (box->format == 0) {
        n = box->items.full[i].icon;
    } else
        n = box->items.brief[i].icon;
    return n;
}
"""
CHOICE = """int %s(int k, int i)
{
    return values[(&boxes[k])->format == 0 ? boxes[k].items.full[i].icon : boxes[k].items.brief[i].icon];
}
"""


class Selected(unittest.TestCase):
    def judge(self, one=IF % 'first', two=CHOICE % 'second', union=UNION, reason='pointer_pun', selector='format', rows=1, extra=()):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            for name, text in {H: HEAD + BOX % union, 'src/a.c': one, 'src/b.c': two}.items():
                (root / name).parent.mkdir(parents=True, exist_ok=True)
                (root / name).write_text(text)
            row = dict(id=H + '::Box.items', path='items', status='proven', members=[dict(name='full'), dict(name='brief')])
            if selector:
                row['selector'] = selector
            (root / 'ledger').mkdir()
            (root / 'ledger/unions.jsonl').write_text(''.join(json.dumps(r) + '\n' for r in [row] * rows + list(extra)))
            return S.split(root, [MESSAGE % reason, 'another message'])

    def refused(self, why, **case):
        kept, passed = self.judge(**case)
        self.assertEqual(passed, [])
        self.assertEqual(kept[1:], ['another message'])
        self.assertRegex(kept[0], why)

    def test_debt_check_spells_the_message_this_way(self):
        site = D.union_sites(H, HEAD + BOX % UNION)[1]
        self.assertEqual([(r['site'], r['reasons']) for r in site], [(SITE, ['pointer_pun'])])
        summary = dict(limited=False, errors=[], by_class=dict.fromkeys(D.CLASSES, 0), by_file={}, bad_label_unions=site)
        with mock.patch.object(D, 'validate_baseline', lambda baseline: baseline):
            problems = D.check_baseline(summary, dict(by_class=dict.fromkeys(D.CLASSES, 0), by_file={}, by_function={}, bad_label_sites=[]))
        self.assertEqual(problems, [MESSAGE % 'pointer_pun'])

    def test_two_functions_that_select_pass_and_are_named(self):
        self.assertEqual(self.judge(), (['another message'], [(SITE, 'format', ['first', 'second'])]))

    def test_other_spellings_of_the_test(self):
        for test in ('!box->format', '(box->format)', '(*box).format != 0', 'box->format == KIND', '(box->format == 0)'):
            with self.subTest(test):
                self.assertEqual(len(self.judge(one=(IF % 'first').replace('box->format == 0', test))[1]), 1)

    def test_no_selector_row(self):
        self.refused('names no selector', selector=None)
        self.refused('names no selector', rows=0)
        self.refused('names no selector', rows=2)

    def test_selector_is_no_plain_member_of_this_record(self):
        for name in ('missing', 'names', 'items', 'flags'):
            with self.subTest(name):
                self.refused('no plain integer member of Box', selector=name)

    def test_a_pointer_selects_by_being_null_or_not(self):
        two = (CHOICE % 'second').replace('format', 'header')
        for test in ('box->header == 0', 'box->header != NULL', '!box->header', 'box->header'):
            with self.subTest(test):
                one = (IF % 'first').replace('box->format == 0', test)
                self.assertEqual(self.judge(one=one, two=two, selector='header')[1], [(SITE, 'header', ['first', 'second'])])
        for value in ('KIND', '1', 'other'):
            with self.subTest(value):
                self.refused('^.*; second test', one=(IF % 'first').replace('box->format == 0', 'box->header == ' + value),
                             two=two, selector='header')

    def test_a_pointer_that_nothing_tests(self):
        self.refused('no function test', selector='header')
        self.refused('^.*; first test', one=(IF % 'first').replace('format', 'header'), selector='header')

    def test_no_function_pointer_and_no_arm_selects(self):
        for name in ('call', 'left', 'right', 'other', 'full'):
            with self.subTest(name):
                member = 'items.full' if name == 'full' else 'other.' + name if name in ('left', 'right') else name
                self.refused('no plain integer member of Box, and no pointer in it to a named record', selector=name,
                             one=(IF % 'first').replace('format', member), two=(CHOICE % 'second').replace('format', member))

    def test_test_of_another_record_with_the_same_member(self):
        self.refused('^.*; second test', one=(IF % 'first').replace('box->format', 'other->format'))
        self.refused('^.*; first test', two=(CHOICE % 'second').replace('(&boxes[k])', '(&boxes[i])'))

    def test_arm_that_is_no_record(self):
        for arm in ('short *half;', 'void *any;', 'int word;', 'Long **far;', 'Long *many[2];', 'struct Unknown *u;',
                    'Again *again;', 'struct { int a; } *none;', 'int (*call)(void);'):
            with self.subTest(arm):
                self.refused('is no pointer to a named record type of its own', union=UNION.replace('} items', arm + ' } items'))
        self.refused('of its own', union=UNION.replace('Brief *', 'const Long *'))

    def test_one_function_or_the_same_twice(self):
        self.refused('first test', two='int second(void) { return 0; }\n')
        self.refused('first test', two=IF % 'first')

    def test_no_test_of_the_selector(self):
        both = 'int first(Box *box, int i)\n{\n    return box->items.full[i].icon + box->items.brief[i].icon + box->format;\n}\n'
        self.refused('^.*; second test', one=both)
        for test in ('i', 'box->format == 0 && i', 'box->format + i', 'box->last == 0', 'f(box->format)'):
            with self.subTest(test):
                self.refused('^.*; second test', one=(IF % 'first').replace('box->format == 0', test))

    def test_sides_that_do_not_select(self):
        plain = IF % 'first'
        for name, text in {'same arm': plain.replace('items.brief', 'items.full'),
                           'both arms on one side': plain.replace('items.full[i].icon;', 'items.full[i].icon + box->items.brief[i].icon;'),
                           'no other side': plain.replace('} else\n', '}\n'),
                           'arm written': plain.replace('n = box->items.full[i].icon', 'box->items.full = 0'),
                           'another object': plain.replace('n = box->items.brief', 'n = other->items.brief'),
                           'object changes': plain.replace('n = box->items.full', 'box = 0; n = box->items.full'),
                           'text left out': plain.replace('    int n;\n', '    int n;\n#if 0\n').replace('    return n;', '#endif\n    return n;')}.items():
            with self.subTest(name):
                self.assertNotEqual(text, plain)
                self.refused('^.*; second test', one=text)

    def test_comments_do_not_count(self):
        self.refused('^.*; second test', one='/* %s */\nint first(void) { return 0; }\n' % (IF % 'first'))

    def test_a_second_reason(self):
        for reason in ('duplicate_type,pointer_pun', 'pointer_pun,pointer_s', 'duplicate_type'):
            kept, passed = self.judge(reason=reason)
            self.assertEqual((kept, passed), ([MESSAGE % reason, 'another message'], []))

    def test_a_namesake_makes_the_text_ambiguous(self):
        other = dict(id='include/x.h::Y.items', path='items', status='proven', members=[dict(name='full'), dict(name='brief')])
        self.refused('of the same names', extra=[other])
        self.assertEqual(len(self.judge(extra=[dict(other, status='retired')])[1]), 1)


class Step(unittest.TestCase):
    """The debt step names what it let through and stays closed for anything beside it."""
    def step(self, stderr, split):
        with tempfile.TemporaryDirectory() as td:
            pf = object.__new__(P.Preflight)
            pf.base, pf.root, pf.tmp = 'BASE', Path(td), Path(td)
            pf.args = types.SimpleNamespace(accept_rises=None)
            pf.renamed = lambda: {}
            pf.tool = lambda *a, **k: (1, 'summary line', stderr)
            module = types.SimpleNamespace(split=lambda root, messages: split(messages))
            labels = types.SimpleNamespace(follow=lambda baseline, root, base: (baseline, []))
            with mock.patch.object(P, 'run', lambda *a, **k: (0, '{}', '')), \
                    mock.patch.object(P, 'rekey_debt_allowances', lambda blob, moves: blob), \
                    mock.patch.object(P, 'label_renames_module', lambda: labels, create=True), \
                    mock.patch.object(P, 'selected_unions_module', lambda: module):
                return pf.step_debt()

    def test_names_the_union_and_the_functions(self):
        line = self.step(MESSAGE % 'pointer_pun', lambda m: ([], [(SITE, 'format', ['first', 'second'])]))
        self.assertIn('new union %s passes: format selects its arm in first and second' % SITE, line)

    def test_another_refusal_beside_it_still_fails(self):
        with self.assertRaisesRegex(P.StepFailure, 'debt_check: other'):
            self.step('other', lambda m: (m, [(SITE, 'format', ['first', 'second'])]))
        with self.assertRaisesRegex(P.StepFailure, 'debt_check exit 1'):
            self.step('', lambda m: ([], []))


if __name__ == '__main__':
    unittest.main()
