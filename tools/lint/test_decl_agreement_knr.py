"""decl_agreement: K&R (identifier-list) definitions are definitions.

    python3 -m unittest tools.lint.test_decl_agreement_knr
"""
from pathlib import Path
import io
import sys
import tempfile
import unittest
from contextlib import redirect_stdout

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import decl_agreement as D  # noqa: E402
from test_decl_agreement import ALIASES, git  # noqa: E402

LONG = ('s32 start_voice(channel, bank, program, tone, note, fine, left, right)\n'
        '    s16 channel;\n    s16 bank;\n    s16 program;\n    s16 tone;\n    s16 note;\n    s16 fine;\n'
        '    u16 left;\n    u16 right;\n{\n    return 0;\n}\n')


def one(text, name, aliases=ALIASES):
    found = [e for e in D.declarations(text, {name}, aliases) if e[2] == 'def']
    assert len(found) == 1, found
    return found[0]


class ParseTests(unittest.TestCase):
    def test_declared_and_promoted_formals_in_identifier_order(self):
        e = one('s32 f(x, y, height, flags)\nu16 x, y; s16 height; u32 flags;\n{ return 0; }\n', 'f')
        self.assertIsInstance(e, D.KnrEntry)
        self.assertEqual((e[0], e[1], e[2], e[3], e[5]), ('f', 1, 'def', 'int', False))
        self.assertEqual(e.declared, ('unsigned short', 'unsigned short', 'short', 'unsigned'))
        self.assertEqual(e[4], ['int', 'int', 'int', 'unsigned'])     # u16 promotes to int, not unsigned
        self.assertEqual(e.narrowed, [1, 2, 3])

    def test_declaration_order_differs_from_identifier_order(self):
        e = one('void g(a, b, c)\ns8 *c; s32 a; u8 b;\n{ }\n', 'g')
        self.assertEqual(e.declared, ('int', 'unsigned char', 'signed char*'))
        self.assertEqual(e[4], ['int', 'int', 'signed char*'])

    def test_mixed_pointer_levels_arrays_and_records_by_value(self):
        e = one('s16 h(facing, ox, tiles, v, w)\nu16 *facing; s32 ox; s8 tiles[]; SVECTOR v, w;\n{ return 0; }\n', 'h')
        self.assertEqual(e.declared, ('unsigned short*', 'int', 'signed char*', 'SVECTOR', 'SVECTOR'))
        self.assertEqual(e[4], list(e.declared))                       # nothing to promote
        self.assertEqual(e.narrowed, [])
        self.assertEqual(D.show_signature(e), 'short h(unsigned short*, int, signed char*, SVECTOR, SVECTOR)')

    def test_undeclared_identifier_is_int_and_float_is_double(self):
        e = one('void k(a, b)\nfloat b;\n{ }\n', 'k')
        self.assertEqual(e.declared, ('int', 'float'))
        self.assertEqual(e[4], ['int', 'double'])

    def test_declaration_list_longer_than_the_tail_window(self):
        e = one(LONG, 'start_voice')
        self.assertEqual(len(e[4]), 8)
        self.assertEqual(e[4], ['int'] * 8)
        self.assertEqual(e.narrowed, list(range(1, 9)))
        self.assertIn('[K&R: short, short, short, short, short, short, unsigned short, unsigned short]',
                      D.show_signature(e))

    def test_typedef_aliases_expand_before_promotion(self):
        aliases = dict(ALIASES, Half='short', Angle='unsigned short')
        e = one('void m(a, b)\nHalf a; Angle b;\n{ }\n', 'm', aliases)
        self.assertEqual(e[4], ['int', 'int'])
        # without any alias table the fixed names still promote (declaration_shapes scans with {})
        self.assertEqual(one('void m(a)\ns16 a;\n{ }\n', 'm', {})[4], ['int'])

    def test_function_pointer_formal(self):
        e = one('void n(cb, x)\nvoid (*cb)(s32);\ns16 x;\n{ }\n', 'n')
        self.assertEqual(e.declared[1], 'short')
        self.assertIn('(*)(', e.declared[0])

    def test_not_a_k_and_r_definition(self):
        # a declared name the identifier list lacks, a name declared twice, an initializer: not parsed
        for text in ('void p(a)\ns16 b;\n{ }\n', 'void p(a)\ns16 a; s16 a;\n{ }\n', 'void p(a)\ns16 a = 1;\n{ }\n'):
            self.assertEqual(D.declarations(text, {'p'}, ALIASES), [], text)
        # a call followed by a statement inside a body is not a definition
        self.assertEqual(D.declarations('void q(void) {\n    p(a, b);\n    x = 1;\n}\n', {'p'}, ALIASES), [])
        # prototyped definitions and declarations are unchanged
        found = D.declarations('s32 p(s16 a);\ns32 p(s16 a) { return a; }\n', {'p'}, ALIASES)
        self.assertEqual([type(e) for e in found], [tuple, tuple])
        self.assertEqual([e[4] for e in found], [['short'], ['short']])

    def test_static_k_and_r_definition(self):
        e = one('static s32 r(a)\ns16 a;\n{ return a; }\n', 'r')
        self.assertTrue(e[5])

    def test_shapes_see_a_change_inside_the_declaration_list(self):
        before = D.declaration_shapes('s32 f(a)\ns16 a;\n{ return a; }\n')
        after = D.declaration_shapes('s32 f(a)\nu16 a;\n{ return a; }\n')
        self.assertNotEqual(before, after)
        self.assertEqual(D.declaration_shapes('s32 f(a)\ns16 a;\n{ return a; }\n'), before)


class KindTests(unittest.TestCase):
    DEF = 's32 f(a, b)\ns16 a; s32 b;\n{ return a; }\n'

    def kinds(self, prototype):
        ref = one(self.DEF, 'f')
        decl = D.declarations(prototype, {'f'}, ALIASES)[0]
        return D.site_kinds(decl, ref), D.agrees(decl, ref)

    def test_promoted_prototype_agrees_in_convention_only(self):
        self.assertEqual(self.kinds('s32 f(s32, s32);'), ({'knr_promotion'}, True))

    def test_narrow_prototype_agrees_by_the_gnu_override(self):
        self.assertEqual(self.kinds('s32 f(s16, s32);'), (frozenset(), True))
        self.assertEqual(self.kinds('s32 f(u16, s32);'), ({'parameter 1'}, False))   # neither declared nor promoted
        self.assertEqual(self.kinds('s32 f(s8, s32);'), ({'parameter 1'}, False))

    def test_other_disagreements_keep_their_kinds(self):
        self.assertEqual(self.kinds('void f(s32, s32);'), ({'return', 'knr_promotion'}, False))
        self.assertEqual(self.kinds('s32 f(s32);'), ({'count'}, False))
        self.assertEqual(self.kinds('s32 f();'), ({'unprototyped'}, True))

    def test_unnarrowed_k_and_r_definition_is_type_equal(self):
        ref = one('void g(p, n)\nu8 *p; s32 n;\n{ }\n', 'g')
        decl = D.declarations('void g(u8 *, s32);', {'g'}, ALIASES)[0]
        self.assertEqual(D.site_kinds(decl, ref), frozenset())
        self.assertEqual(D.show_signature(decl), D.show_signature(ref))


class TreeTests(unittest.TestCase):
    """the landing 231 shape: a prototyped s16 definition turned K&R behind an s32 header prototype"""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / 'src/m').mkdir(parents=True)
        (self.root / 'include/m').mkdir(parents=True)
        files = {
            'include/m/api.h': 'void spark(void *, s32 x);\n',
            'src/m/def.c': '#include "m/api.h"\nvoid spark(void *o, s32 x) { }\n',
            'src/m/use.c': '#include "m/api.h"\nvoid use(void) { spark(0, 1); }\n',
        }
        for path, text in files.items():
            (self.root / path).write_text(text)
        git(self.root, 'init', '-q')
        git(self.root, 'add', '-A')
        git(self.root, 'commit', '-qm', 'base')
        self.base = git(self.root, 'rev-parse', 'HEAD')
        self.base_tree = D.C.materialize(self.root, self.base, self.root / 'out/base')

    def write(self, path, text):
        (self.root / path).write_text(text)

    def test_k_and_r_definition_is_the_reference(self):
        self.write('src/m/def.c', '#include "m/api.h"\nvoid spark(o, x)\nvoid *o; s16 x;\n{ }\n')
        problems, _, sites = D.scan_sites(self.root, {'spark'})
        self.assertEqual(problems, [])
        header = sites[('include/m/api.h', 'spark')][0]
        self.assertEqual(header['kinds'], {'knr_promotion'})
        self.assertEqual(header['expected_at'], 'src/m/def.c:2')
        self.assertIn('[K&R: void*, short]', header['expected'])

    def test_change_to_k_and_r_is_reported_and_fails_only_with_fail_knr(self):
        self.write('src/m/def.c', '#include "m/api.h"\nvoid spark(o, x)\nvoid *o; s16 x;\n{ }\n')
        self.assertIn('spark', D.changed_function_names(self.root, self.base, None))
        with redirect_stdout(io.StringIO()) as out:
            code = D.check_change(self.root, self.base, self.root, {'spark'}, base_tree=self.base_tree, data=False)
        self.assertEqual(code, 0)
        self.assertIn('K&R PROMOTION include/m/api.h:1', out.getvalue())
        self.assertIn('knr_promotion 1 new (report-only; 0 already on BASE, not failing)', out.getvalue())
        with redirect_stdout(io.StringIO()):
            self.assertEqual(D.check_change(self.root, self.base, self.root, {'spark'}, base_tree=self.base_tree,
                                            data=False, fail_knr=True), 1)
            self.assertEqual(D.main([self.base, '--root', str(self.root), '--no-data', '--fail-knr']), 1)
            self.assertEqual(D.main([self.base, '--root', str(self.root), '--no-data', '--fail-new']), 0)

    def test_narrow_header_against_k_and_r_agrees_other_types_fail(self):
        self.write('src/m/def.c', '#include "m/api.h"\nvoid spark(o, x)\nvoid *o; s16 x;\n{ }\n')
        self.write('include/m/api.h', 'void spark(void *, s16 x);\n')
        with redirect_stdout(io.StringIO()) as out:
            code = D.check_change(self.root, self.base, self.root, {'spark'}, base_tree=self.base_tree, data=False)
        self.assertEqual(code, 0, out.getvalue())
        self.assertIn('knr_promotion 0 new', out.getvalue())
        self.write('include/m/api.h', 'void spark(void *, u8 x);\n')
        with redirect_stdout(io.StringIO()) as out:
            code = D.check_change(self.root, self.base, self.root, {'spark'}, base_tree=self.base_tree, data=False)
        self.assertEqual(code, 1)
        self.assertIn('STALE DECLARATION include/m/api.h:1', out.getvalue())
        self.assertIn('[kinds: parameter 2]', out.getvalue())

    def test_existing_k_and_r_promotion_is_not_new(self):
        self.write('src/m/def.c', '#include "m/api.h"\nvoid spark(o, x)\nvoid *o; s16 x;\n{ }\n')
        git(self.root, 'commit', '-qam', 'knr')
        later = D.C.materialize(self.root, 'HEAD', self.root / 'out/later')
        self.write('src/m/use.c', '#include "m/api.h"\nvoid use(void) { spark(0, 2); }\n')
        knr = []
        D.split_change(later, self.root, {'spark'}, knr=knr)
        self.assertEqual((len(knr[0]), len(knr[1])), (0, 1))

    def test_narrowing_another_formal_at_an_existing_site_is_new(self):
        self.write('include/m/api.h', 'void spark(void *, s32 x, s32 y);\n')
        self.write('src/m/def.c', '#include "m/api.h"\nvoid spark(o, x, y)\nvoid *o; s16 x; s32 y;\n{ }\n')
        self.write('src/m/use.c', '#include "m/api.h"\nvoid use(void) { spark(0, 1, 2); }\n')
        git(self.root, 'commit', '-qam', 'knr')
        later = D.C.materialize(self.root, 'HEAD', self.root / 'out/later')
        for formals, new in (('void *o; s16 x; s16 y;', 1), ('void *o; s8 x; s32 y;', 1), ('void *o; s16 x; s32 y;', 0)):
            self.write('src/m/def.c', '#include "m/api.h"\nvoid spark(o, x, y)\n' + formals + '\n{ }\n')
            knr = []
            D.split_change(later, self.root, {'spark'}, knr=knr)
            self.assertEqual((len(knr[0]), len(knr[1])), (new, 1 - new), formals)

    def test_static_proof_refuses_a_narrowed_k_and_r_definition(self):
        sys.path.insert(0, str(HERE.parents[0] / 'typing'))
        import sig_solver
        proof, why = sig_solver.static_unified_proof(self.root, 'spark')
        self.assertIsNotNone(proof, why)                  # prototyped: one definition, the header equals it
        self.write('src/m/def.c', '#include "m/api.h"\nvoid spark(o, x)\nvoid *o; s16 x;\n{ }\n')
        proof, why = sig_solver.static_unified_proof(self.root, 'spark')
        self.assertIsNone(proof)
        self.assertIn('K&R definition', why)
        self.write('include/m/api.h', 'void spark(void *, s16 x);\n')     # the GNU override spelling: still no proof
        proof, why = sig_solver.static_unified_proof(self.root, 'spark')
        self.assertIsNone(proof)
        self.assertIn('narrower than their promotion (positions 2)', why)
        self.write('include/m/api.h', 'void spark(void *, s32 x);\n')
        # an un-narrowed K&R definition is type-equal to the header: the proof stands
        self.write('src/m/def.c', '#include "m/api.h"\nvoid spark(o, x)\nvoid *o; s32 x;\n{ }\n')
        proof, why = sig_solver.static_unified_proof(self.root, 'spark')
        self.assertIsNotNone(proof, why)

    def test_knr_census(self):
        self.write('src/m/def.c', '#include "m/api.h"\nvoid spark(o, x)\nvoid *o; s16 x;\n{ }\n')
        defs, sites = D.knr_census(self.root)
        self.assertEqual([(f, e[0], e.narrowed) for f, e in defs], [('src/m/def.c', 'spark', [2])])
        self.assertEqual([(s['file'], s['kinds']) for s in sites], [('include/m/api.h', {'knr_promotion'})])


if __name__ == '__main__':
    unittest.main()
