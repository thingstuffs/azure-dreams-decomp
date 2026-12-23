"""Unit tests for the signature-consensus solver: ABI extractor, probe text variants, consensus, writer.

    python3 -m unittest tools/typing/test_sig_solver.py
"""
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent), str(HERE.parent / 'headers')]
import abi_facts as A  # noqa: E402
import sig_consensus as K  # noqa: E402
import sig_probe as S  # noqa: E402
import sig_solver as V  # noqa: E402
import sig_txn as T  # noqa: E402

REG = {n: i for i, n in enumerate(A.GPR_NAMES)}


# --- a tiny MIPS I encoder for test code
def r(funct, rd=0, rs=0, rt=0, sa=0):
    return (rs << 21) | (rt << 16) | (rd << 11) | (sa << 6) | funct


def i_(op, rt, rs, imm):
    return (op << 26) | (rs << 21) | (rt << 16) | (imm & 0xffff)


def addu(d, s, t):
    return r(0x21, REG[d], REG[s], REG[t])


def move(d, s):
    return addu(d, s, 'zero')


def sll(d, t, sa):
    return r(0x00, REG[d], 0, REG[t], sa)


def sra(d, t, sa):
    return r(0x03, REG[d], 0, REG[t], sa)


def andi(t, s, imm):
    return i_(0x0c, REG[t], REG[s], imm)


def addiu(t, s, imm):
    return i_(0x09, REG[t], REG[s], imm)


def lw(t, off, base):
    return i_(0x23, REG[t], REG[base], off)


def lhu(t, off, base):
    return i_(0x25, REG[t], REG[base], off)


def sw(t, off, base):
    return i_(0x2b, REG[t], REG[base], off)


def sb(t, off, base):
    return i_(0x28, REG[t], REG[base], off)


def jal(target=0):
    return (0x03 << 26) | (target >> 2)


def jr(s):
    return r(0x08, 0, REG[s])


NOP = 0


def code(*words):
    return b''.join(struct.pack('<I', w) for w in words)


@unittest.skipUnless(importlib.util.find_spec('capstone'), 'the capstone module is not installed')
class AbiFunctionTests(unittest.TestCase):
    def test_arity_from_argument_reads_before_write(self):
        f = A.analyze(code(addu('v0', 'a0', 'a1'), move('a2', 'zero'), addu('v0', 'v0', 'a2'), jr('ra'), NOP))
        self.assertEqual(f['args'], ['a0', 'a1'])     # a2 written before its read
        self.assertEqual(f['arity'], 2)
        self.assertEqual(f['returns'], 'value')

    def test_stack_argument_reads_count(self):
        f = A.analyze(code(addiu('sp', 'sp', -24), lw('t0', 40, 'sp'), addiu('sp', 'sp', 24), jr('ra'), NOP))
        self.assertEqual(f['stack_args'], [0])        # 40 = frame 24 + 16: the fifth argument
        self.assertEqual(f['arity'], 5)

    def test_cop2_moves_consume_argument_registers(self):
        mtc2_a0 = 0x48840000
        ctc2_a2 = 0x48C60800
        gte_cmd = 0x4A180001
        f = A.analyze(code(mtc2_a0, ctc2_a2, gte_cmd, jr('ra'), NOP))
        self.assertEqual(f['args'], ['a0', 'a2'])
        self.assertEqual(f['arity'], 3)
        self.assertEqual(f['returns'], 'void')

    def test_return_width_from_extension_in_delay_slot(self):
        f = A.analyze(code(sll('v0', 'a0', 16), jr('ra'), sra('v0', 'v0', 16)))
        self.assertEqual(f['ret_defs'], ['s16'])
        self.assertEqual(f['ret_fits'], ['s16'])

    def test_return_fits_join_constants(self):
        f = A.analyze(code(andi('v0', 'a0', 0xff), jr('ra'), NOP))
        self.assertEqual(f['ret_fits'], ['u8', 'u16', 's16'])

    def test_call_site_arguments_and_result_use(self):
        relocs = {8: ('func_80001000', False)}
        f = A.analyze(code(lhu('a0', 0, 's0'), andi('a1', 's1', 0xffff), jal(), NOP,
                           sll('v0', 'v0', 16), sra('v0', 'v0', 16), jr('ra'), NOP), relocs, '.text.f')
        call = f['calls'][0]
        self.assertEqual(call['target'], 'func_80001000')
        self.assertEqual(call['args']['a0'], 'u16')
        self.assertEqual(call['args']['a1'], 'u16')
        self.assertEqual(call['set_in_block'], ['a0', 'a1'])
        self.assertIn('ext_s16', call['v0_use'])

    def test_copied_result_is_followed(self):
        relocs = {0: ('g', False)}
        f = A.analyze(code(jal(), NOP, move('s0', 'v0'), sb('s0', 0, 'a0'), jr('ra'), NOP), relocs, '.text.f')
        self.assertEqual(f['calls'][0]['v0_use'], ['returned', 'store8'])   # v0 also reaches jr ra

    def test_unused_result(self):
        relocs = {0: ('g', False)}
        f = A.analyze(code(jal(), NOP, addiu('v0', 'zero', 1), jr('ra'), NOP), relocs, '.text.f')
        self.assertEqual(f['calls'][0]['v0_use'], ['none'])


def elf(text_bytes, symbols, file_name='a.c', relocs=()):
    """Minimal ELF32 LE REL object: .text, .rel.text, .symtab, .strtab, .shstrtab."""
    shstr = b'\0.text\0.rel.text\0.symtab\0.strtab\0.shstrtab\0'
    off = {n: shstr.index(n.encode() + b'\0') for n in ('.text', '.rel.text', '.symtab', '.strtab', '.shstrtab')}
    strtab = b'\0' + file_name.encode() + b'\0'
    syms = [struct.pack('<IIIBBH', 0, 0, 0, 0, 0, 0), struct.pack('<IIIBBH', 1, 0, 0, 4, 0, 0xfff1)]
    for name, value, size, bind in symbols:
        syms.append(struct.pack('<IIIBBH', len(strtab), value, size, (bind << 4) | 2, 0, 1))
        strtab += name.encode() + b'\0'
    symtab = b''.join(syms)
    rel = b''.join(struct.pack('<II', o, (s << 8) | t) for o, t, s in relocs)
    body = [text_bytes, rel, symtab, strtab, shstr]
    pos, offs = 52, []
    for b in body:
        offs.append(pos)
        pos += len(b)
    shoff = pos
    head = b'\x7fELF\x01\x01\x01' + b'\0' * 9 + struct.pack('<HHIIIIIHHHHHH', 1, 8, 1, 0, 0, shoff, 0, 52, 0, 0,
                                                              40, 6, 5)
    sh = [b'\0' * 40,
          struct.pack('<10I', off['.text'], 1, 6, 0, offs[0], len(text_bytes), 0, 0, 4, 0),
          struct.pack('<10I', off['.rel.text'], 9, 0, 0, offs[1], len(rel), 3, 1, 4, 8),
          struct.pack('<10I', off['.symtab'], 2, 0, 0, offs[2], len(symtab), 4, 2, 4, 16),
          struct.pack('<10I', off['.strtab'], 3, 0, 0, offs[3], len(strtab), 0, 0, 1, 0),
          struct.pack('<10I', off['.shstrtab'], 3, 0, 0, offs[4], len(shstr), 0, 0, 1, 0)]
    return head + b''.join(body) + b''.join(sh)


class ObjectDifferenceTests(unittest.TestCase):
    def test_file_symbol_and_string_table_are_metadata(self):
        a = elf(code(jr('ra'), NOP), [('f', 0, 8, 1)], 'src/x.c')
        b = elf(code(jr('ra'), NOP), [('f', 0, 8, 1)], 'src/.sigprobe_123_x.c')
        self.assertNotEqual(a, b)
        self.assertIsNone(A.object_difference(a, b))

    def test_code_and_relocation_changes_are_reported(self):
        a = elf(code(jr('ra'), NOP), [('f', 0, 8, 1)])
        b = elf(code(jr('ra'), addiu('v0', 'zero', 1)), [('f', 0, 8, 1)])
        self.assertEqual(A.object_difference(a, b)['kind'], 'bytes')
        c = elf(code(jal(), NOP), [('f', 0, 8, 1), ('g', 0, 0, 1)], relocs=[(0, 4, 3)])
        d = elf(code(jal(), NOP), [('f', 0, 8, 1), ('h', 0, 0, 1)], relocs=[(0, 4, 3)])
        self.assertEqual(A.object_difference(c, d)['kind'], 'relocation')

    @unittest.skipUnless(importlib.util.find_spec('capstone'), 'the capstone module is not installed')
    def test_object_facts_reads_functions_and_calls(self):
        o = elf(code(jal(), NOP, jr('ra'), NOP), [('f', 0, 16, 1), ('g', 0, 0, 1)], relocs=[(0, 4, 3)])
        facts = A.object_facts(o)
        self.assertEqual(facts['f']['calls'][0]['target'], 'g')


TU = '''#include "common.h"
#include "dungeon/item.h"

extern s16 find_rect(u16, u16);
extern s32 other(void);

/* Uses the rectangle query. */
s32 caller(s16 x, s16 y) {
    return find_rect(x, y) == other();
}
'''

DEF = '''#include "common.h"

s16 find_rect(s32 x, s32 y) {
    s32 index;

    for (index = 0; index < 4; index++) {
        if (x == index) {
            return index;
        }
    }
    return -1;
}
'''


class ProbeTextTests(unittest.TestCase):
    def test_hide_variant_wraps_includes_and_replaces_declarations(self):
        spans = [(a, b) for a, b, n, _ in S.local_decls(TU, 'find_rect')]
        out = S.hide_variant(TU, 'find_rect', spans, 's32 find_rect(s32 x, s32 y)')
        self.assertEqual(out.count('#define find_rect __sigprobe_find_rect'), 2)
        self.assertEqual(out.count('#undef find_rect'), 2)
        self.assertNotIn('extern s16 find_rect(u16, u16);', out)
        self.assertIn('extern s32 find_rect(s32 x, s32 y);\n', out)
        self.assertLess(out.index('extern s32 find_rect'), out.index('s32 caller('))
        self.assertGreater(out.index('extern s32 find_rect'), out.rindex('#undef find_rect'))

    def test_control_keeps_the_local_spelling(self):
        out = S.hide_variant(TU, 'find_rect')
        self.assertIn('extern s16 find_rect(u16, u16);', out)

    def test_split_and_return_text(self):
        prefix, params = S.split_proto('extern s16 *find_rect(u16 a, u16 b);', 'find_rect')
        self.assertEqual(S.ret_text(prefix), 's16 *')
        self.assertEqual(params, 'u16 a, u16 b')
        self.assertEqual(S.proto('s16 *', 'f', 'void'), 's16 *f(void)')

    def test_width_rule_rewrites_definition(self):
        out, added = S.retype_definition(DEF, 'find_rect', 's32', 's16')
        self.assertIn('s32 find_rect(s32 x, s32 y) {', out)
        self.assertIn('return (s16)index;', out)
        self.assertIn('return -1;', out)            # in-range constant: no cast
        self.assertEqual(added, 1)

    def test_narrowing_wraps_compound_expressions(self):
        body = '{ return a + b; return (s16)c; return 70000; }'
        out, n = S.narrow_returns(body, body, 's16')
        self.assertIn('return (s16)(a + b);', out)
        self.assertIn('return (s16)c;', out)
        self.assertIn('return (s16)70000;', out)
        self.assertEqual(n, 2)


def site(path, results, calibrated=True, arity=2, is_def=False, blocked=None):
    return dict(path=path, results=results, calibrated=calibrated, arity=arity, is_def=is_def, blocked=blocked,
                spelling='s16 f(u16, u16)')


DEFN = dict(path='src/d.c', proto='s16 f(s32 x, s32 y)', ret='s16', params='s32 x, s32 y', arity=2)


class ConsensusTests(unittest.TestCase):
    def test_definition_spelling_wins_when_neutral_everywhere(self):
        d = K.decide('f', 'include/d.h', DEFN, [site('a.c', {'D': 'neutral', 'W': 'neutral'}),
                                                 site('src/d.c', {'D': 'neutral', 'W': 'neutral'}, is_def=True)])
        self.assertEqual((d['status'], d['choice']), ('unified', 'D'))

    def test_width_rule_when_narrow_return_is_not_neutral(self):
        d = K.decide('f', 'include/d.h', DEFN, [site('a.c', {'D': 'changed', 'W': 'neutral'}),
                                                 site('src/d.c', {'D': 'neutral', 'W': 'neutral'}, is_def=True)])
        self.assertEqual((d['status'], d['choice'], d['ret'], d['narrowing']), ('unified', 'W', 's32', 's16'))

    def test_wide_definition_has_no_width_candidate(self):
        wide = dict(DEFN, ret='s32', proto='s32 f(s32 x, s32 y)')
        d = K.decide('f', 'include/d.h', wide, [site('a.c', {'D': 'changed', 'par_D': 'changed'})])
        self.assertEqual(d['status'], 'refused')
        self.assertEqual(d['floor_class'], 'param_width')
        self.assertEqual(d['casts_would_unify'], dict(sites=1, sufficient=True, kinds=['param_width']))

    def test_phantom_arguments_floor(self):
        # register_node: callers pass up to four arguments, the callee reads two
        d = K.decide('register_node', 'include/engine/node.h', dict(DEFN, ret='s32'),
                     [site('a.c', {'D': 'neutral'}), site('b.c', {'D': 'error'}, arity=4)],
                     abi=dict(arity=[2]))
        self.assertEqual(d['floor_class'], 'phantom_arguments')
        self.assertEqual(d['blocking'][0]['path'], 'b.c')
        rec = K.floor_record(d, dict(tree='abc'))
        self.assertEqual(rec['schema'], 'azure-clean.prototype-floor.v1')
        self.assertEqual(rec['abi'], dict(arity=[2]))

    def test_uncalibrated_and_unbuilt_sites(self):
        d = K.decide('f', 'h', DEFN, [site('a.c', {'D': 'neutral'}, calibrated=False),
                                       dict(path='u.c', unbuilt=True)])
        self.assertEqual(d['floor_class'], 'unprobeable')
        self.assertEqual(d['unbuilt'], ['u.c'])
        d = K.decide('f', 'h', DEFN, [site('a.c', {'D': 'neutral'}), dict(path='u.c', unbuilt=True)])
        self.assertEqual(d['status'], 'unified')

    def test_absence_of_probed_sites_does_not_unify_a_signature(self):
        for sites in ([], [dict(path='u.c', unbuilt=True)]):
            with self.subTest(sites=sites):
                d = K.decide('f', 'h', DEFN, sites)
                self.assertEqual((d['status'], d['floor_class'], d['reason']),
                                 ('refused', 'name_hold', 'no_probed_site'))

    def test_name_hold(self):
        d = K.decide('f', None, DEFN, [], hold='knr_definition')
        self.assertEqual((d['status'], d['floor_class']), ('refused', 'name_hold'))


class SdkEvidenceTests(unittest.TestCase):
    def test_named_library_rows_only(self):
        import json
        import tempfile
        import sig_census as C
        rows = [dict(name='rsin', addr='80060000', ret='int', params=['int'], cdecl='int rsin(int a);'),
                dict(name='game_helper', addr='80048D00', ret='void', params=[], cdecl='void SsUtReverbOff(void);'),
                dict(name='x', addr='80001000', ret='undefined4', params=[], cdecl='undefined4 FUN_80001000(void);'),
                dict(name='y', addr='80001004', err='nofunc')]
        with tempfile.NamedTemporaryFile('w', suffix='.jsonl', delete=False) as fh:
            fh.write('\n'.join(json.dumps(r) for r in rows) + '\n')
        ev = C.sdk_evidence(fh.name)
        Path(fh.name).unlink()
        self.assertEqual(sorted(ev), ['rsin'])
        self.assertEqual(ev['rsin']['params'], ['int'])


class SdkOwnerTests(unittest.TestCase):
    """--sdk-owners: an SDK library name's one stand-in header declaration is its owning prototype."""

    def test_sdk_row_takes_the_header_text(self):
        import sig_census as C
        from types import SimpleNamespace as NS
        site = NS(text='struct MATRIX * RotMatrix(struct SVECTOR *, struct MATRIX *);', line=21,
                  path='include/sdk/libgte.h', params=[['struct', 'SVECTOR', '*'], ['struct', 'MATRIX', '*']],
                  ret_spec=('struct', 'MATRIX'), ret_ptr=1)
        orig = C.site_key
        C.site_key = lambda *a: ('key',)
        try:
            row, key = C.sdk_row('RotMatrix', site, None)
        finally:
            C.site_key = orig
        self.assertEqual(row.header, 'include/sdk/libgte.h')
        self.assertEqual(row.status, 'header')
        self.assertEqual(row.proto, 'struct MATRIX * RotMatrix(struct SVECTOR *, struct MATRIX *)')
        self.assertEqual(row.tags, ('struct MATRIX', 'struct SVECTOR'))
        self.assertEqual(row.kind, 'sdk')
        self.assertEqual(row.definition.path, 'include/sdk/libgte.h')
        self.assertFalse(row.definition.static)
        self.assertEqual(key, ('key',))

    def test_owner_text_kept_when_it_spells_the_canonical_types(self):
        text = 'struct MATRIX * RotMatrix(struct SVECTOR *, struct MATRIX *);'
        self.assertTrue(T.same_spelling(text, 'RotMatrix', 'struct MATRIX *', 'struct SVECTOR *, struct MATRIX *'))
        self.assertTrue(T.same_spelling('extern s32 rsin(s32);', 'rsin', 's32', 's32'))
        self.assertFalse(T.same_spelling('s32 rsin(s32);', 'rsin', 's16', 's32'))
        self.assertFalse(T.same_spelling('s32 rsin();', 'rsin', 's32', 's32'))


class UnprototypedWidthTests(unittest.TestCase):
    def test_void_call_gets_a_parameter_only_probe(self):
        from types import SimpleNamespace as NS

        solver = V.Solver.__new__(V.Solver)
        path = 'src/caller.c'
        solver.by_source = {path: ['caller'], 'src/callee.c': []}
        solver.by_dep = {}
        solver.text = lambda rel: 'extern void f();\nvoid g(s32 x) { f(x); }\n'
        defn = NS(path='src/callee.c', static=False)
        row = NS(proto='void f(s16 x)', definition=defn, type_headers=(), tags=())
        info = NS(name='f', row=row, definitions=[defn], sites=[], users=[path])

        definition, sites = solver.plan_name(info)
        caller = next(site for site in sites if site['path'] == path)
        tasks = {task['key'].rsplit('|', 1)[-1]: task['text'] for task in caller['tasks']}
        self.assertEqual(tasks['D'], tasks['par_D'])
        self.assertNotIn('ret_D', tasks)
        caller.update(calibrated=True, results={'D': 'changed', 'par_D': 'changed'})
        decision = K.decide('f', 'include/callee.h', definition, sites)
        self.assertEqual(decision['floor_class'], 'param_width')
        self.assertIn('argument width', T.FLOOR_TEXT[decision['floor_class']])


class SlusCompareTests(unittest.TestCase):
    """A name declared in a header the SLUS partition recipes read is held unless --slus-compare, which solves it
    and lists those headers for the batch object compare."""

    def solver(self, slus_compare):
        from types import SimpleNamespace as NS
        site = NS(path='include/modules/m.h', in_header=True)
        info = NS(name='f', owner='include/a.h', definitions=[NS(path='src/a.c', static=False)],
                  header_users=[], sites=[site], row=NS(kind=''))
        v = V.Solver.__new__(V.Solver)
        v.census = NS(info=lambda n: info)
        v.slus_headers = {'include/modules/m.h'}
        v.slus_compare = slus_compare
        v.workers, v.log, v.sdk = 1, (lambda m: None), {}
        v.facts = NS(summary=lambda n: {})
        v.plan_name = lambda i: (dict(path='src/a.c', proto='s32 f(s32 x)', ret='s32', params='s32 x', arity=1), [])
        return v

    def test_held_without_the_flag(self):
        d, = self.solver(False).solve(['f'])
        self.assertEqual(d['status'], 'refused')
        self.assertEqual(d['reason'], 'slus_consumer_unprobed:include/modules/m.h')

    def test_planned_and_listed_with_the_flag(self):
        d, = self.solver(True).solve(['f'])
        self.assertEqual(d['reason'], 'no_probed_site')
        self.assertEqual(d['slus_compare'], ['include/modules/m.h'])


class WriterTests(unittest.TestCase):
    def test_apply_spans_removes_whole_lines(self):
        a, b, _, _ = S.local_decls(TU, 'find_rect')[0]
        out = T.apply_spans(TU, [(a, b, '')])
        self.assertNotIn('find_rect(u16', out)
        self.assertIn('extern s32 other(void);', out)
        self.assertNotIn('\n\n\n', out)

    def test_append_to_header_is_idempotent(self):
        h = '#ifndef X_H\n#define X_H\n#include "common.h"\ns32 g(void);\n#endif\n'
        out = T.append_to_header(h, ['s32 f(s32 x, s32 y);'])
        self.assertIn(T.R.APPEND_MARK + '\ns32 f(s32 x, s32 y);\n', out)
        self.assertTrue(out.rstrip().endswith('#endif'))
        self.assertEqual(T.append_to_header(out, ['s32 f(s32 x, s32 y);']), out)

    def test_pointer_kind_mismatch(self):
        vp, s32, void, s16 = ('void', 1, 'ptr'), ('s32', 0, 'int'), ('void', 0, 'void'), ('s16', 0, 'int')
        self.assertTrue(T.pointer_kind_mismatch((s32, (s32,), False), (vp, (s32,), False)))
        self.assertFalse(T.pointer_kind_mismatch((void, (s32,), False), (vp, (s32,), False)))
        self.assertFalse(T.pointer_kind_mismatch((s16, None, False), (s32, (vp,), False)))
        self.assertTrue(T.pointer_kind_mismatch((s32, (s32,), False), (s32, (vp,), False)))

    def test_floor_marker(self):
        text = 'extern s32 register_node();\nvoid f(void);\n'
        out = T.mark_floor(text, 0, len('extern s32 register_node();'), 'callers pass 2-4 arguments')
        self.assertIn('extern s32 register_node(); /* Unprototyped: callers pass 2-4 arguments */\n', out)
        self.assertEqual(T.mark_floor(out, 0, len('extern s32 register_node();'), 'x', True), out)


class TreeShaTests(unittest.TestCase):
    """Floor evidence never records a commit that is not in the public history (audit rule R12)."""

    def git(self, root, *args):
        return subprocess.run(['git', '-C', str(root), '-c', 'user.name=t', '-c', 'user.email=t@invalid',
                               *args], capture_output=True, text=True, check=True).stdout.strip()

    def commit(self, root, name):
        (Path(root) / name).write_text(name + '\n')
        self.git(root, 'add', name)
        self.git(root, 'commit', '-q', '-m', name)
        return self.git(root, 'rev-parse', 'HEAD')

    def test_head_recorded_only_when_in_public_history(self):
        with tempfile.TemporaryDirectory() as root:
            self.git(root, 'init', '-q', '-b', 'public')
            first = self.commit(root, 'a')
            self.commit(root, 'b')
            # no public base: nothing is recorded
            self.assertIsNone(V.tree_sha(root))
            # HEAD on the public branch
            self.assertEqual(V.tree_sha(root, 'public'), self.git(root, 'rev-parse', 'HEAD'))
            # HEAD behind the public tip is still public history
            self.git(root, 'checkout', '-q', first)
            self.assertEqual(V.tree_sha(root, 'public'), first)
            # a private lane commit stacked on public history is not
            self.git(root, 'checkout', '-q', '-b', 'lane')
            self.commit(root, 'c')
            self.assertIsNone(V.tree_sha(root, 'public'))
            # an unknown base records nothing
            self.assertIsNone(V.tree_sha(root, 'no-such-rev'))


class RecordFloorsTest(unittest.TestCase):
    def _ledger(self, root, names):
        led = Path(root) / 'ledger' / 'prototype_floors.jsonl'
        led.parent.mkdir(parents=True)
        led.write_text(''.join(json.dumps(dict(name=n, status='partial', blocking=[])) + '\n' for n in names))
        return led

    def _decisions(self, root, decisions):
        d = Path(root) / 'decisions.json'
        d.write_text(json.dumps(dict(header='include/x.h', tree=None, decisions=decisions)))
        return d

    def test_drop_unified_removes_only_unified_names(self):
        import sig_solver
        with tempfile.TemporaryDirectory() as root:
            led = self._ledger(root, ['kept', 'gone'])
            dec = self._decisions(root, [dict(name='gone', status='unified'), dict(name='kept', status='applied')])
            sig_solver.record_floors(Path(root), dec, None, drop_unified=True)
            self.assertEqual([json.loads(l)['name'] for l in led.read_text().splitlines()], ['kept'])

    def test_unified_floor_stays_without_the_flag(self):
        import sig_solver
        with tempfile.TemporaryDirectory() as root:
            led = self._ledger(root, ['gone'])
            dec = self._decisions(root, [dict(name='gone', status='unified')])
            sig_solver.record_floors(Path(root), dec, None)
            self.assertEqual([json.loads(l)['name'] for l in led.read_text().splitlines()], ['gone'])


class ProbeAgreementTests(unittest.TestCase):
    """A neutral probe is not agreement when the spellings disagree in kind, and a site no recipe compiles is not
    dropped when it declares another text."""
    S32, U16, VOID = ('s32', 0, 'int'), ('u16', 0, 'int'), ('void', 0, 'void')
    VP, ACTOR, SPRITE = ('void', 1, 'ptr'), ('struct Actor', 1, 'ptr'), ('struct Sprite', 1, 'ptr')
    DEF = dict(path='src/slus/code.c', proto='void f(s32 v)', ret='void', params='s32 v', arity=1)

    def site(self, path, keys, **kw):
        out = dict(path=path, is_def=False, calibrated=True, results={'D': 'neutral', 'par_D': 'neutral'},
                   keys=keys)
        out.update(kw)
        return out

    def test_kind_clash(self):
        self.assertIn('a pointer and an integer', K.kind_clash((self.VOID, (self.VP,), False),
                                                             (self.VOID, (self.S32,), False)))
        self.assertIn('two record pointer types', K.kind_clash((self.VOID, (self.ACTOR,), False),
                                                             (self.VOID, (self.SPRITE,), False)))
        self.assertIn('return', K.kind_clash((self.S32, (), False), (self.VP, (), False)))
        self.assertIsNone(K.kind_clash((self.VOID, (self.VP,), False), (self.VOID, (self.ACTOR,), False)))
        self.assertIsNone(K.kind_clash((self.VOID, (self.U16,), False), (self.VOID, (self.S32,), False)))
        self.assertIsNone(K.kind_clash((self.VOID, (self.VP,), False), (self.S32, (self.VP,), False)))

    def test_pointer_into_integer_formal_is_not_unified(self):
        definition = dict(self.DEF, key=(self.VOID, (self.S32,), False))
        sites = [dict(path='src/slus/code.c', is_def=True, calibrated=True, results={'D': 'neutral'}, keys=[]),
                 self.site('src/town/shop/ease.c', [(self.VOID, (self.VP,), False)]),
                 self.site('src/frontend/clear.c', [(self.VOID, (self.S32,), False)])]
        d = K.decide('f', 'include/slus.h', definition, sites)
        self.assertEqual((d['status'], d['floor_class']), ('refused', 'pointer_kind'))
        self.assertEqual([(b['path'], b['reason']) for b in d['blocking']], [('src/town/shop/ease.c', 'pointer_kind')])
        self.assertIn('parameter 1: a pointer and an integer', d['blocking'][0]['detail'])

    def test_two_record_pointer_types_are_not_unified(self):
        definition = dict(self.DEF, proto='void f(Actor *a)', params='Actor *a', key=(self.VOID, (self.ACTOR,), False))
        d = K.decide('f', 'include/a.h', definition, [self.site('src/b.c', [(self.VOID, (self.SPRITE,), False)])])
        self.assertEqual(d['floor_class'], 'pointer_kind')

    def test_site_no_recipe_compiles_is_dropped_only_when_it_agrees(self):
        key = (self.VOID, (self.S32,), False)
        definition = dict(self.DEF, key=key)
        built = self.site('src/town/a.c', [key])
        same = dict(path='src/engine/b.c', is_def=False, unbuilt=True, keys=[key])
        none = dict(path='src/engine/c.c', is_def=False, unbuilt=True, keys=[])
        d = K.decide('f', 'include/a.h', definition, [built, same, none])
        self.assertEqual(d['status'], 'unified')
        other = dict(path='src/engine/d.c', is_def=False, unbuilt=True, keys=[(self.S32, (self.S32,), False)])
        d = K.decide('f', 'include/a.h', definition, [built, same, other])
        self.assertEqual((d['status'], d['floor_class']), ('refused', 'unprobeable'))
        self.assertEqual([b['path'] for b in d['blocking']], ['src/engine/d.c'])
        self.assertEqual(d['unbuilt'], ['src/engine/b.c', 'src/engine/d.c'])

    def test_definition_placed_in_several_images_is_held(self):
        from types import SimpleNamespace as NS
        info = NS(name='f', owner='include/a.h', definitions=[NS(path='src/town/a.c', static=False)],
                  header_users=[], sites=[], row=NS(kind=''))
        v = V.Solver.__new__(V.Solver)
        v.census = NS(info=lambda n: info)
        v.slus_headers, v.slus_compare, v.workers, v.log, v.sdk = set(), False, 1, (lambda m: None), {}
        v.facts = NS(summary=lambda n: {})
        v.plan_name = lambda i: (dict(self.DEF, path='src/town/a.c'), [])
        v.containers = {'src/town/a.c': {'TOWN_TOWN', 'MAIN_MAIN'}}
        d, = v.solve(['f'])
        self.assertEqual((d['status'], d['floor_class'], d['reason']),
                         ('refused', 'name_hold', 'defined_in_several_images:MAIN_MAIN,TOWN_TOWN'))
        v.containers = {'src/town/a.c': {'TOWN_TOWN'}}
        self.assertEqual(v.solve(['f'])[0]['reason'], 'no_probed_site')

    def test_recipe_index_reads_containers_of_placed_copies(self):
        with tempfile.TemporaryDirectory() as root:
            st = Path(root) / 'build/.state'
            (st / 'images').mkdir(parents=True)
            (st / 'recipes').mkdir()
            (st / 'images/town.json').write_text(json.dumps(dict(container='disc/TOWN_TOWN.BIN',
                                                                 units=[dict(recipe='r1'), dict(recipe='r2')])))
            (st / 'images/main.json').write_text(json.dumps(dict(container='disc/MAIN_MAIN.BIN',
                                                                units=[dict(recipe='r3')])))
            (st / 'recipes/r1.json').write_text(json.dumps(dict(source='src/a.c', wrapper='x/cc.sh')))
            (st / 'recipes/r2.json').write_text(json.dumps(dict(source='build/copy.c', wrapper='x/cc.sh',
                                                                projection=dict(owner='src/b.c'))))
            (st / 'recipes/r3.json').write_text(json.dumps(dict(source='build/copy2.c', wrapper='x/cc.sh',
                                                                projection=dict(owner='src/a.c'))))
            containers = {}
            by_source, _ = V.recipe_index(root, containers)
            self.assertEqual(dict(by_source), {'src/a.c': ['r1']})
            self.assertEqual(containers, {'src/a.c': {'TOWN_TOWN', 'MAIN_MAIN'}, 'src/b.c': {'TOWN_TOWN'}})


class ReviewedFloorTests(unittest.TestCase):
    """The solver never drops or replaces a floor row carrying reviewed evidence unless a flag names it."""
    SD = dict(name='SD_Call', owner='include/slus.h', status='partial', floor_class='phantom_arguments',
              reason='settled town callers use the one-argument form',
              arity_evidence=[dict(args=2, path='src/town/b.c', outcome='held')],
              arity_route=dict(route='hold_unproven_arity'), settlements=['src/town/a.c'],
              blocking=[dict(path='src/town/b.c', reason='unproven_arity_no_production_recipe')],
              evidence=dict(tool='tools/typing/sig_solver.py'))
    PLAIN = dict(name='plain', owner='include/a.h', status='refused', floor_class='param_width', reason=None,
                 blocking=[], evidence=dict(tool='tools/typing/sig_solver.py'))
    HAND = dict(name='hand', owner='include/a.h', status='partial', floor_class='pointer_kind', reason='review',
                blocking=[], evidence=dict(tool='Source declaration review'))

    def run_floors(self, decisions, **kw):
        import contextlib
        import io
        holder = tempfile.TemporaryDirectory()
        self.addCleanup(holder.cleanup)
        root = self.root = Path(holder.name)
        led = root / 'ledger/prototype_floors.jsonl'
        led.parent.mkdir(parents=True)
        led.write_text(''.join(json.dumps(r) + '\n' for r in (self.SD, self.PLAIN, self.HAND)))
        dec = root / 'decisions.json'
        dec.write_text(json.dumps(dict(header='include/slus.h', tree=None, decisions=decisions)))
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            V.record_floors(root, dec, None, **kw)
        target = kw.get('output') or led
        return {json.loads(l)['name']: json.loads(l) for l in Path(target).read_text().splitlines()}, out.getvalue()

    def refused(self, name):
        return dict(name=name, owner='include/slus.h', status='refused', floor_class='unprobeable',
                    definition=dict(path='src/slus/code.c', proto='short SD_Call(int flags)'), abi={},
                    blocking=[dict(path='src/x.c', reason='unprobeable:no_recipe')], partitions=[])

    def test_reviewed_rows(self):
        self.assertEqual(V.reviewed(self.SD), ['arity_evidence', 'arity_route', 'settlements', 'reason'])
        self.assertEqual(V.reviewed(self.HAND), ['reason', 'evidence.tool'])
        self.assertEqual(V.reviewed(dict(self.PLAIN, status='partial', reason='Current tree: a review note')), ['reason'])
        self.assertEqual(V.reviewed(self.PLAIN), [])

    def test_reviewed_row_is_not_replaced_or_dropped(self):
        rows, out = self.run_floors([self.refused('SD_Call'), dict(name='hand', status='unified'),
                                     dict(name='plain', status='unified')], drop_unified=True)
        self.assertEqual(rows['SD_Call'], self.SD)
        self.assertEqual(rows['hand'], self.HAND)
        self.assertNotIn('plain', rows)                       # the solver's own row goes as before
        self.assertIn('kept reviewed floor SD_Call (arity_evidence, arity_route, settlements, reason): the solver says '
                      'refused unprobeable; pass --replace-reviewed SD_Call', out)
        self.assertIn('kept reviewed floor hand (reason, evidence.tool): the solver says unified', out)

    def test_flag_names_the_row(self):
        rows, _ = self.run_floors([self.refused('SD_Call'), dict(name='hand', status='unified')],
                                  drop_unified=True, replace_reviewed={'SD_Call', 'hand'})
        self.assertEqual(rows['SD_Call']['floor_class'], 'unprobeable')
        self.assertNotIn('settlements', rows['SD_Call'])
        self.assertNotIn('hand', rows)

    def test_output_leaves_the_ledger_alone(self):
        out = tempfile.TemporaryDirectory()
        self.addCleanup(out.cleanup)
        target = Path(out.name) / 'floors.jsonl'
        rows, _ = self.run_floors([dict(name='plain', status='unified')], drop_unified=True, output=target)
        self.assertNotIn('plain', rows)                                       # the output has the verdict
        ledger = self.root / 'ledger/prototype_floors.jsonl'                  # the tree's ledger is untouched
        self.assertIn('"plain"', ledger.read_text())


class RefreshReviewedTests(unittest.TestCase):
    """--refresh-reviewed: a reviewed row whose name still disagrees keeps everything the review wrote; only its
    blocking entries are re-derived, each with the declaration cell the ledger integrity check reads."""
    ROW = dict(name='probe', owner='include/item.h', status='partial', floor_class='pointer_kind',
               reason='Two monsters still declare an integer result where the definition returns a pointer.',
               abi=dict(arity=[4], returns=['value'], args_set_up={'4': 681}),
               arity_evidence=[dict(args=4, path='src/m/a.c')],
               definition=dict(path='src/item/probe.c', proto='void *probe(void *e, s32 x)'),
               blocking=[dict(declaration='include/m/gone.h', is_def=False, path='src/m/a.c', reason='pointer_kind',
                              spelling='s32 probe(void *, s32)')],
               evidence=dict(tool='tools/typing/sig_solver.py', header='include/item.h', tree=None),
               schema='azure-clean.prototype-floor.v1')

    def setUp(self):
        holder = tempfile.TemporaryDirectory()
        self.addCleanup(holder.cleanup)
        root = self.root = Path(holder.name)
        for d in ('include/m', 'src/m', 'ledger'):
            (root / d).mkdir(parents=True)
        (root / 'include/m/t.h').write_text('typedef int s32;\ntypedef unsigned char u8;\n'
                                             's32 probe(void *e, u8 x);\n')
        (root / 'src/m/t.c').write_text('#include "m/t.h"\nvoid g(void) { probe(0, 1); }\n')
        (root / 'ledger/prototype_floors.jsonl').write_text(json.dumps(self.ROW, sort_keys=True) + '\n')

    def decision(self, **kw):
        d = dict(name='probe', owner='include/item.h', status='refused', floor_class='pointer_kind', abi={},
                 definition=dict(path='src/item/probe.c', proto='void *probe(void *e, s32 x)'), partitions=[],
                 blocking=[dict(path='src/m/t.c', is_def=False, reason='pointer_kind', spelling='s32 probe(void *e, u8 x)')])
        d.update(kw)
        return d

    def run_floors(self, decisions, **kw):
        import contextlib
        import io
        dec = self.root / 'decisions.json'
        dec.write_text(json.dumps(dict(header='include/item.h', tree=None, decisions=decisions)))
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            V.record_floors(self.root, dec, None, **kw)
        rows = [json.loads(l) for l in (self.root / 'ledger/prototype_floors.jsonl').read_text().splitlines()]
        return {r['name']: r for r in rows}, out.getvalue()

    def test_refresh_keeps_reviewed_fields_and_writes_declaration_cells(self):
        rows, out = self.run_floors([self.decision()], refresh_reviewed={'probe'})
        row = rows['probe']
        self.assertIn('refreshed reviewed floor probe: 1 blocking entries re-derived', out)
        self.assertEqual({k: v for k, v in row.items() if k != 'blocking'},
                         {k: v for k, v in self.ROW.items() if k != 'blocking'})
        self.assertEqual(row['blocking'], [dict(declaration='include/m/t.h', is_def=False, path='src/m/t.c',
                                                reason='pointer_kind', spelling='s32 probe(void *e, u8 x)')])

    def test_the_entry_form_is_one_the_integrity_check_accepts(self):
        rows, _ = self.run_floors([self.decision()], refresh_reviewed={'probe'})
        sys.path.insert(0, str(HERE.parent / 'lint'))
        import decl_agreement as D
        import ledger_integrity as I
        before = I.floor_blocking([self.ROW], I.Texts(self.root), D.scalar_aliases(self.root))
        after = I.floor_blocking([rows['probe']], I.Texts(self.root), D.scalar_aliases(self.root))
        self.assertEqual([r['status'] for r in before], ['nofile'])
        self.assertEqual([r['status'] for r in after], ['ok'])
        # a fresh refusal row (not a refresh) gets the cell too
        (self.root / 'ledger/prototype_floors.jsonl').write_text('')
        rows, _ = self.run_floors([self.decision(name='probe')])
        self.assertEqual(rows['probe']['blocking'][0]['declaration'], 'include/m/t.h')
        self.assertEqual([r['status'] for r in I.floor_blocking([rows['probe']], I.Texts(self.root),
                                                                D.scalar_aliases(self.root))], ['ok'])

    def test_refresh_refuses_a_unified_name(self):
        rows, out = self.run_floors([dict(name='probe', status='unified')], refresh_reviewed={'probe'},
                                    drop_unified=True)
        self.assertEqual(rows['probe'], self.ROW)
        self.assertIn('refresh refused probe: the solver says unified: a drop needs its own proof', out)

    def test_refresh_refuses_another_kind(self):
        d = self.decision(floor_class='return_width',
                          blocking=[dict(path='src/m/t.c', is_def=False, reason='return_width',
                                         spelling='s32 probe(void *e, u8 x)')])
        rows, out = self.run_floors([d], refresh_reviewed={'probe'})
        self.assertEqual(rows['probe'], self.ROW)
        self.assertIn('the re-derived disagreement is return_width; the row describes pointer_kind', out)

    def test_refresh_refuses_a_spelling_no_file_declares(self):
        d = self.decision(blocking=[dict(path='src/m/t.c', is_def=False, reason='pointer_kind',
                                         spelling='s32 probe(void *e, s32 x, s32 y)')])
        rows, out = self.run_floors([d], refresh_reviewed={'probe'})
        self.assertEqual(rows['probe'], self.ROW)
        self.assertIn('no file declares the re-derived spelling for src/m/t.c', out)


class RewordReviewedTests(unittest.TestCase):
    """--reword-reviewed NAME --reason-file FILE: only the reason text of a reviewed row changes; a text naming a
    declaration the row does not cite, or a file that does not exist, is refused and the row kept."""
    ROW = dict(RefreshReviewedTests.ROW,
               blocking=[dict(declaration='include/m/t.h', is_def=False, path='src/m/a.c', reason='pointer_kind',
                              spelling='s32 probe(void *e, u8 x)')])
    OTHER = dict(name='other', status='refused', floor_class='return_width', blocking=[],
                 evidence=dict(tool='tools/typing/sig_solver.py'))

    def setUp(self):
        holder = tempfile.TemporaryDirectory()
        self.addCleanup(holder.cleanup)
        root = self.root = Path(holder.name)
        for d in ('include/m/golem', 'src/m', 'src/item', 'ledger'):
            (root / d).mkdir(parents=True)
        (root / 'include/m/t.h').write_text('typedef int s32;\ntypedef unsigned char u8;\ns32 probe(void *e, u8 x);\n')
        (root / 'include/m/golem/display.h').write_text('void *probe(void *e, s32 x);\n')
        (root / 'src/m/a.c').write_text('#include "m/t.h"\nvoid g(void) { probe(0, 1); }\n')
        (root / 'src/item/probe.c').write_text('void *probe(void *e, s32 x) { return e; }\n')
        self.ledger = root / 'ledger/prototype_floors.jsonl'
        self.ledger.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in (self.OTHER, self.ROW)))

    def reword(self, text, name='probe'):
        import contextlib
        import io
        (self.root / 'reason.txt').write_text(text)
        before = self.ledger.read_text()
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            code = V.main(['floors', '--root', str(self.root), '--reword-reviewed', name,
                           '--reason-file', str(self.root / 'reason.txt')])
        after = self.ledger.read_text()
        rows = {json.loads(l)['name']: json.loads(l) for l in after.splitlines()}
        return code, out.getvalue(), rows, before, after

    def test_only_the_reason_changes_and_both_texts_are_printed(self):
        code, out, rows, before, after = self.reword('The declaration in src/m/a.c\n still takes a byte.\n')
        self.assertEqual(code, 0, out)
        self.assertEqual(rows['probe']['reason'], 'The declaration in src/m/a.c still takes a byte.')
        self.assertEqual(dict(rows['probe'], reason=self.ROW['reason']), json.loads(json.dumps(self.ROW)))
        self.assertIn('old reason: ' + self.ROW['reason'], out)
        self.assertIn('new reason: The declaration in src/m/a.c still takes a byte.', out)
        self.assertEqual(before.splitlines()[0], after.splitlines()[0])     # the other row byte-equal
        self.assertEqual(V.reviewed(rows['probe']), ['arity_evidence', 'reason'])
        # (h) of the integrity check: every path the reason cites exists
        sys.path.insert(0, str(HERE.parent / 'lint'))
        import ledger_integrity as I
        self.assertEqual([p for p in I.CITED_PATH.findall(rows['probe']['reason']) if not (self.root / p).is_file()],
                         [])

    def test_a_declaration_the_row_does_not_cite_refuses(self):
        code, out, _, before, after = self.reword('include/m/golem/display.h still declares an integer result.')
        self.assertEqual(code, 2)
        self.assertIn('include/m/golem/display.h is not a declaration site the row cites', out)
        self.assertEqual(before, after)

    def test_a_partition_site_is_not_a_cited_declaration(self):
        # a partition lists sites that may accept the definition: naming one as a blocking declaration is refused
        led = [json.loads(l) for l in self.ledger.read_text().splitlines()]
        led[1]['partitions'] = [dict(accepts=['D'], sites=['include/m/golem/display.h'], spellings=[])]
        self.ledger.write_text(''.join(json.dumps(r, sort_keys=True) + '\n' for r in led))
        code, out, _, before, after = self.reword('include/m/golem/display.h still declares an integer result.')
        self.assertEqual((code, before), (2, after))
        self.assertIn('include/m/golem/display.h is not a declaration site the row cites', out)

    def test_a_file_that_does_not_exist_refuses(self):
        code, out, _, before, after = self.reword('include/m/gone.h still declares an integer result.')
        self.assertEqual(code, 2)
        self.assertIn('include/m/gone.h does not exist', out)
        self.assertEqual(before, after)

    def test_an_empty_text_and_an_unreviewed_row_refuse(self):
        code, out, _, before, after = self.reword('  \n')
        self.assertEqual((code, before), (2, after))
        self.assertIn('the new text is empty', out)
        code, out, _, before, after = self.reword('Return width.', name='other')
        self.assertEqual((code, before), (2, after))
        self.assertIn('the solver alone wrote this row', out)

    def test_a_folder_word_of_an_uncited_declaration_is_noted(self):
        code, out, rows, _, _ = self.reword('Golem and the t header still declare an integer result.')
        self.assertEqual(code, 0, out)
        self.assertIn('note probe: "golem" may name include/m/golem/display.h', out)

    def test_reword_takes_no_solve_arguments(self):
        with self.assertRaises(SystemExit):
            V.main(['floors', '--root', str(self.root), '--reword-reviewed', 'probe', '--reason-file', 'x',
                    '--decisions', 'd.json'])


class FloorRecordTests(unittest.TestCase):
    def test_resolve_keeps_knr_classification(self):
        prev = dict(name='f', owner='include/a.h', status='partial', floor_class='knr_call', reason='K&R call',
                    arity_evidence=[dict(args=4, path='src/b.c')], arity_route=dict(route='mixed_real_arity'),
                    definition=dict(path='src/a.c', proto='s32 f(s32 x, s32 z)'),
                    blocking=[dict(path='src/b.c', declaration='src/b.c', reason='phantom_arguments')],
                    evidence=dict(header='include/a.h', tool='tools/typing/sig_solver.py', tree=None))
        new = dict(name='f', owner='include/c.h', status='refused', floor_class='phantom_arguments', reason=None,
                   definition=dict(path='src/a.c', proto='s32 f(s32 x, s16 z)'), abi=dict(arity=[2]),
                   blocking=[dict(path='src/b.c', reason='phantom_arguments')],
                   evidence=dict(tool='tools/typing/sig_solver.py', tree=None))
        out = V.keep_classified(prev, new)
        self.assertEqual(out['definition']['proto'], 's32 f(s32 x, s16 z)')
        self.assertEqual(out['abi'], dict(arity=[2]))
        for key in ('status', 'floor_class', 'owner', 'reason', 'arity_evidence', 'arity_route', 'blocking'):
            self.assertEqual(out[key], prev[key])
        self.assertEqual(out['evidence']['header'], 'include/a.h')
        # another blocking site or another refusal is a new finding: the solver's row replaces the old one
        other = dict(new, blocking=[dict(path='src/d.c', reason='phantom_arguments')])
        self.assertIs(V.keep_classified(prev, other), other)
        width = dict(new, floor_class='return_width')
        self.assertIs(V.keep_classified(prev, width), width)
        self.assertIs(V.keep_classified(None, new), new)



class StaticUnifiedDropTests(unittest.TestCase):
    """--drop-unified for a name the probe could compile at no site (name_hold, no_probed_site): the row goes only
    on the static proof (one definition, every declaration its text, no disagreeing or unprototyped site)."""
    ROW = dict(name='pick', owner='include/w.h', status='partial', floor_class='pointer_kind',
               definition=dict(path='src/w/pick.c', proto='void pick(Body *b, void *x)'),
               blocking=[dict(declaration='src/w/user.c', is_def=False, path='src/w/user.c', reason='pointer_kind',
                              spelling='void pick(Object *, void *)')],
               evidence=dict(tool='tools/typing/sig_solver.py', header='include/w.h', tree=None))

    def setUp(self):
        holder = tempfile.TemporaryDirectory()
        self.addCleanup(holder.cleanup)
        root = self.root = Path(holder.name)
        for d in ('include/w', 'src/w', 'ledger'):
            (root / d).mkdir(parents=True)
        (root / 'include/w.h').write_text('typedef struct Body { int a; } Body;\nvoid pick(struct Body *b, void *x);\n')
        (root / 'src/w/pick.c').write_text('#include "w.h"\nvoid pick(Body *b, void *x) { b->a = 0; }\n')
        (root / 'src/w/user.c').write_text('#include "w.h"\nextern void pick(Body *, void *);\n'
                                           'void use(Body *b) { pick(b, 0); }\n')
        (root / 'ledger/prototype_floors.jsonl').write_text(json.dumps(self.ROW, sort_keys=True) + '\n')

    def hold(self, **kw):
        d = dict(name='pick', owner='include/w.h', status='refused', floor_class='name_hold', reason='no_probed_site',
                 blocking=[], partitions=[], definition=dict(path='src/w/pick.c', proto='void pick(Body *b, void *x)'))
        d.update(kw)
        return d

    def run_floors(self, decisions, **kw):
        import contextlib
        import io
        dec = self.root / 'decisions.json'
        dec.write_text(json.dumps(dict(header='include/w.h', tree=None, decisions=decisions)))
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            V.record_floors(self.root, dec, None, **kw)
        rows = [json.loads(l) for l in (self.root / 'ledger/prototype_floors.jsonl').read_text().splitlines()]
        return {r['name']: r for r in rows}, out.getvalue()

    def test_every_site_agrees_the_row_is_dropped_with_its_proof(self):
        rows, out = self.run_floors([self.hold()], drop_unified=True)
        self.assertNotIn('pick', rows)
        self.assertIn('dropped floor pick: unified on the current tree by static proof: 2 declaration sites '
                      '(include/w.h:2, src/w/user.c:2) equal the one definition void pick(Body*, void*) '
                      '(src/w/pick.c:2)', out)
        self.assertIn('0 disagreeing, 0 unprototyped', out)
        self.assertIn('the row removed: {', out)

    def test_without_the_flag_nothing_is_dropped(self):
        rows, out = self.run_floors([self.hold()])
        self.assertEqual(rows['pick'], self.ROW)

    def test_one_disagreeing_site_is_refused(self):
        (self.root / 'src/w/user.c').write_text('#include "w.h"\nextern void pick(int, void *);\n')
        rows, out = self.run_floors([self.hold()], drop_unified=True)
        self.assertEqual(rows['pick'], self.ROW)
        self.assertIn('static drop refused pick: src/w/user.c:2 declares void pick(int, void*) (parameter 1)', out)

    def test_a_bare_declaration_is_refused(self):
        (self.root / 'src/w/user.c').write_text('#include "w.h"\nextern void pick();\n')
        rows, out = self.run_floors([self.hold()], drop_unified=True)
        self.assertEqual(rows['pick'], self.ROW)
        self.assertIn('static drop refused pick: src/w/user.c:2 declares void pick() (unprototyped)', out)

    def test_two_definitions_with_other_formals_are_refused(self):
        (self.root / 'src/w/copy.c').write_text('#include "w.h"\nvoid pick(int b, void *x) { }\n')
        rows, out = self.run_floors([self.hold()], drop_unified=True)
        self.assertEqual(rows['pick'], self.ROW)
        self.assertIn('static drop refused pick: 2 definitions', out)

    def test_another_hold_or_a_probed_name_does_not_take_the_static_path(self):
        rows, out = self.run_floors([self.hold(reason='no_owner')], drop_unified=True)
        self.assertEqual(rows['pick'], self.ROW)
        self.assertNotIn('static', out)
        rows, out = self.run_floors([self.hold(status='unified', floor_class=None, reason=None)], drop_unified=True)
        self.assertNotIn('pick', rows)                              # the probed verdict, as before
        self.assertIn('dropped floor pick: unified on the current tree\n', out)
        self.assertNotIn('static', out)

    def test_a_reviewed_row_needs_its_name_named(self):
        (self.root / 'ledger/prototype_floors.jsonl').write_text(
            json.dumps(dict(self.ROW, reason='reviewed text'), sort_keys=True) + '\n')
        rows, out = self.run_floors([self.hold()], drop_unified=True)
        self.assertIn('pick', rows)
        self.assertIn('kept reviewed floor pick (reason): the solver says unified by static proof', out)
        rows, out = self.run_floors([self.hold()], drop_unified=True, replace_reviewed={'pick'})
        self.assertNotIn('pick', rows)

class AlignParameters(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        for directory in ('src', 'include', 'ledger'):
            (self.root / directory).mkdir()
        proto = 'int visit(struct Entry *record, struct Entry *other)'
        (self.root / 'src/main.c').write_text('struct Entry;\n' + proto + ' { return 0; }\n')
        self.header = self.root / 'include/local.h'
        self.original = 'extern int visit(void *a, void *b);\n'
        self.header.write_text(self.original)
        key = (('s32', 0, 'int'), [('struct Entry', 1, 'ptr')] * 2, False)
        self.decision = dict(name='visit', status='unified', choice='D',
                             definition=dict(path='src/main.c', proto=proto, key=key))

    def check(self, apply=True):
        return V.align_parameters(self.root, [self.decision], apply)[0]['reason']

    def test_preview_apply_and_repeat(self):
        self.assertEqual(self.check(False), '')
        self.assertEqual(self.header.read_text(), self.original)
        self.assertEqual(self.check(), '')
        self.assertEqual(self.header.read_text(), 'struct Entry;\nextern int visit(struct Entry *a, struct Entry *b);\n')
        self.assertEqual(self.check(), 'already_agrees')

    def test_repeat_after_another_parameter_is_consistently_retyped(self):
        self.assertEqual(self.check(), '')
        source = self.root / 'src/main.c'
        source.write_text(source.read_text().replace('struct Entry *other', 'int other'))
        self.assertEqual(self.check(), 'definition_changed')
        changed = self.header.read_text().replace('struct Entry *b', 'int b')
        self.header.write_text(changed)
        self.assertEqual(self.check(), 'already_agrees')
        self.assertEqual(self.header.read_text(), changed)

    def test_changed_definition_or_reviewed_floor_is_held(self):
        (self.root / V.FLOORS).write_text('{"name":"visit"}\n')
        self.assertEqual(self.check(), 'recorded_floor')
        (self.root / V.FLOORS).unlink()
        (self.root / 'src/main.c').write_text('int visit(int a, int b) { return a; }\n')
        self.assertEqual(self.check(), 'definition_changed')
        self.assertEqual(self.header.read_text(), self.original)

    def test_only_identical_repeated_prototypes_are_edited_together(self):
        self.header.write_text(self.original + self.original.replace('void *a', 'struct Entry *a'))
        self.assertIn('ambiguous_site', self.check())
        self.header.write_text(self.original * 2)
        self.assertEqual(self.check(), '')
        self.assertEqual(self.header.read_text().count('struct Entry *a'), 2)
        self.assertEqual(self.header.read_text().count('struct Entry;'), 1)

    def test_opaque_definition_preserves_typed_declaration(self):
        proto = 'int visit(void *record, void *other)'
        (self.root / 'src/main.c').write_text(proto + ' { return 0; }\n')
        self.decision['definition'].update(
            proto=proto, key=(('s32', 0, 'int'), [('void', 1, 'ptr')] * 2, False))
        typed = 'extern int visit(unsigned char *record, void *other);\n'
        self.header.write_text(typed)
        self.assertIn('pointer_kind', self.check())
        self.assertEqual(self.header.read_text(), typed)

    def test_refusal_at_one_site_preserves_the_whole_set(self):
        other = self.root / 'src/other.c'
        for arg in ('int', 'struct Other *'):
            other.write_text('extern int visit(%s, void *);\n' % arg)
            self.assertIn('pointer_kind', self.check())
            self.assertEqual(self.header.read_text(), self.original)
        other.write_text('void caller(void) { extern int visit(void *, void *); }\n')
        self.assertIn('ambiguous_site', self.check())
        self.assertEqual(self.header.read_text(), self.original)
        self.decision['status'] = 'refused'
        self.assertEqual(self.check(), 'no_definition_consensus')


if __name__ == '__main__':
    unittest.main()
