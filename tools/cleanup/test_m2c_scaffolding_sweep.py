import contextlib
import io
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import m2c_scaffolding_sweep as sweep


COMMON = '#ifndef COMMON_H\n#define COMMON_H\n\n#endif\n'
COMPAT = '#ifndef M2C_COMPAT_H\n#define M2C_COMPAT_H\n#ifndef NULL\n#define NULL 0\n#endif\n#endif\n'
NULL_COPY = '#ifndef NULL\n#define NULL 0\n#endif\n'
COMMON_INCLUDE = '#include "common.h"\n'
COMPAT_INCLUDE = '#include "m2c_compat.h"\n'


class SweepTests(unittest.TestCase):
    def plan(self, files, exclusions=None):
        tree = {sweep.COMMON: COMMON, sweep.COMPAT: COMPAT, **files}
        changes, actions = sweep.plan({p: sweep.Source(t) for p, t in tree.items()}, exclusions or {})
        return tree | changes, {(a.file, a.action): a for a in actions}

    def test_class_a_ignores_comments_strings_and_character_constants(self):
        path = 'src/clean.c'
        code = '/* M2C_UNK f32 NULL */\nchar *msg = "M2C_UNK //";\nint ch = \'"\';\n'
        includes = '# include <m2c_compat.h>\n# include "m2c_compat.h"\n'
        tree, actions = self.plan({path: includes + code})
        self.assertEqual(tree[path], code)
        self.assertEqual(actions[path, 'remove-compat-A'].count, 2)

    def test_class_b_and_local_null_copies_use_common_home(self):
        path, header = 'src/user.c', 'include/owner.h'
        tree, actions = self.plan({
            path: '#include "owner.h"\n' + COMPAT_INCLUDE + NULL_COPY + 'void *p = NULL;\n',
            header: COMMON_INCLUDE + NULL_COPY,
        })
        self.assertEqual(tree[path], '#include "owner.h"\nvoid *p = NULL;\n')
        self.assertEqual(tree[header], COMMON_INCLUDE)
        self.assertEqual(tree[sweep.COMMON].count(NULL_COPY), 1)
        self.assertNotIn('define NULL', tree[sweep.COMPAT])
        self.assertIn((path, 'remove-compat-B'), actions)
        self.assertIn((path, 'remove-null-copy'), actions)

    def test_null_without_common_and_nonstandard_definition_are_kept(self):
        isolated, custom = 'src/isolated.c', 'src/custom.c'
        tree, actions = self.plan({
            isolated: COMPAT_INCLUDE + NULL_COPY + 'void *p = NULL;\n',
            custom: COMMON_INCLUDE + '#define NULL (void *)0\n',
        })
        self.assertEqual(tree[isolated], COMPAT_INCLUDE + NULL_COPY + 'void *p = NULL;\n')
        self.assertIn((isolated, 'keep-null'), actions)
        self.assertIn((isolated, 'keep-compat'), actions)
        self.assertIn('#define NULL (void *)0', tree[custom])

    def test_unguarded_copies_are_removed_without_unwrapping_other_code(self):
        path = 'src/user.c'
        raw = COMMON_INCLUDE + '#define NULL 0\n#ifndef NULL\n#define NULL 0\nint decl;\n#endif\n'
        tree, actions = self.plan({path: raw})
        self.assertEqual(tree[path], COMMON_INCLUDE + '#ifndef NULL\nint decl;\n#endif\n')
        self.assertEqual(actions[path, 'remove-null-copy'].count, 2)

    def test_live_shims_and_transitive_provider_are_kept(self):
        user, header = 'src/user.c', 'include/provider.h'
        tree, actions = self.plan({
            user: '#include "provider.h"\nM2C_UNK entity;\n',
            header: COMPAT_INCLUDE,
            'src/basic.c': COMPAT_INCLUDE + 'f32 value;\n',
            'src/helper.c': COMPAT_INCLUDE + 'int value = BSWAP32(1);\n',
            'src/conditional.c': '#if 0\n' + COMPAT_INCLUDE + 'M2C_UNK value;\n#endif\n'
        })
        self.assertEqual(tree[header], COMPAT_INCLUDE)
        self.assertEqual(actions[header, 'keep-compat'].reason, 'provides compat symbols to src/user.c')
        for path in ('src/basic.c', 'src/helper.c', 'src/conditional.c'):
            self.assertIn((path, 'keep-compat'), actions)

    def test_spiral_gets_direct_include_only_while_placeholder_needs_it(self):
        path, header = sweep.SPIRAL, 'include/provider.h'
        via_header = '#include "provider.h"\n'
        tree, actions = self.plan({path: via_header + 'M2C_UNK entity;\n', header: COMPAT_INCLUDE})
        self.assertIn(COMPAT_INCLUDE, tree[path])
        self.assertEqual(tree[header], '')
        self.assertIn((path, 'add-compat'), actions)
        tree, actions = self.plan({path: via_header + COMPAT_INCLUDE + 'int entity;\n', header: ''})
        self.assertNotIn(COMPAT_INCLUDE, tree[path])
        self.assertIn((path, 'remove-compat-A'), actions)

    def test_dead_macro_families_and_continuation(self):
        path = 'src/macros.c'
        code = '#define M2C_LIVE(v) (v)\n#if defined(M2C_LIVE)\nint x = M2C_LIVE(1);\n#endif\n'
        dead = '#define MULT_HI(x, y) 0\n#define ARM_RRX(x, y) 0\n#define M2C_DEAD(x) \\\n   ((void)(x))\n'
        tree, actions = self.plan({path: code + dead})
        self.assertEqual(tree[path], code)
        self.assertEqual(actions[path, 'remove-dead-define'].count, 3)

    def test_macro_dependencies_are_settled_in_one_run(self):
        path = 'src/macros.c'
        live = '#define M2C_FORWARD(x) M2C_LIVE(x)\n#define M2C_LIVE(x) (x)\nint x = M2C_FORWARD(1);\n'
        dead = '#define M2C_DEAD_A M2C_DEAD_B\n#define M2C_DEAD_B M2C_DEAD_A\n'
        tree, actions = self.plan({path: live + dead})
        self.assertEqual(tree[path], live)
        self.assertEqual(actions[path, 'remove-dead-define'].count, 2)
        self.assertEqual(self.plan(tree)[0], tree)

    def test_extern_removal_keeps_tokens_literals_and_provenance(self):
        path = 'src/marks.c'
        raw = (
            'extern int x;  /* extern */\nint/* extern */y;\n'
            'char *s = "/* extern */";\n// /* extern */\n'
            '/* arg0 in func_example */\n/* extern declaration notes */\n'
        )
        tree, actions = self.plan({path: raw})
        self.assertEqual(tree[path], raw.replace('  /* extern */\nint/* extern */', '\nint '))
        self.assertEqual(actions[path, 'remove-extern-comment'].count, 2)

    def test_commented_out_include_and_null_guard_are_ignored(self):
        path = 'src/comments.c'
        raw = '/*\n' + COMPAT_INCLUDE + NULL_COPY + '*/\n'
        tree, actions = self.plan({path: raw})
        self.assertEqual(tree[path], raw)
        self.assertFalse(any(file == path for file, _ in actions))

    def test_include_removal_keeps_trailing_comment(self):
        path = 'src/crlf.c'
        tree, _ = self.plan({path: '#include "m2c_compat.h" /* provenance */\r\nint x;\r\n'})
        self.assertEqual(tree[path].strip(), '/* provenance */\r\nint x;')

    def test_cli_dry_run_matches_write_and_second_write_is_noop(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            files = {sweep.COMMON: COMMON, sweep.COMPAT: COMPAT, 'src/user.c': COMPAT_INCLUDE,
                     'src/excluded.c': COMPAT_INCLUDE}
            for path, contents in files.items():
                (root / path).parent.mkdir(parents=True, exist_ok=True)
                (root / path).write_text(contents)
            exclude = root / 'exclude.tsv'
            exclude.write_text('file\treason\nsrc/excluded.c\tdiffering TU\n')

            def invoke(mode):
                argv = ['sweep', '--root', str(root), '--exclude-file', str(exclude), mode]
                with patch.object(sys, 'argv', argv), contextlib.redirect_stdout(io.StringIO()) as out:
                    sweep.main()
                return out.getvalue()

            dry = invoke('--dry-run')
            self.assertEqual((root / 'src/user.c').read_text(), COMPAT_INCLUDE)
            self.assertEqual(dry, invoke('--write'))
            self.assertIn('src/excluded.c\tkeep-file\t1\tdiffering TU', dry)
            self.assertEqual((root / 'src/excluded.c').read_text(), COMPAT_INCLUDE)
            before = {p: (root / p).stat().st_mtime_ns for p in files}
            self.assertNotRegex(invoke('--write'), r'\t(?:remove|add)-')
            self.assertEqual(before, {p: (root / p).stat().st_mtime_ns for p in files})


if __name__ == '__main__':
    unittest.main()
