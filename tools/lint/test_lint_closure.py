"""lint_closure: the TU closure of a change and the per-group site gate.

    python3 -m unittest tools.lint.test_lint_closure
"""
from pathlib import Path
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from unittest.mock import patch
import io

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import lint_closure as C  # noqa: E402


def git(root, *args):
    env = dict(os.environ, GIT_AUTHOR_NAME='t', GIT_AUTHOR_EMAIL='t@invalid',
               GIT_COMMITTER_NAME='t', GIT_COMMITTER_EMAIL='t@invalid')
    return subprocess.run(['git', *args], cwd=root, env=env, check=True,
                          capture_output=True, text=True).stdout.strip()


def gcc_multilib():
    if not shutil.which('gcc'):
        return False
    probe = subprocess.run(['gcc', '-m32', '-fsyntax-only', '-x', 'c', '-'], input='int x;\n',
                           capture_output=True, text=True)
    return probe.returncode == 0


class TextTests(unittest.TestCase):
    def test_signature_change_is_detected_but_spacing_is_not(self):
        old = 'void f(void *p);\nint g(int a) { return a; }\n'
        self.assertEqual(C.changed_signatures(old, 'void f(struct S *p);\nint g(int a) { return a; }\n'), {'f'})
        self.assertEqual(C.changed_signatures(old, 'void  f( void * p );\nint g(int a)\n{ return a; }\n'), set())
        self.assertEqual(C.changed_signatures(old, old + 'extern void h(void);\n'), {'h'})

    def test_comments_calls_and_initializers_are_not_declarations(self):
        text = ('/* void fake(int); */\nstatic void (*const slot)(int) = real;\n'
                'void body(void) { call(1); }\n')
        self.assertEqual(set(C.function_signatures(text)), {'body'})

    def test_declared_identifiers(self):
        self.assertEqual(C.declared_identifiers('    s16 facing;'), {'facing'})
        self.assertEqual(C.declared_identifiers('#define NODE_HEADER(p) ((X *)(p) - 1)'), {'NODE_HEADER'})
        self.assertEqual(C.declared_identifiers('void f(ActorRecord *motion, s32 x);'), {'f'})
        self.assertEqual(C.declared_identifiers('void (*const entry)(u8 *, Motion *) = follow;'), {'entry'})
        self.assertEqual(C.declared_identifiers('} ActorRecord; /* x */'), {'ActorRecord'})


class ClosureTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root = self.root = Path(self.tmp.name)
        for d in ('src/m', 'include/m'):
            (root / d).mkdir(parents=True)
        self.files = {
            'include/m/api.h': '#ifndef API\n#define API\nstruct S {\n    int a;\n    int field;\n};\nvoid f(void *p);\n#endif\n',
            'include/m/wrap.h': '#include "m/api.h"\n',
            'include/m/macro.h': '#define CALL_F(x) f(x)\n',
            'src/m/def.c': '#include "m/api.h"\nvoid f(void *p) { (void)p; }\n',
            'src/m/via_wrap.c': '#include "m/wrap.h"\nint w(struct S *s) { return s->a; }\n',
            'src/m/caller.c': 'extern void f(void *);\nvoid c(int *x) { f(x); }\n',
            'src/m/macro_user.c': '#include "m/macro.h"\nvoid m(int *x) { CALL_F(x); }\n',
            'src/m/field_user.c': '#include "m/wrap.h"\nint u(struct S *s) { return s->field; }\n',
            'src/m/other.c': 'int o(void)\n{\n    int a = 1;\n    int b = 2;\n    int c = 3;\n    return a + b + c;\n}\n',
        }
        for path, text in self.files.items():
            (root / path).write_text(text)
        git(root, 'init', '-q')
        git(root, 'add', '-A')
        git(root, 'commit', '-qm', 'base')
        self.base = git(root, 'rev-parse', 'HEAD')
        self.registered = [p for p in self.files if p.startswith('src/')]

    def test_prototype_change_pulls_includers_callers_and_macro_users(self):
        header = self.root / 'include/m/api.h'
        header.write_text(self.files['include/m/api.h'].replace('void f(void *p);', 'void f(struct S *p);'))
        plan = C.compute_closure(self.root, self.base, None, self.registered)
        self.assertEqual(plan['functions'], ['f'])
        self.assertEqual(set(plan['closure']), {'src/m/def.c', 'src/m/via_wrap.c', 'src/m/caller.c',
                                                 'src/m/macro_user.c', 'src/m/field_user.c'})
        self.assertIn('src/m/caller.c', plan['callers'])        # untouched, no include: identifier
        self.assertIn('src/m/macro_user.c', plan['callers'])    # through a macro body in a header
        self.assertNotIn('src/m/other.c', plan['closure'])

    def test_cap_keeps_only_includers_using_changed_identifiers(self):
        header = self.root / 'include/m/api.h'
        header.write_text(self.files['include/m/api.h'].replace('int field;', 'short field;'))
        out = io.StringIO()
        plan = C.compute_closure(self.root, self.base, None, self.registered, cap=1)
        self.assertEqual(plan['functions'], [])
        self.assertEqual(set(plan['closure']), {'src/m/field_user.c'})
        self.assertEqual(plan['capped'][0]['includers'], 3)
        C.print_plan(plan, out)
        self.assertIn('capped include/m/api.h: 3 including TUs -> 1', out.getvalue())
        uncapped = C.compute_closure(self.root, self.base, None, self.registered)
        self.assertEqual(set(uncapped['closure']), {'src/m/def.c', 'src/m/via_wrap.c', 'src/m/field_user.c'})

    def test_changed_tu_and_rename(self):
        git(self.root, 'mv', 'src/m/other.c', 'src/m/renamed.c')
        (self.root / 'src/m/renamed.c').write_text(self.files['src/m/other.c'].replace('3;', '4;'))
        plan = C.compute_closure(self.root, self.base, None, self.registered + ['src/m/renamed.c'])
        self.assertEqual(plan['changed'], ['src/m/renamed.c'])
        self.assertEqual(plan['renames'], {'src/m/renamed.c': 'src/m/other.c'})

    def test_materialize_extracts_only_sources(self):
        dest = C.materialize(self.root, self.base, self.root / 'out/base')
        self.assertTrue((dest / 'include/m/api.h').is_file())
        self.assertFalse((dest / '.git').exists())


def finding(file, function, warning, sites, count=None):
    return dict(file=file, function=function, warning=warning, count=count or len(sites),
                sites=';'.join(sites), messages='m')


class GateTests(unittest.TestCase):
    def test_new_site_fails_but_extra_observation_of_same_site_does_not(self):
        base = [finding('include/h.h', 'inl', '-Wshadow', ['include/h.h:3:1'], 4)]
        head = [finding('include/h.h', 'inl', '-Wshadow', ['include/h.h:3:1'], 6),
                finding('src/a.c', 'a', '-Wincompatible-pointer-types', ['src/a.c:9:3'])]
        rising = C.increases(base, head)
        self.assertEqual([(r['file'], r['base_sites'], r['head_sites']) for r in rising], [('src/a.c', 0, 1)])

    def test_rename_maps_base_groups(self):
        base = [finding('src/old.c', 'a', '-Wshadow', ['src/old.c:1:1'])]
        head = [finding('src/new.c', 'a', '-Wshadow', ['src/new.c:2:1'])]
        self.assertEqual(C.increases(base, head, {'src/new.c': 'src/old.c'}), [])
        self.assertEqual(len(C.increases(base, head)), 1)

    def test_untagged_group_is_a_new_site_and_a_base_untagged_site_is_not(self):
        head = 'untagged: pointer type mismatch in conditional expression'
        old = finding('src/a.c', 'a', head, ['src/a.c:4:9'])
        new = finding('src/b.c', 'b', head, ['src/b.c:8:3'])
        self.assertEqual(C.increases([old], [old]), [])
        self.assertEqual([r['file'] for r in C.increases([old], [old, new])], ['src/b.c'])
        more = finding('src/a.c', 'a', head, ['src/a.c:4:9', 'src/a.c:9:9'])
        self.assertEqual([(r['base_sites'], r['head_sites']) for r in C.increases([old], [more])], [(1, 2)])
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(C.report([old], [old, new], [], [], {}, 0), 1)
            self.assertEqual(C.report([old], [old], [], [], {}, 0), 0)
        self.assertIn('NEW untagged: pointer type mismatch in conditional expression src/b.c b', out.getvalue())

    def test_untagged_group_cannot_be_accepted(self):
        head = 'untagged: pointer type mismatch in conditional expression'
        self.assertNotIn(head, C.ACCEPTABLE_CLASSES)

    def test_report_exit_codes(self):
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(C.report([], [], [], [], {}, 0), 0)
            failure = dict(tu='src/a.c', mode='m32', phase='syntax', first_error='x')
            self.assertEqual(C.report([], [], [failure], [failure], {}, 0), 0)
            self.assertEqual(C.report([], [], [], [failure], {}, 0), 1)
        self.assertIn('NEW COMPILE FAILURE', out.getvalue())


class M64OnlyCastTests(unittest.TestCase):
    """A pointer/integer cast group seen only at -m64 is reported, not failed: the port builds -m32."""

    @staticmethod
    def group(warning, modes):
        row = finding('src/a.c', 'a', warning, ['src/a.c:5:9'])
        row['modes'] = modes
        return row

    def gate(self, head):
        with redirect_stdout(io.StringIO()) as out:
            code = C.report([], [head], [], [], {}, 0)
        return code, out.getvalue()

    def test_m64_only_cast_groups_are_reported_and_pass(self):
        for warning in ('-Wpointer-to-int-cast', '-Wint-to-pointer-cast'):
            code, out = self.gate(self.group(warning, 'm64'))
            self.assertEqual(code, 0, out)
            self.assertIn('REPORTED (m64 only', out)
            self.assertIn('1 m64-only cast groups reported', out)
            self.assertNotIn('NEW ' + warning, out)

    def test_cast_group_with_an_m32_site_still_fails(self):
        for modes in ('m32,m64', 'm32'):
            code, out = self.gate(self.group('-Wpointer-to-int-cast', modes))
            self.assertEqual(code, 1, out)
            self.assertIn('NEW -Wpointer-to-int-cast src/a.c a', out)

    def test_other_classes_seen_only_at_m64_still_fail(self):
        for warning in ('-Wint-conversion', '-Wincompatible-pointer-types', '-Wshadow'):
            code, out = self.gate(self.group(warning, 'm64'))
            self.assertEqual(code, 1, out)
            self.assertNotIn('REPORTED', out)

    def test_increases_carries_head_modes(self):
        rising = C.increases([], [self.group('-Wint-to-pointer-cast', 'm64')])
        self.assertEqual(rising[0]['modes'], 'm64')
        self.assertTrue(C.m64_only(rising[0]))


class AcceptedSitesTests(unittest.TestCase):
    """tools/lint/accepted_warning_sites.tsv: groups a change records are accepted once, by that change."""

    def repo(self, base_text=None):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        (root / 'tools/lint').mkdir(parents=True)
        git(root, 'init', '-q')
        (root / 'f').write_text('x\n')
        if base_text is not None:
            (root / C.ACCEPTED).write_text(base_text)
        git(root, 'add', '-A')
        git(root, 'commit', '-qm', 'base')
        return root

    SDK = frozenset({'RotTransPers', 'SetRotMatrix'})
    PTR = '-Wincompatible-pointer-types'

    @staticmethod
    def sdk_finding(file, function, per_site):
        """A finding with per-site messages {site: [message]} (lint_build's site_messages column)."""
        row = finding(file, function, AcceptedSitesTests.PTR, sorted(per_site))
        row['messages'] = ' | '.join(sorted({m for ms in per_site.values() for m in ms}))
        row['site_messages'] = json.dumps({k: sorted(v) for k, v in sorted(per_site.items())})
        return row

    @staticmethod
    def arg(n, f):
        return f"passing argument {n} of '{f}' from incompatible pointer type"

    def stamped(self, root, rows, base_text=None):
        (root / C.ACCEPTED).write_text('# header\n' + C.STAMP + C.stamp_of(base_text) + '\n' + C.ACCEPTED_HEADER
                                       + '\n' + ''.join(r + '\n' for r in rows))

    def gate(self, base, head, root):
        with redirect_stdout(io.StringIO()) as out:
            code = C.report(base, head, [], [], {}, 0, accepted=C.accepted_rows(root, 'HEAD'), sdk=self.SDK)
        return code, out.getvalue()

    def test_added_row_without_stamp_fails(self):
        # The old code honoured any row absent from BASE's copy (a mute): this must now fail the closure.
        root = self.repo()
        (root / C.ACCEPTED).write_text(C.ACCEPTED_HEADER + '\n' + self.PTR + '\tsrc/a.c\ta\t2\tSetRotMatrix\n')
        head = [self.sdk_finding('src/a.c', 'a', {'src/a.c:1:1': [self.arg(1, 'SetRotMatrix')],
                                                  'src/a.c:2:1': [self.arg(1, 'SetRotMatrix')]})]
        code, out = self.gate([], head, root)
        self.assertEqual(code, 1, out)
        self.assertIn('ACCEPTED ROW REFUSED', out)
        self.assertEqual(self.gate([], [], root)[0], 1)          # growth fails even when nothing rises

    def test_raised_row_without_stamp_fails_and_lowered_row_is_inert(self):
        text = '# old\n' + C.ACCEPTED_HEADER + '\n' + self.PTR + '\tsrc/a.c\ta\t2\t\n'
        root = self.repo(text)
        (root / C.ACCEPTED).write_text(text.replace('\t2\t', '\t3\t'))
        self.assertEqual(C.accepted_rows(root, 'HEAD')[0], {})
        self.assertEqual(len(C.accepted_rows(root, 'HEAD')[1]), 1)
        (root / C.ACCEPTED).write_text(text.replace('\t2\t', '\t1\t'))     # lowering is allowed
        self.assertEqual(C.accepted_rows(root, 'HEAD'), ({}, []))
        rising = [self.sdk_finding('src/a.c', 'a', {'src/a.c:1:1': [self.arg(1, 'RotTransPers')]})]
        self.assertEqual(self.gate([], rising, root)[0], 1)       # a BASE row honours nothing

    def test_stamped_row_honours_sdk_passing_argument_sites_up_to_its_count(self):
        root = self.repo()
        self.stamped(root, [self.PTR + '\tsrc/a.c\ta\t2\tRotTransPers', '-Wint-conversion\tsrc/a.c\ta\t5\t'])
        honoured, refused = C.accepted_rows(root, 'HEAD')
        self.assertEqual(honoured, {('src/a.c', 'a', self.PTR): 2})
        self.assertEqual(len(refused), 1)                         # class cannot be accepted
        self.stamped(root, [self.PTR + '\tsrc/a.c\ta\t2\tRotTransPers'])
        sdk2 = {'src/a.c:1:1': [self.arg(1, 'RotTransPers')], 'src/a.c:2:1': [self.arg(2, 'RotTransPers')]}
        code, out = self.gate([], [self.sdk_finding('src/a.c', 'a', sdk2)], root)
        self.assertEqual(code, 0, out)
        self.assertIn(f'accepted {self.PTR} src/a.c a: sites 0 -> 2', out)
        three = dict(sdk2, **{'src/a.c:3:1': [self.arg(1, 'RotTransPers')]})
        self.assertEqual(self.gate([], [self.sdk_finding('src/a.c', 'a', three)], root)[0], 1)

    def test_stamp_for_another_base_is_refused(self):
        root = self.repo()
        self.stamped(root, [self.PTR + '\tsrc/a.c\ta\t1\t'], base_text='an older copy\n')
        honoured, refused = C.accepted_rows(root, 'HEAD')
        self.assertEqual(honoured, {})
        self.assertIn('no --write-accepted stamp', refused[0])

    def test_assignment_initialization_and_return_sites_are_never_honoured(self):
        root = self.repo()
        self.stamped(root, [self.PTR + '\tsrc/a.c\ta\t2\t'])
        for message in ("assignment to 'ActorRecord *' from incompatible pointer type 'u8 *'",
                        "initialization of 'S *' from incompatible pointer type 'u8 *'",
                        "returning 'u8 *' from a function with incompatible return type 'S *'"):
            head = [self.sdk_finding('src/a.c', 'a', {'src/a.c:1:1': [self.arg(1, 'RotTransPers')],
                                                      'src/a.c:2:1': [message]})]
            code, out = self.gate([], head, root)
            self.assertEqual(code, 1, out)
            self.assertIn('not accepted', out)

    def test_non_sdk_callee_is_never_honoured(self):
        root = self.repo()
        self.stamped(root, [self.PTR + '\tsrc/a.c\ta\t1\t'])
        head = [self.sdk_finding('src/a.c', 'a', {'src/a.c:1:1': [self.arg(1, 'update_object_animation')]})]
        self.assertEqual(self.gate([], head, root)[0], 1)

    def test_pre_existing_other_sites_do_not_block_an_sdk_rise(self):
        root = self.repo()
        self.stamped(root, [self.PTR + '\tsrc/a.c\ta\t2\t'])
        assign = "assignment to 'S *' from incompatible pointer type 'u8 *'"
        base = [self.sdk_finding('src/a.c', 'a', {'src/a.c:5:1': [assign]})]
        head = [self.sdk_finding('src/a.c', 'a', {'src/a.c:6:1': [assign],              # shifted by an edit
                                                  'src/a.c:1:1': [self.arg(1, 'RotTransPers')]})]
        self.assertEqual(self.gate(base, head, root)[0], 0)
        old = dict(base[0]); old.pop('site_messages')                                   # a census without the column
        self.assertEqual(self.gate([old], head, root)[0], 0)

    def test_write_accepted_stamps_sdk_groups_and_drops_stale_rows(self):
        root = self.repo()
        (root / C.ACCEPTED).write_text(C.ACCEPTED_HEADER + '\n' + self.PTR + '\tsrc/z.c\tz\t4\t\n')  # no longer rises
        head = [self.sdk_finding('src/b.c', 'b', {'src/b.c:1:1': [self.arg(1, 'SetRotMatrix')]}),
                self.sdk_finding('src/c.c', 'c', {'src/c.c:1:1': ["assignment to 'S *' from incompatible pointer type 'u8 *'"]}),
                finding('src/b.c', 'b', '-Wshadow', ['src/b.c:2:1'])]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report([], head, [], [], {}, 0, write_root=root, base='HEAD', sdk=self.SDK), 1)
        rows = (root / C.ACCEPTED).read_text().splitlines()
        self.assertIn(self.PTR + '\tsrc/b.c\tb\t1\tSetRotMatrix', rows)
        self.assertFalse(any('src/c.c' in r or 'src/z.c' in r for r in rows), rows)
        self.assertEqual(C.accepted_rows(root, 'HEAD'), ({('src/b.c', 'b', self.PTR): 1}, []))
        self.assertEqual(self.gate([], head[:1], root)[0], 0)

    def test_row_rekeyed_to_a_recorded_rename_is_carried_not_added(self):
        text = '# old\n' + C.ACCEPTED_HEADER + '\n' + self.PTR + '\tsrc/old.c\told_name\t2\tStoreImage\n'
        root = self.repo(text)
        rekeyed = text.replace('src/old.c\told_name', 'src/new.c\tnew_name')
        (root / C.ACCEPTED).write_text(rekeyed)
        names = {'old_name': {'0x80025ffc'}, 'new_name': {'0x80025ffc'}, 'other': {'0x80010000'}}
        renames = {'src/new.c': 'src/old.c'}
        self.assertEqual(C.accepted_rows(root, 'HEAD', names, renames), ({}, []))
        # without the rename record, an unrelated name, a file that git does not record renamed, or a raised
        # count, the new key is an added row and is refused
        self.assertEqual(len(C.accepted_rows(root, 'HEAD', dict(names, new_name={'0x80010004'}), renames)[1]), 1)
        (root / C.ACCEPTED).write_text(rekeyed.replace('\t2\t', '\t3\t'))
        self.assertEqual(len(C.accepted_rows(root, 'HEAD', names, renames)[1]), 1)
        # a row left behind by a file rename that landed before BASE (BASE has no src/old.c) carries too
        self.assertFalse((root / 'src/old.c').exists())
        (root / C.ACCEPTED).write_text(rekeyed)
        self.assertEqual(C.accepted_rows(root, 'HEAD', names, {}), ({}, []))
        (root / 'src').mkdir()
        (root / 'src/old.c').write_text('int x;\n')
        git(root, 'add', 'src/old.c'); git(root, 'commit', '-qm', 'old.c exists at BASE')
        (root / C.ACCEPTED).write_text(rekeyed)
        self.assertEqual(len(C.accepted_rows(root, 'HEAD', names, {})[1]), 1)
        # the old key still present: the new key is a second row, not a carry
        (root / C.ACCEPTED).write_text(text + self.PTR + '\tsrc/new.c\tnew_name\t1\t\n')
        self.assertEqual(len(C.accepted_rows(root, 'HEAD', names, renames)[1]), 1)
        # a carried row honours nothing: its group rising still fails
        (root / C.ACCEPTED).write_text(rekeyed)
        with patch.object(C, 'recorded_renames', return_value=names), \
                patch.object(C, 'accepted_renames', return_value=renames):
            rising = [self.sdk_finding('src/new.c', 'new_name', {'src/new.c:1:1': [self.arg(1, 'RotTransPers')]})]
            self.assertEqual(self.gate([], rising, root)[0], 1)
            self.assertEqual(self.gate([], [], root)[0], 0)
            # --write-accepted keeps the carried row (it is BASE's record), as it keeps BASE's own rows
            with redirect_stdout(io.StringIO()):
                C.report([], [], [], [], {}, 0, write_root=root, base='HEAD', sdk=self.SDK)
            self.assertIn(self.PTR + '\tsrc/new.c\tnew_name\t2\tStoreImage',
                          (root / C.ACCEPTED).read_text().splitlines())

    def test_row_of_an_unrenamed_function_in_a_renamed_file_is_carried(self):
        text = '# old\n' + C.ACCEPTED_HEADER + '\n' + self.PTR + '\tsrc/old.c\tkept\t2\tStoreImage\n'
        root = self.repo(text)
        moved = text.replace('src/old.c\tkept', 'src/new.c\tkept')
        (root / C.ACCEPTED).write_text(moved)
        names = {'old_name': {'0x80025ffc'}, 'new_name': {'0x80025ffc'}}
        self.assertEqual(C.accepted_rows(root, 'HEAD', names, {'src/new.c': 'src/old.c'}), ({}, []))
        # without git's rename record, or with a raised count, the moved key is an added row
        self.assertEqual(len(C.accepted_rows(root, 'HEAD', names, {})[1]), 1)
        (root / C.ACCEPTED).write_text(moved.replace('\t2\t', '\t3\t'))
        self.assertEqual(len(C.accepted_rows(root, 'HEAD', names, {'src/new.c': 'src/old.c'})[1]), 1)

    def test_sdk_functions_reads_include_sdk(self):
        root = self.repo()
        (root / 'include/sdk').mkdir(parents=True)
        (root / 'include/sdk/libgte.h').write_text('/* RotX(void); */\n#define setXY(p) ((p)->x = 0)\n'
                                                   'struct MATRIX * RotMatrix(struct SVECTOR *, struct MATRIX *);\n'
                                                   'typedef void (*Callback)(void);\n')
        self.assertEqual(C.sdk_functions(root), {'RotMatrix'})


class JoinedFileTests(unittest.TestCase):
    """Several files joined into one: a routine that keeps its name takes its warnings and its accepted row along.  Every
    case goes through both callers, the closure and the full census."""

    PTR = '-Wincompatible-pointer-types'
    A, B = "passing argument 1 of 'RotMatrix' from incompatible pointer type", 'assignment from incompatible pointer type'
    LONG = 'void one(void) {\n' + ''.join('    step_%d();\n' % i for i in range(30)) + '}\n'
    PARTS = {'src/x/one.c': 'void one(void) {}\n', 'src/x/two.c': 'void two(void) {}\n', 'src/x/three.c': 'void three(void) {}\n'}
    ROWS = {'1': 'src/x/one.c', '2': 'src/x/two.c', '3': 'src/x/three.c'}
    NAMED = {'1': ['one'], '2': ['two'], '3': ['three']}
    # long enough that git pairs no part with it
    JOINED = ''.join('extern int count_%d;\n' % i for i in range(20)) + \
        'void one(void) {}\nstatic void two(void) {}\nstatic void three(void) {}\n'

    def write(self, files):
        for path, text in files.items():
            (self.root / path).parent.mkdir(parents=True, exist_ok=True)
            (self.root / path).write_text(text)

    def books(self, rows, named, extra=()):
        self.write({'ledger/layout.jsonl': ''.join(json.dumps(dict(id='d/func_8000000' + k, path=v)) + '\n'
                                                   for k, v in rows.items()),
                    'ledger/rows.jsonl': ''.join(json.dumps(dict(id='d/func_8000000' + k, **dict(extra).get(k, {}))) + '\n'
                                                 for k in rows),
                    'config/names.tsv': ''.join('0x8000000%s\tfunc_8000000%s\t%s\tnote\n' % (k, k, n)
                                                for k, names in named.items() for n in names)})

    def base(self, files=None, rows=None, named=None, accepted=()):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name) / 'game'
        self.write({'include/h.h': 'int h;\n', **(files or self.PARTS)})
        self.books(rows or self.ROWS, named or self.NAMED)
        self.accept(accepted)
        git(self.root, 'init', '-q')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'base')

    def head(self, files=None, rows=None, named=None, extra=()):
        for path in (self.root / 'src').rglob('*.c'):
            path.unlink()
        files = files or {'src/x.c': self.JOINED}
        self.write(files)
        self.books(rows or {k: 'src/x.c' for k in self.ROWS}, named or self.NAMED, extra)
        git(self.root, 'add', '-A')

    def accept(self, rows):
        self.write({C.ACCEPTED: C.ACCEPTED_HEADER + '\n' + ''.join('%s\t%s\t%s\t%d\tRotMatrix\n' % (self.PTR, *r) for r in rows)})

    def refused(self):
        return len(C.accepted_rows(self.root, 'HEAD', {}, {})[1])

    def group(self, file, function, *messages, tu=None, line=5):
        """One finding group: a site for each message, seen by one unit."""
        sites = {'%s:%d:1' % (file, line + k): [m] for k, m in enumerate(messages)}
        return tu or file, dict(file=file, function=function, warning=self.PTR, count=len(sites), sites=';'.join(sites),
                                messages=' | '.join(sorted(set(messages))), site_messages=json.dumps(sites),
                                modes='m32')

    def gate(self, base, head):
        """(closure exit code, full exit code) for findings [(unit, group)]."""
        root, out = self.root, self.root.parent
        units = {str(p.relative_to(root)): ['r'] for p in (root / 'src').rglob('*.c')}

        def seen(findings, tus=None):
            rows = []
            for tu, row in findings:
                if tus is None or tu in tus:
                    rows = C.merge_findings(rows, [dict(row)])
            return rows

        def lint(tree, tus, *_, **__):
            return seen(head if Path(tree).resolve() == root.resolve() else base, set(tus)), []

        def census(directory, findings):
            directory.mkdir(parents=True, exist_ok=True)
            C.lint_build.write_tsv(directory / 'lint_findings.tsv', ['file', 'function', 'warning', 'count', 'modes', 'sites',
                                                                    'messages', 'site_messages'], seen(findings))
            (directory / 'lint_units.tsv').write_text('tu\trows\n' + ''.join('%s\tr\n' % u for u in units))
            (directory / 'lint_compile_failures.tsv').write_text('tu\tmode\tphase\tfirst_error\n')
            (directory / 'lint_summary.json').write_text(json.dumps(dict(untagged_findings=0)))

        def full(argv):
            census(Path(argv[argv.index('--out') + 1]), head)
            return 0

        census(out / 'census', base)
        common = ['HEAD', '--root', str(root), '--port', str(root), '--no-decl-check']
        codes, self.said = [], ''
        for more in ([], ['--full', '--base-census', str(out / 'census')]):
            with patch.object(C.lint_build, 'units', return_value=units), patch.object(C, 'lint_tree', side_effect=lint), \
                    patch.object(C.lint_build, 'partition_consumers', return_value=set()), \
                    patch.object(C.lint_build, 'main', side_effect=full), redirect_stdout(io.StringIO()) as text:
                codes.append(C.main(common + ['--out', str(out / ('full' if more else 'closure'))] + more))
            self.said += text.getvalue()
        return tuple(codes)

    def test_a_joined_routine_takes_its_sites_and_its_row_along(self):
        self.base(accepted=[('src/x/two.c', 'two', 2)])
        self.head()
        old = [self.group('src/x/two.c', 'two', self.A, self.B)]
        self.accept([('src/x.c', 'two', 2)])
        self.assertEqual(self.gate(old, [self.group('src/x.c', 'two', self.A, self.B, line=40)]), (0, 0), self.said)
        self.accept([('src/x.c', 'two', 3)])
        self.assertEqual(self.gate(old, []), (1, 1))
        self.accept([])
        self.assertEqual(self.gate(old, [self.group('src/x.c', 'two', self.A)]), (0, 0), self.said)
        self.assertEqual(self.gate(old, [self.group('src/x.c', 'two', self.A, self.B, self.B)]), (1, 1))
        self.assertEqual(self.gate(old, [self.group('src/x.c', 'three', self.A)]), (1, 1))

    def test_no_message_may_stand_at_more_sites_than_before(self):
        self.base()
        self.head()
        old = [self.group('src/x/two.c', 'two', self.A, self.B)]
        self.assertEqual(self.gate(old, [self.group('src/x.c', 'two', self.B, self.B)]), (1, 1))
        # a census without the messages of each site cannot say it: only a group of one message is followed then
        for messages, codes in (((self.A, self.A), 0), ((self.A, self.B), 1)):
            groups = [self.group(f, 'two', *messages)[1] for f in ('src/x/two.c', 'src/x.c')]
            for g in groups:
                g.pop('site_messages')
            followed = C.increases(C.follow_joined(groups[:1], groups[1:], {('src/x.c', 'two'): 'src/x/two.c'}), groups[1:])
            self.assertEqual(len(followed), codes)

    def test_a_row_carries_its_own_routine_only(self):
        # the row of `two` goes into x.c; `helper` stood beside it, and x.c has another routine of that name
        self.base(dict(self.PARTS, **{'src/x/two.c': 'static void helper(void) {}\nvoid two(void) {}\n'}),
                  accepted=[('src/x/two.c', 'helper', 1)])
        self.head({'src/x.c': self.JOINED + 'static void helper(void) { other(); }\n'})
        self.accept([('src/x.c', 'helper', 1)])
        self.assertEqual(self.refused(), 1)
        self.accept([])
        self.assertEqual(self.gate([self.group('src/x/two.c', 'helper', self.A)], [self.group('src/x.c', 'helper', self.A)]), (1, 1))
        self.assertEqual(self.gate([self.group('src/x/two.c', 'two', self.A)], [self.group('src/x.c', 'two', self.A)]), (0, 0), self.said)

    def test_the_name_has_to_be_the_only_one_and_the_same(self):
        old, new = [self.group('src/x/two.c', 'two', self.A)], [self.group('src/x.c', 'two', self.A)]
        # banks share addresses: another name of the address is harmless until the file defines it too
        # (two rows have it: for one alone pair_recorded_renames would take the two names for a rename of the file)
        shared = dict(self.NAMED, **{'1': ['one', 'elsewhere'], '2': ['two', 'elsewhere']})
        self.base(named=shared)
        self.head(named=shared)
        self.assertEqual(self.gate(old, new), (0, 0), self.said)
        self.head({'src/x.c': self.JOINED + 'static void elsewhere(void) {}\n'}, named=shared)
        self.assertEqual(self.gate(old, new), (1, 1))
        # the row is called `three` now; the `two` of the new file is somebody else
        self.base()
        self.head({'src/x.c': self.JOINED}, named={'1': ['one'], '2': ['three'], '3': ['two']})
        self.assertEqual(self.gate(old, new), (1, 1))
        # the address behind a data prefix comes from the module entry, the true name from ledger/rows.jsonl
        self.base()
        self.head(named={'1': ['one'], '8': ['two'], '3': ['three']})
        self.assertEqual(self.gate(old, new), (1, 1))
        self.head(named={'1': ['one'], '8': ['two'], '3': ['three']}, extra={'2': dict(true_name='func_80000008')})
        self.assertEqual(self.gate(old, new), (0, 0), self.said)
        self.head(named={'1': ['one'], '8': ['two'], '3': ['three']})
        self.write({'config/overlays/modules.json': json.dumps(dict(modules=[dict(members=[
            dict(id='d/func_80000002', vma=0x80000004, body_offset=4)])]))})
        self.assertEqual(self.gate(old, new), (0, 0), self.said)

    def test_an_address_that_only_the_new_module_entry_gives_reads_both_names(self):
        old, new = [self.group('src/x/two.c', 'two', self.A)], [self.group('src/x.c', 'two', self.A)]
        entry = {'config/overlays/modules.json': json.dumps(dict(modules=[dict(members=[
            dict(id='d/func_80000002', vma=0x80000008)])]))}
        for name, code in (('two', 0), ('three', 1)):       # what BASE calls the address
            self.base(named={'1': ['one'], '8': [name]})
            self.head(named={'1': ['one'], '8': ['two']})
            self.assertEqual(self.gate(old, new), (1, 1))
            self.write(entry)
            self.assertEqual(self.gate(old, new), (code, code), self.said)

    def test_a_borrowed_address_takes_no_name_that_another_row_has(self):
        # `f` is the routine at C, and is called `k` now; the routine at 4 (behind a prefix: at 8) takes the name `f`
        key = ('src/x/a.c', 'f', 1)
        self.base({'src/x/a.c': 'void f(void) { draw_old(); }\nstatic void local_body(void) { draw_body(); }\n',
                   'src/x.c': self.LONG}, rows={'1': 'src/x.c', 'C': 'src/x/a.c', '4': 'src/x/a.c'},
                  named={'1': ['one'], 'C': ['f'], '8': ['f']}, accepted=[key])
        self.head({'src/x.c': self.LONG + 'void k(void) { draw_old(); }\nstatic void f(void) { draw_body(); }\n'},
                  rows={'1': 'src/x.c', 'C': 'src/x.c', '4': 'src/x.c'}, named={'1': ['one'], 'C': ['k'], '8': ['f']})
        self.write({'config/overlays/modules.json': json.dumps(dict(modules=[dict(members=[
            dict(id='d/func_80000004', vma=0x80000004, body_offset=4)])]))})
        self.assertEqual(self.gate([self.group('src/x/a.c', 'f', self.A)], [self.group('src/x.c', 'f', self.A)]), (1, 1))
        self.accept([('src/x.c', 'f', 1)])
        self.assertEqual(self.refused(), 1)

    def test_a_competing_definition_is_found_however_it_is_written(self):
        old, new = [self.group('src/x/two.c', 'two', self.A)], [self.group('src/x.c', 'two', self.A)]
        for text, code in (('static void\ntwo(void) { keep(); }\n', 1), ('    static void two(void)\n{ keep(); }\n', 1),
                           ('static void two(a)\n    int a;\n{ keep(); }\n', 1),
                           ('static void (*two(void))(int) { return keep; }\n', 1),
                           ('void two(void);\nvoid user(void) { if (two()) { keep(); } two(); }\n', 0)):
            self.base(dict(self.PARTS, **{'src/x/one.c': self.LONG + text}))
            self.head({'src/x.c': self.LONG + 'static void two(void) {}\nstatic void three(void) {}\n'})
            self.assertIn(('R', 'src/x/one.c', 'src/x.c'), C.changes(self.root, 'HEAD', None))
            self.assertEqual(self.gate(old, new), (code, code), text + self.said)

    def test_every_source_of_the_new_file_counts(self):
        old, new = [self.group('src/x/two.c', 'two', self.A)], [self.group('src/x.c', 'two', self.A)]
        twice = 'static void two(void) {}\n'
        # another deleted part, the part that git records as renamed, and a deleted file that no row places
        self.base(dict(self.PARTS, **{'src/x/three.c': self.PARTS['src/x/three.c'] + twice}))
        self.head()
        self.assertEqual(self.gate(old, new), (1, 1))
        self.base(dict(self.PARTS, **{'src/x/one.c': self.LONG + twice}))
        self.head({'src/x.c': self.LONG + twice + 'static void three(void) {}\n'})
        self.assertIn(('R', 'src/x/one.c', 'src/x.c'), C.changes(self.root, 'HEAD', None))
        self.assertEqual(self.gate(old, new), (1, 1))
        self.base(dict(self.PARTS, **{'src/x/loose.c': twice}))
        self.head()
        self.assertEqual(self.gate(old, new), (1, 1))
        # the new file's own text on BASE
        self.base(dict(self.PARTS, **{'src/x.c': twice}))
        self.head()
        self.assertEqual(self.gate(old, new), (1, 1))

    def test_one_base_row_answers_one_head_row(self):
        named = dict(self.NAMED, **{'3': ['two']})
        self.base({'src/x/two.c': self.PARTS['src/x/two.c'], 'src/x/one.c': self.PARTS['src/x/one.c']},
                  rows={'1': 'src/x/one.c', '2': 'src/x/two.c', '3': 'src/x/two.c'}, named=named,
                  accepted=[('src/x/two.c', 'two', 2)])
        self.head({'src/x.c': 'static void two(void) {}\n', 'src/y.c': 'static void two(void) {}\nvoid one(void) {}\n'},
                  rows={'1': 'src/y.c', '2': 'src/x.c', '3': 'src/y.c'}, named=named)
        self.accept([('src/x.c', 'two', 2), ('src/y.c', 'two', 2)])
        self.assertEqual(self.refused(), 2)
        self.assertEqual(self.gate([], []), (1, 1))
        # the rule holds over all ways to follow a row: one asks by a join, one by a rename at one address
        key = ('src/x/two.c', 'two', self.PTR)
        head = {('src/x.c', 'two', self.PTR): 2, ('src/x/two.c', 'renamed', self.PTR): 2}
        names = {'two': {'0x80000002'}, 'renamed': {'0x80000002'}}
        self.assertEqual(C.carried_rows(head, {key: 2}, names, {}, joined={('src/x.c', 'two'): 'src/x/two.c'}), {})

    def test_the_parts_bring_nothing_of_a_header_or_of_another_routine(self):
        self.base()
        self.head()
        old = [self.group('src/x/two.c', 'two', self.A), self.group('include/h.h', 'h', self.A, tu='src/x/two.c')]
        new = [self.group('src/x.c', 'two', self.A), self.group('include/h.h', 'h', self.B, tu='src/x.c', line=14)]
        codes = self.gate(old, new)
        self.assertEqual(codes[0], 1)
        self.assertIn('NEW %s include/h.h h: sites 0 -> 1' % self.PTR, self.said)
        # a full census has every unit of BASE by itself; for the header the join changes nothing there
        with patch.object(C, 'joined_functions', return_value={}):
            self.assertEqual(self.gate(old[1:], new[1:])[1], self.gate(old, new[1:])[1])
        with_join = self.gate(old[1:], new[1:])[1]
        with patch.object(C, 'joined_functions', return_value={}):
            self.assertEqual(self.gate(old[1:], new[1:])[1], with_join)

    def test_joins_into_a_part_or_a_standing_file_and_a_move_that_git_does_not_see(self):
        old = [self.group('src/x/two.c', 'two', self.A)]
        self.base(dict(self.PARTS, **{'src/x/one.c': self.LONG}))
        self.head({'src/x/one.c': self.LONG + 'static void two(void) {}\n'}, rows={'1': 'src/x/one.c', '2': 'src/x/one.c'})
        self.assertEqual(self.gate(old, [self.group('src/x/one.c', 'two', self.A)]), (0, 0), self.said)
        self.head({'src/x.c': self.LONG + 'static void two(void) {}\n'}, rows={'1': 'src/x.c', '2': 'src/x.c'})
        self.assertEqual(self.gate(old, [self.group('src/x.c', 'two', self.A)]), (0, 0), self.said)
        self.base()
        self.head({'src/y.c': 'static int count;\n' * 9 + 'void two(void) { count++; }\n'}, rows={'2': 'src/y.c'})
        self.assertIn(('D', 'src/x/two.c', None), C.changes(self.root, 'HEAD', None))
        self.assertEqual(self.gate(old, [self.group('src/y.c', 'two', self.A)]), (0, 0), self.said)

    def test_a_part_that_still_stands_is_not_followed(self):
        self.base()
        self.head({'src/x.c': self.JOINED, 'src/x/two.c': self.PARTS['src/x/two.c']})
        self.assertEqual(self.gate([self.group('src/x/two.c', 'two', self.A)],
                                   [self.group('src/x/two.c', 'two', self.A), self.group('src/x.c', 'two', self.A)]), (1, 1))


class MissingResultTests(unittest.TestCase):
    """Hand-written -Wreturn-type rows: one test for each condition, and the fault the class is watched for."""

    RET = '-Wreturn-type'
    REASON = 'the original sets no result here; five callers in C, none reads it'
    SOURCE = ('#include "a.h"\n'
              's32 poll(s32 mode)\n'
              '{\n'
              '    if (mode) {\n'
              '        /* BUG: retail sets no result on this path; no caller reads one. */\n'
              '        drain();\n'
              '    } else {\n'
              '        return 2;\n'
              '    }\n'
              '}\n')
    CALLER = ('void loop(s32 n)\n{\n    poll(2);\n    while (n) {\n        if (n & 1)\n            poll(n);\n        else\n'
              '            poll(1);\n        switch (n) {\n        case 3: (void)poll(3); break;\n        }\n        n--;\n    }\n}\n')

    def tree(self, source=None, caller=None, row=None, stamp=True, header='s32 poll(s32 mode);\n'):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        for folder in ('tools/lint', 'src', 'include'):
            (root / folder).mkdir(parents=True)
        git(root, 'init', '-q')
        (root / 'include/a.h').write_text('/* poll says 2 */\n' + header)
        git(root, 'add', '-A'); git(root, 'commit', '-qm', 'base')
        (root / 'src/a.c').write_text(self.SOURCE if source is None else source)
        (root / 'src/b.c').write_text(self.CALLER if caller is None else caller)
        row = '\t'.join([self.RET, 'src/a.c', 'poll', '1', '', self.REASON]) if row is None else row
        (root / C.ACCEPTED).write_text((C.STAMP + C.stamp_of(None) + '\n' if stamp else '')
                                       + C.ACCEPTED_HEADER + '\n' + row + '\n')
        return root

    def rising(self, sites=('src/a.c:10:1',), message=C.NO_RESULT):
        return [dict(finding('src/a.c', 'poll', self.RET, list(sites)), messages=message)]

    def gate(self, root, head=None, **more):
        with redirect_stdout(io.StringIO()) as out:
            code = C.report([], self.rising() if head is None else head, [], [], {}, 0,
                            accepted=C.accepted_rows(root, 'HEAD'),
                            reasons=C.read_reasons((root / C.ACCEPTED).read_text()), tree=root, **more)
        return code, out.getvalue()

    def refused(self, root, why, head=None):
        code, out = self.gate(root, head)
        self.assertEqual(code, 1, out)
        self.assertIn(why, out)

    def test_a_row_that_meets_every_condition_is_honoured(self):
        code, out = self.gate(self.tree())
        self.assertEqual(code, 0, out)
        self.assertIn('accepted -Wreturn-type src/a.c poll: sites 0 -> 1', out)

    def test_a_missing_result_without_a_row_fails(self):
        self.refused(self.tree(row=''), 'NEW -Wreturn-type src/a.c poll')

    def test_the_row_needs_a_reason(self):
        for reason in ('', '\t', '\t  '):
            self.refused(self.tree(row='\t'.join([self.RET, 'src/a.c', 'poll', '1']) + reason), 'gives its reason in column 6')

    def test_the_row_needs_the_stamp(self):
        self.refused(self.tree(stamp=False), 'no --write-accepted stamp')

    def test_the_row_accepts_one_site_only(self):
        self.refused(self.tree(row='\t'.join([self.RET, 'src/a.c', 'poll', '2', '', self.REASON])), 'accepts one site')
        self.refused(self.tree(), 'NEW -Wreturn-type', self.rising(('src/a.c:8:1', 'src/a.c:10:1')))

    def test_a_bare_return_is_not_a_missing_result(self):
        self.refused(self.tree(), 'a message other than',
                     self.rising(message="'return' with no value, in function returning non-void"))
        self.refused(self.tree(), 'a message other than',
                     self.rising(message=C.NO_RESULT + " | 'return' with no value, in function returning non-void"))

    def test_the_routine_says_so_itself(self):
        plain = self.SOURCE.replace('BUG: retail', 'Retail')
        self.refused(self.tree(source=plain), 'no `BUG:` comment')
        above = '/* BUG: of the routine above. */\n' + plain
        self.refused(self.tree(source=above), 'no `BUG:` comment', self.rising(('src/a.c:11:1',)))

    def test_a_result_that_is_read_refuses_the_row(self):
        for text in ('void f(void)\n{\n    s32 x = poll(1);\n}\n',
                     's32 f(void)\n{\n    return poll(1);\n}\n',
                     'void f(void)\n{\n    if (poll(1)) g();\n}\n',
                     'void f(void)\n{\n    x = (s32)poll(1);\n}\n',
                     'void f(void)\n{\n    g(1, poll(1));\n}\n',
                     'void f(void)\n{\n    x = y ? 1 : poll(1);\n}\n',
                     'void f(void)\n{\n    x = poll(1) + 1;\n}\n',
                     'void f(void)\n{\n    while (!poll(1));\n}\n'):
            self.refused(self.tree(caller=text), 'a result may be read: src/b.c:3')

    def test_an_address_or_a_macro_may_read_it(self):
        self.refused(self.tree(caller='s32 (*table[1])(s32) = { poll };\n'), 'named without a call')
        self.refused(self.tree(header='s32 poll(s32 mode);\n#define WAIT() \\\n    poll(1);\n'), 'named in a preprocessor line')

    def test_comments_strings_and_longer_names_are_no_reads(self):
        text = '/* x = poll(1) */\nvoid f(void)\n{\n    puts("poll(1) + 1");\n    y = poll_all(1);\n    default_: poll(2);\n}\n'
        self.assertEqual(self.gate(self.tree(caller=text))[0], 0)

    def test_other_classes_are_still_refused(self):
        self.refused(self.tree(row='\t'.join(['-Wint-conversion', 'src/a.c', 'poll', '1', '', self.REASON])),
                     'class cannot be accepted')

    def test_write_accepted_stamps_a_hand_written_row_and_makes_none(self):
        root = self.tree(stamp=False)
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report([], self.rising(), [], [], {}, 0, write_root=root, base='HEAD', tree=root,
                                      reasons=C.read_reasons((root / C.ACCEPTED).read_text())), 0)
        self.assertIn('\t'.join([self.RET, 'src/a.c', 'poll', '1', '', self.REASON]), (root / C.ACCEPTED).read_text())
        self.assertEqual(self.gate(root)[0], 0)
        root = self.tree(row='')
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report([], self.rising(), [], [], {}, 0, write_root=root, base='HEAD', tree=root), 1)
        self.assertNotIn('poll', (root / C.ACCEPTED).read_text())


class RecordedRenamePairTests(unittest.TestCase):
    """A small file renamed with its function changes too much for git -M; names.tsv pairs it."""

    def test_deleted_and_added_files_pair_through_one_address(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        (root / 'config').mkdir()
        (root / 'src/a').mkdir(parents=True)
        (root / 'config/names.tsv').write_text(
            '0x80016530\tfunc_80016530\tget_value\tx\n0x80016530\tfunc_80016530\tset_flag_19\ty\n'
            '0x80016288\tfunc_80016288\tcount_down\tx\n0x80016288\tfunc_80016288\tset_flag_00\ty\n')
        (root / 'src/a/get_value_b.c').write_text('/* Calls f. */\ns32 get_value(void) { return f(19); }\n')
        (root / 'src/a/count_down_second.c').write_text('/* Calls g. */\ns32 count_down(void)\n{\n    return f(0);\n}\n')
        (root / 'src/a/keep.c').write_text('int keep(void) { return 0; }\n')
        git(root, 'init', '-q'); git(root, 'add', '-A'); git(root, 'commit', '-qm', 'base')
        git(root, 'mv', 'src/a/get_value_b.c', 'src/a/set_flag_19.c')
        git(root, 'mv', 'src/a/count_down_second.c', 'src/a/set_flag_00.c')
        (root / 'src/a/set_flag_19.c').write_text('/* Sets flag 19. */\ns32 set_flag_19(void) { return f(19); }\n')
        (root / 'src/a/set_flag_00.c').write_text('/* Sets flag 0. */\ns32 set_flag_00(void) { return f(0); }\n')
        (root / 'src/a/unrelated.c').write_text('int unrelated(void) { return 1; }\n')
        git(root, 'add', '-A'); git(root, 'commit', '-qm', 'renamed')
        rows = C.changes(root, 'HEAD~1', 'HEAD')
        self.assertIn(('R', 'src/a/get_value_b.c', 'src/a/set_flag_19.c'), rows)
        self.assertIn(('R', 'src/a/count_down_second.c', 'src/a/set_flag_00.c'), rows)
        self.assertIn(('A', None, 'src/a/unrelated.c'), rows)
        # two added files at the deleted function's address: ambiguous, left unpaired
        (root / 'config/names.tsv').write_text((root / 'config/names.tsv').read_text()
                                               + '0x80016530\tfunc_80016530\tunrelated\tz\n')
        git(root, 'add', '-A'); git(root, 'commit', '-qm', 'ambiguous')
        rows = C.changes(root, 'HEAD~2', 'HEAD')
        self.assertIn(('D', 'src/a/get_value_b.c', None), rows)
        self.assertIn(('R', 'src/a/count_down_second.c', 'src/a/set_flag_00.c'), rows)


class RenameAndFullTests(unittest.TestCase):
    def test_rename_hint(self):
        base = [finding('src/a.c', 'old_name', '-Wshadow', ['src/a.c:4:1'])]
        head = [finding('src/a.c', 'new_name', '-Wshadow', ['src/a.c:4:1'])]
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(C.report(base, head, [], [], {}, 0), 1)
        self.assertIn('hint: possibly old_name renamed', out.getvalue())

    def test_rename_recorded_in_names_is_not_new(self):
        base = [finding('src/a.c', 'old_name', '-Wshadow', ['src/a.c:4:1'])]
        head = [finding('src/a.c', 'new_name', '-Wshadow', ['src/a.c:4:1'])]
        names = {'old_name': {'0x80024050'}, 'new_name': {'0x80024050'}}
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(C.report(base, head, [], [], {}, 0, names), 0)
        self.assertIn('renamed -Wshadow src/a.c old_name -> new_name', out.getvalue())
        moved = [finding('src/a.c', 'new_name', '-Wshadow', ['src/a.c:9:1'])]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report(base, moved, [], [], {}, 0, names), 1)   # a different site is new
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report(base, head, [], [], {}, 0, {'new_name': {'0x1'}}), 1)  # no names.tsv row
        shifted = lambda path, line: line + 5                       # an edit above moved the function down
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report(base, moved, [], [], {}, 0, names, shifted), 0)
        edited = lambda path, line: None                            # the site's own line was edited
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report(base, moved, [], [], {}, 0, names, edited), 1)

    def test_rename_of_a_callee_on_the_warning_line_moves_only_the_column(self):
        base = [finding('src/a.c', 'old_name', '-Wint-conversion', ['src/a.c:4:61'])]
        head = [finding('src/a.c', 'new_name', '-Wint-conversion', ['src/a.c:4:40'])]
        names = {'old_name': {'0x80024050'}, 'new_name': {'0x80024050'}}
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(C.report(base, head, [], [], {}, 0, names), 0)
        self.assertIn('renamed -Wint-conversion src/a.c old_name -> new_name', out.getvalue())
        other_line = [finding('src/a.c', 'new_name', '-Wint-conversion', ['src/a.c:5:40'])]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report(base, other_line, [], [], {}, 0, names), 1)   # another line is new

    def test_function_and_callee_renamed_with_line_shift_is_not_new(self):
        msg = "passing argument 4 of '%s' makes integer from pointer without a cast"
        base = [dict(finding('src/a.c', 'old_fn', '-Wint-conversion', ['src/a.c:779:80'], 2),
                     messages=msg % 'old_callee')]
        head = [dict(finding('src/a.c', 'new_fn', '-Wint-conversion', ['src/a.c:780:81'], 2),
                     messages=msg % 'new_callee')]
        names = {'old_fn': {'0x80024050'}, 'new_fn': {'0x80024050'},
                 'old_callee': {'0x80024100'}, 'new_callee': {'0x80024100'}}

        def line_map(path, line):                                   # the line is edited, an include sits above
            return None if line == 779 else line + 1
        line_map.inplace = lambda path, line: line + 1
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(C.report(base, head, [], [], {}, 0, names, line_map), 0, out.getvalue())
        self.assertIn('renamed -Wint-conversion src/a.c old_fn -> new_fn', out.getvalue())
        # the callee rename is not recorded at one address: the message differs, so the group is new
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report(base, head, [], [], {}, 0, dict(names, new_callee={'0x1'}), line_map), 1)

    def test_renamed_callees_that_sort_in_another_order_are_not_new(self):
        # the census sorts a group's messages, so new callee names can stand in another order than the old ones
        msg = "passing argument 1 of '%s' from incompatible pointer type"
        joined = lambda *callees: ' | '.join(sorted(msg % c for c in callees))
        sites = lambda first: ['src/a.c:%d:9' % (first + n) for n in (0, 4, 7)]
        warning = '-Wincompatible-pointer-types'
        base = [dict(finding('src/a.c', 'old_fn', warning, sites(20), 6),
                     messages=joined('rebuild', 'refresh_kept', 'refresh_old'))]
        head = [dict(finding('src/a.c', 'new_fn', warning, sites(11), 6),
                     messages=joined('refresh_kept', 'reload_a', 'reload_b'))]
        names = {'old_fn': {'0x80024050'}, 'new_fn': {'0x80024050'}, 'refresh_kept': {'0x80024300'},
                 'refresh_old': {'0x80024100'}, 'reload_a': {'0x80024100'},
                 'rebuild': {'0x80024200'}, 'reload_b': {'0x80024200'}}
        line_map = lambda path, line: None
        line_map.inplace = lambda path, line: line - 9
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(C.report(base, head, [], [], {}, 0, names, line_map), 0, out.getvalue())
        # a callee at another address, a message more or a message of another kind is new
        for messages in (joined('refresh_kept', 'reload_a', 'other'),
                         joined('refresh_kept', 'reload_a', 'reload_b', 'other'),
                         joined('refresh_kept', 'reload_a', 'reload_b').replace('argument 1', 'argument 2', 1)):
            with redirect_stdout(io.StringIO()):
                self.assertEqual(C.report(base, [dict(head[0], messages=messages)], [], [], {}, 0,
                                          dict(names, other={'0x80024400'}), line_map), 1, messages)

    def test_callee_renamed_but_count_rises_is_new(self):
        msg = "passing argument 4 of '%s' makes integer from pointer without a cast"
        base = [dict(finding('src/a.c', 'old_fn', '-Wint-conversion', ['src/a.c:779:80'], 2),
                     messages=msg % 'old_callee')]
        names = {'old_fn': {'0x80024050'}, 'new_fn': {'0x80024050'},
                 'old_callee': {'0x80024100'}, 'new_callee': {'0x80024100'}}
        line_map = lambda path, line: None if line == 779 else line + 1
        line_map.inplace = lambda path, line: line + 1
        head = [dict(finding('src/a.c', 'new_fn', '-Wint-conversion', ['src/a.c:780:81'], 3),
                     messages=msg % 'new_callee')]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report(base, head, [], [], {}, 0, names, line_map), 1)
        head = [dict(finding('src/a.c', 'new_fn', '-Wint-conversion', ['src/a.c:780:81', 'src/a.c:900:5'], 2),
                     messages=msg % 'new_callee')]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.report(base, head, [], [], {}, 0, names, line_map), 1)

    def test_diff_line_map_inplace_follows_a_line_rewritten_where_it_stands(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        git(root, 'init', '-q')
        (root / 'a.c').write_text('l1\nl2\nl3\nl4\n')
        git(root, 'add', '-A'); git(root, 'commit', '-qm', 'base')
        (root / 'a.c').write_text('inc\nl1\nl2\nL3\nl4\n')
        line_map = C.diff_line_map(root, 'HEAD')
        self.assertEqual(line_map('a.c', 2), 3)
        self.assertIsNone(line_map('a.c', 3))
        self.assertEqual(line_map.inplace('a.c', 3), 4)

    def test_two_renames_in_one_file_with_equal_site_counts_are_not_new(self):
        base = [finding('src/a.c', 'old_one', '-Wshadow', ['src/a.c:4:1']),
                finding('src/a.c', 'old_two', '-Wshadow', ['src/a.c:9:1'])]
        head = [finding('src/a.c', 'new_one', '-Wshadow', ['src/a.c:4:1']),
                finding('src/a.c', 'new_two', '-Wshadow', ['src/a.c:9:1'])]
        names = {'old_one': {'0x80024050'}, 'new_one': {'0x80024050'},
                 'old_two': {'0x80024100'}, 'new_two': {'0x80024100'}}
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(C.report(base, head, [], [], {}, 0, names), 0)
        self.assertIn('renamed -Wshadow src/a.c old_one -> new_one', out.getvalue())
        self.assertIn('renamed -Wshadow src/a.c old_two -> new_two', out.getvalue())
        with redirect_stdout(io.StringIO()) as out:                 # without the rows both stay new, hinted
            self.assertEqual(C.report(base, head, [], [], {}, 0, {}), 1)
        self.assertIn('hint: possibly old_one or old_two renamed', out.getvalue())

    def test_recorded_renames_reads_base_rows(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            git(root, 'init', '-q')
            (root / 'config').mkdir()
            (root / 'config/names.tsv').write_text('0x80024050\tfunc_80024050\told_name\tboth images\n')
            git(root, 'add', '-A')
            git(root, 'commit', '-qm', 'base')
            (root / 'config/names.tsv').write_text('0x80024050\tfunc_80024050\tnew_name\tthis image\n')
            self.assertNotIn('old_name', C.recorded_renames(root))
            self.assertEqual(C.recorded_renames(root, 'HEAD')['old_name'], {'0x80024050'})
            self.assertEqual(C.recorded_renames(root, 'HEAD')['new_name'], {'0x80024050'})

    def test_rename_in_renamed_file_is_not_new(self):
        base = [finding('src/old.c', 'old_name', '-Wshadow', ['src/old.c:4:1'])]
        head = [finding('src/new.c', 'new_name', '-Wshadow', ['src/new.c:7:1'])]
        names = {'old_name': {'0x80024050'}, 'new_name': {'0x80024050'}}
        renames = {'src/new.c': 'src/old.c'}
        shifted = lambda path, line: line + 3 if path == 'src/new.c' else None
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(C.report(base, head, [], [], renames, 0, names, shifted), 0)
        self.assertIn('renamed -Wshadow src/new.c old_name -> new_name', out.getvalue())
        with redirect_stdout(io.StringIO()):                        # without the file rename the group is new
            self.assertEqual(C.report(base, head, [], [], {}, 0, names, shifted), 1)

    def test_diff_line_map_follows_a_renamed_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            git(root, 'init', '-q')
            (root / 'src').mkdir()
            (root / 'src/old.c').write_text(''.join(f'line{i}\n' for i in range(1, 11)))
            git(root, 'add', '-A')
            git(root, 'commit', '-qm', 'base')
            git(root, 'mv', 'src/old.c', 'src/new.c')
            text = (root / 'src/new.c').read_text().replace('line2\n', 'a\nb\nc\n')
            (root / 'src/new.c').write_text(text)
            line_map = C.diff_line_map(root, 'HEAD', {'src/new.c': 'src/old.c'})
            self.assertEqual(line_map('src/new.c', 5), 7)
            self.assertIsNone(line_map('src/new.c', 2))

    def census(self, directory, findings, units=(), failures=(), **summary):
        directory.mkdir(parents=True, exist_ok=True)
        fields = ['finding', 'file', 'function', 'warning', 'subsystem', 'count', 'tu_count',
                  'modes', 'phases', 'sites', 'messages']
        rows = [dict(finding='L', subsystem='m', tu_count=1, modes='m32', phases='flow', **f) for f in findings]
        C.lint_build.write_tsv(directory / 'lint_findings.tsv', fields, rows)
        C.lint_build.write_tsv(directory / 'lint_compile_failures.tsv',
                               ['tu', 'mode', 'phase', 'returncode', 'first_error', 'log'],
                               [dict(returncode=1, log='x', **f) for f in failures])
        (directory / 'lint_units.tsv').write_text('tu\trows\n' + ''.join(f'{u}\tr\n' for u in units))
        base = dict(schema_version=1, compiler='gcc x', modes=['m32', 'm64'], phases=['syntax', 'flow'],
                    flags=['-O1'], units=2, limited=False)
        base.update(summary)
        (directory / 'lint_summary.json').write_text(json.dumps(base))

    def run_full(self, base_findings, head_findings, base_summary=None, save=False):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        git(root, 'init', '-q')
        (root / 'f').write_text('x\n')
        git(root, 'add', '-A')
        git(root, 'commit', '-qm', 'base')
        self.census(root / 'basecensus', base_findings, **(base_summary or {}))

        def fake_lint(argv):
            self.census(Path(argv[argv.index('--out') + 1]), head_findings)
            return 0
        args = ['HEAD', '--root', str(root), '--port', str(root), '--full', '--out', str(root / 'out'),
                '--base-census', str(root / 'basecensus')] + (['--save-census', str(root / 'saved')] if save else [])
        with patch.object(C.lint_build, 'units', return_value={}), \
                patch.object(C.lint_build, 'main', side_effect=fake_lint), \
                redirect_stdout(io.StringIO()) as out, redirect_stderr(io.StringIO()) as err:
            code = C.main(args)
        return code, out.getvalue() + err.getvalue(), root

    def test_full_mode(self):
        same = [finding('src/a.c', 'a', '-Wshadow', ['src/a.c:1:1'])]
        more = same + [finding('src/b.c', 'b', '-Wint-conversion', ['src/b.c:2:1'])]
        code, out, root = self.run_full(same, same, save=True)
        self.assertEqual(code, 0, out)
        self.assertTrue((root / 'saved/lint_findings.tsv').is_file())
        code, out, _ = self.run_full(same, more)
        self.assertEqual(code, 1)
        self.assertIn('NEW -Wint-conversion src/b.c b', out)
        untagged = same + [finding('src/c.c', 'c', 'untagged: pointer type mismatch in conditional expression',
                                   ['src/c.c:3:3'])]
        code, out, _ = self.run_full(same, untagged)      # BASE census written before untagged groups
        self.assertEqual(code, 0, out)
        self.assertIn('no untagged groups', out)
        code, out, _ = self.run_full(untagged, untagged + [finding('src/d.c', 'd', untagged[1]['warning'],
                                                                   ['src/d.c:1:1'])], dict(untagged_findings=1))
        self.assertEqual(code, 1, out)         # BASE census that does count untagged groups: new sites fail
        self.assertIn('NEW untagged: pointer type', out)
        self.assertEqual(self.run_full(same, same, dict(limited=True))[0], 2)
        code, out, _ = self.run_full(same, same, dict(flags=['-O2']))
        self.assertEqual(code, 2)
        self.assertIn('flags differs', out)


    def test_full_mode_lints_on_base_the_units_its_census_did_not_cover(self):
        """A census cut before module copies were units: their BASE warnings and failed jobs are not new; a
        changed copy's new site is; a census whose only failed jobs BASE had is still saved."""
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        (root / 'src/m').mkdir(parents=True)
        (root / 'include').mkdir()
        (root / 'include/m.h').write_text('int a(void);\n')
        (root / 'src/a.c').write_text('int a(void) { return 1; }\n')
        (root / 'src/m/copy.c').write_text('int c(void) { return 2; }\n')
        git(root, 'init', '-q')
        git(root, 'add', '-A')
        git(root, 'commit', '-qm', 'base')
        old = [finding('src/a.c', 'a', '-Wshadow', ['src/a.c:1:1'])]
        copy = finding('src/m/copy.c', 'c', '-Wint-conversion', ['src/m/copy.c:1:5'])
        failure = dict(tu='src/m/copy.c', mode='m32', phase='syntax', first_error='e')
        self.census(root / 'basecensus', old, units=['src/a.c'])
        linted = []

        def fake_tree(tree, tus, port, cc='gcc', jobs=2, unlisted=None):
            linted.append(list(tus))
            return [dict(copy, site_messages=None)], [failure]

        def run(head_findings, save):
            def fake_lint(argv):
                self.census(Path(argv[argv.index('--out') + 1]), head_findings, failures=[failure])
                return 1                               # lint_build exits 1 on any failed job
            args = ['HEAD', '--root', str(root), '--port', str(root), '--full', '--out', str(root / 'out'),
                    '--base-census', str(root / 'basecensus'), '--no-decl-check'] + \
                (['--save-census', str(root / 'saved')] if save else [])
            with patch.object(C.lint_build, 'units', return_value={'src/a.c': ['a'], 'src/m/copy.c': ['module:m']}), \
                    patch.object(C.lint_build, 'main', side_effect=fake_lint), \
                    patch.object(C, 'lint_tree', side_effect=fake_tree), \
                    redirect_stdout(io.StringIO()) as out, redirect_stderr(io.StringIO()) as err:
                code = C.main(args)
            return code, out.getvalue() + err.getvalue()
        code, out = run(old + [copy], save=True)
        self.assertEqual(code, 0, out)
        self.assertEqual(linted, [['src/m/copy.c']])
        self.assertIn('did not lint 1 TU(s) registered here', out)
        self.assertTrue((root / 'saved/lint_findings.tsv').is_file())
        code, out = run(old + [finding('src/m/copy.c', 'c', '-Wint-conversion', ['src/m/copy.c:1:5', 'src/m/copy.c:2:5'])],
                        save=False)
        self.assertEqual(code, 1, out)
        self.assertIn('NEW -Wint-conversion src/m/copy.c c: sites 1 -> 2', out)

    def test_merge_findings_unites_sites(self):
        a = dict(finding('h.h', '<global>', 'w', ['h.h:1:1']), site_messages='{"h.h:1:1":["m"]}')
        b = dict(finding('h.h', '<global>', 'w', ['h.h:2:1']), site_messages='{"h.h:2:1":["n"]}')
        merged = C.merge_findings([a], [b, finding('x.c', 'x', 'w', ['x.c:1:1'])])
        self.assertEqual([m['sites'] for m in merged], ['h.h:1:1;h.h:2:1', 'x.c:1:1'])
        self.assertEqual(json.loads(merged[0]['site_messages']), {'h.h:1:1': ['m'], 'h.h:2:1': ['n']})
        self.assertEqual(merged[0]['count'], 2)


@unittest.skipUnless(gcc_multilib(), 'needs gcc with -m32 and -m64')
class EndToEndTest(unittest.TestCase):
    """An untouched caller of a retyped prototype: the ACCURACY 131 B1 shape."""

    def test_untouched_caller_gets_new_incompatible_pointer(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root, port = Path(tmp.name) / 'game', Path(tmp.name) / 'port'
        for d in ('src/slus', 'include/slus', 'ledger', 'out'):
            (root / d).mkdir(parents=True)
        for d in ('tools', 'include'):
            (port / d).mkdir(parents=True)
        (port / 'tools/build.py').write_text('CFLAGS = ["-O1", "-I" + str(GEN / "include")]\n')
        (root / 'include/slus/b.h').write_text('struct Actor { int x; };\nvoid take(void *motion);\n')
        (root / 'src/slus/a.c').write_text('#include "slus/b.h"\nvoid take(void *motion) { (void)motion; }\n')
        (root / 'src/slus/caller.c').write_text('#include "slus/b.h"\nvoid g(struct Actor *a) { take(a); }\n')
        rows = [dict(id='slus/a', container='slus', c_path='a.c'),
                dict(id='slus/caller', container='slus', c_path='caller.c')]
        (root / 'ledger/rows.jsonl').write_text(''.join(json.dumps(r) + '\n' for r in rows))
        (root / '.gitignore').write_text('out/\n')
        git(root, 'init', '-q')
        git(root, 'add', '-A')
        git(root, 'commit', '-qm', 'base')
        (root / 'include/slus/b.h').write_text('struct Actor { int x; };\nstruct View;\nvoid take(struct View *motion);\n')
        (root / 'src/slus/a.c').write_text('#include "slus/b.h"\nvoid take(struct View *motion) { (void)motion; }\n')
        with redirect_stdout(io.StringIO()) as out:
            code = C.main(['HEAD', '--root', str(root), '--port', str(port), '--out', str(root / 'out')])
        self.assertEqual(code, 1, out.getvalue())
        self.assertIn('NEW -Wincompatible-pointer-types src/slus/caller.c g', out.getvalue())
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.main(['HEAD', '--root', str(root), '--port', str(port),
                                     '--out', str(root / 'out'), '--plan']), 0)

    def module_tree(self):
        """A registered row, an overlay module copy that no row names, and a source nothing compiles."""
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        root, port = Path(tmp.name) / 'game', Path(tmp.name) / 'port'
        for d in ('src/town/system', 'include', 'ledger', 'config/overlays', 'out'):
            (root / d).mkdir(parents=True)
        for d in ('tools', 'include'):
            (port / d).mkdir(parents=True)
        (port / 'tools/build.py').write_text('CFLAGS = ["-O1", "-I" + str(GEN / "include")]\n')
        (root / 'src/town/a.c').write_text('int a(void) { return 1; }\n')
        (root / 'src/town/system/copy.c').write_text('int copy(int *p) { return *p; }\n')
        (root / 'src/town/loose.c').write_text('int loose(void) { return 2; }\n')
        (root / 'include/town.h').write_text('int a(void);\n')
        (root / 'ledger/rows.jsonl').write_text(json.dumps(dict(id='town/a', container='town', c_path='a.c')) + '\n')
        (root / 'config/overlays/modules.json').write_text(json.dumps(dict(schema=1, modules=[dict(
            key='town_copy', container='town', source='src/town/system/copy.c',
            members=[dict(id='town/a', source='src/town/a.c')])])))
        (root / '.gitignore').write_text('out/\n')
        git(root, 'init', '-q')
        git(root, 'add', '-A')
        git(root, 'commit', '-qm', 'base')
        return root, port

    def test_partition_owner_uses_its_revisions_rendered_parent(self):
        root, port = self.module_tree()
        owner = 'src/slus/view.c'
        parent = 'src/slus/collector.c'
        (root / 'src/slus').mkdir()
        (root / owner).write_text('#define ARG int\n#include "../build/partition_sources/collector__view.c"\n')
        good = '#define ARG int *\nint *moved(ARG value) { return 0; }\nint kept(void) { return 2; }\n'
        (root / parent).write_text(good)
        with (root / 'ledger/rows.jsonl').open('a') as rows:
            rows.write(json.dumps(dict(id='slus/collector', container='slus', c_path='collector.c')) + '\n')
        module = dict(name='view', source='src/view.c', partition_only=True, members=[])
        (root / 'config/slus_modules.json').write_text(json.dumps(dict(version=1, modules=[module])))
        ids = ['func_' + digit * 8 for digit in '12']
        (root / 'config/names.tsv').write_text(f'x\t{ids[0]}\tmoved\nx\t{ids[1]}\tkept\n')
        spec = dict(id='slus/collector', source='src/collector.c', raw_sha256='0' * 64,
                    recipe=dict(ccver='test', ccflags='', asflags=''), functions=ids,
                    parts=[dict(module='view', functions=ids[:1])])
        (root / 'config/slus_partitions.json').write_text(json.dumps(dict(version=1, parents=[spec])))
        git(root, 'add', 'src', 'config', 'ledger')
        git(root, 'commit', '-qm', 'Add 1 partition owner')
        self.assertEqual(C.lint_build.units(root)[owner], ['partition:view'])
        (root / parent).write_text(good.replace('return 0;', 'return value;'))
        with redirect_stdout(io.StringIO()) as out:
            code = C.main(['HEAD', '--root', str(root), '--port', str(port), '--out', str(root / 'out')])
        self.assertEqual(code, 1, out.getvalue())
        self.assertIn('NEW -Wint-conversion src/slus/collector.c moved', out.getvalue())
        result = json.loads((root / 'out/closure_result.json').read_text())
        self.assertIn(owner, result['plan']['closure'])
        self.assertEqual(result['base_failures'], [])
        self.assertEqual(result['head_failures'], [])
        with redirect_stdout(io.StringIO()):
            self.assertEqual(C.lint_build.main(['--root', str(root), '--port', str(port),
                                                 '--only', owner, '--out', str(root / 'out')]), 0)
        findings = (root / 'out/lint_findings.tsv').read_text()
        self.assertIn('src/slus/collector.c:2:', findings)
        self.assertFalse((root / 'src/build').exists())

    def test_a_module_written_out_in_its_own_file_is_an_ordinary_source(self):
        root, port = self.module_tree()
        (root / 'src/slus').mkdir()
        owner = 'src/slus/view.c'
        (root / owner).write_text('int moved(void) { return 0; }\n')
        (root / 'src/slus/collector.c').write_text('int kept(void) { return 2; }\n')
        with (root / 'ledger/rows.jsonl').open('a') as rows:
            rows.write(json.dumps(dict(id='slus/collector', container='slus', c_path='collector.c')) + '\n')
        (root / 'config/slus_modules.json').write_text(json.dumps(dict(version=1, modules=[
            dict(name='view', source='src/view.c', partition_only=True, members=[])])))
        ids = ['func_' + digit * 8 for digit in '12']
        (root / 'config/names.tsv').write_text(f'x\t{ids[0]}\tmoved\nx\t{ids[1]}\tkept\n')
        spec = dict(id='slus/collector', source='src/collector.c', raw_sha256='0' * 64,
                    recipe=dict(ccver='test', ccflags='', asflags=''), functions=ids,
                    parts=[dict(module='view', functions=ids[:1], source='module')])
        (root / 'config/slus_partitions.json').write_text(json.dumps(dict(version=1, parents=[spec])))
        git(root, 'add', 'src', 'config', 'ledger')
        git(root, 'commit', '-qm', 'Add 1 module with its own text')
        self.assertEqual(C.lint_build.units(root)[owner], ['module:view'])
        self.assertEqual(list(C.lint_build.partition_consumers(root, {'src/slus/collector.c'})), [])
        (root / owner).write_text('int *moved(int value) { return value; }\n')
        with redirect_stdout(io.StringIO()) as out:
            code = C.main(['HEAD', '--root', str(root), '--port', str(port), '--out', str(root / 'out')])
        self.assertEqual(code, 1, out.getvalue())
        self.assertIn('NEW -Wint-conversion ' + owner + ' moved', out.getvalue())

    def test_owner_with_members_and_a_partition_is_linted(self):
        root, port = self.module_tree()
        (root / 'src/slus').mkdir()
        owner, plain = 'src/slus/view_owned.c', 'src/slus/table_owned.c'
        (root / owner).write_text('int state = 0;\n#include "member.c"\n'
                                  '#include "../build/partition_sources/collector__view.c"\n')
        (root / plain).write_text('int table = 0;\n#include "member.c"\n')
        (root / 'src/slus/member.c').write_text('int member(void) { return 1; }\n')
        (root / 'src/slus/collector.c').write_text('int moved(void) { return 0; }\nint kept(void) { return 2; }\n')
        with (root / 'ledger/rows.jsonl').open('a') as rows:
            for name in ('collector', 'member'):
                rows.write(json.dumps(dict(id='slus/' + name, container='slus', c_path=name + '.c')) + '\n')
        members = [dict(id='slus/member', source='src/member.c')]
        (root / 'config/slus_modules.json').write_text(json.dumps(dict(version=1, modules=[
            dict(name='view', source='src/view_owned.c', members=members),
            dict(name='table', source='src/table_owned.c', members=members),
            dict(name='absent', source='src/absent_owned.c', members=members)])))
        ids = ['func_' + digit * 8 for digit in '12']
        (root / 'config/names.tsv').write_text(f'x\t{ids[0]}\tmoved\nx\t{ids[1]}\tkept\n')
        spec = dict(id='slus/collector', source='src/collector.c', raw_sha256='0' * 64,
                    recipe=dict(ccver='test', ccflags='', asflags=''), functions=ids,
                    parts=[dict(module='view', functions=ids[:1])])
        (root / 'config/slus_partitions.json').write_text(json.dumps(dict(version=1, parents=[spec])))
        git(root, 'add', 'src', 'config', 'ledger')
        git(root, 'commit', '-qm', 'Add 1 owner with members')
        units = C.lint_build.units(root)
        self.assertEqual((units[owner], units[plain]), (['partition:view'], ['module:table']))
        self.assertNotIn('src/slus/absent_owned.c', units)
        for path in (owner, plain):
            text = (root / path).read_text()
            (root / path).write_text(text.replace('= 0;', '= 0;\nint *bad = 5;', 1))
        with redirect_stdout(io.StringIO()) as out:
            code = C.main(['HEAD', '--root', str(root), '--port', str(port), '--out', str(root / 'out')])
        self.assertEqual(code, 1, out.getvalue())
        for path in (owner, plain):
            self.assertIn('NEW -Wint-conversion ' + path, out.getvalue())
        self.assertNotIn('no registered TU compiles', out.getvalue())
        self.assertNotIn('COMPILE FAILURE', out.getvalue())

    def test_changed_module_copy_is_linted(self):
        root, port = self.module_tree()
        (root / 'src/town/system/copy.c').write_text('int copy(int *p) { int *q = 5; return *p + *q; }\n')
        with redirect_stdout(io.StringIO()) as out:
            code = C.main(['HEAD', '--root', str(root), '--port', str(port), '--out', str(root / 'out')])
        self.assertEqual(code, 1, out.getvalue())
        self.assertIn('NEW -Wint-conversion src/town/system/copy.c copy', out.getvalue())

    def test_changed_source_that_nothing_compiles_is_an_error(self):
        root, port = self.module_tree()
        (root / 'src/town/loose.c').write_text('int loose(void) { return 3; }\n')
        for extra in ([], ['--plan']):
            with redirect_stdout(io.StringIO()) as out:
                code = C.main(['HEAD', '--root', str(root), '--port', str(port), '--out', str(root / 'out')] + extra)
            self.assertEqual(code, 1, out.getvalue())
            self.assertIn('ERROR: src/town/loose.c: changed source that no registered TU compiles', out.getvalue())


if __name__ == '__main__':
    unittest.main()
