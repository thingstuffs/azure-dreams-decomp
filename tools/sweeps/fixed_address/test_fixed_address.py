"""Unit tests of tools/sweeps/fixed_address/fixed_address.py (python3 -m pytest tools/sweeps/fixed_address -q, or
python3 -m unittest tools.sweeps.fixed_address.test_fixed_address)."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fixed_address  # noqa: E402


def test_find_casts_forms():
    c = fixed_address.find_casts('    page = (u8 *)0x800E0000;')
    assert c and c[0][2] == 'u8 *' and c[0][3] == 0x800E0000
    assert fixed_address.find_casts('x = (DungeonGlobalStatus *)(-0x400);')[0][3] == -0x400
    assert fixed_address.find_casts('e = (u32 *)(unsigned long)0x80010080;')[0][3] == 0x80010080
    assert fixed_address.find_casts('t = (u8 *)0x80010000U;')[0][3] == 0x80010000
    assert fixed_address.find_casts('q = (void *) 0x40E020;')[0][3] == 0x40E020


def test_site_form():
    t = 'void f(void) { p = (u8 *)0x80080000; x = *(s32 *)0x80701FB8; ((T *)0x800E0000)->a = 1; g((void *)1); }'
    for lit, want in (('0x80080000', 'assign'), ('0x80701FB8', 'deref'), ('0x800E0000', 'arrow'), ('1)', 'other')):
        i = t.index(lit)
        cs = t.rfind('(', 0, t.rfind(')', 0, i) + 1)
        cs = t.rfind('(', 0, i - 1)
        while t[cs + 1] == '(':
            cs += 1
        m = [c for c in fixed_address.find_casts(t) if t[c[0]:c[1]].endswith(lit.rstrip(')'))]
        s, e = m[0][0], m[0][1]
        assert fixed_address.site_form(t, s, e)[0] == want, lit


def test_norm_and_compatible():
    assert fixed_address.norm_type('unsigned char *') == 'u8 *'
    assert fixed_address.norm_type('struct Foo *') == 'Foo *'
    assert fixed_address.compatible('s32', 'int')
    assert not fixed_address.compatible('u8 *', 'void *')          # a void * view feeds a typed destination
    assert fixed_address.compatible('void *', 'Foo *')
    assert fixed_address.decl_type('DevkitFlagState [3] *') == 'DevkitFlagState *[]'


def test_region():
    assert fixed_address.region(0x80010238) == 'game_state'
    assert fixed_address.region(0x80080000) == 'ram'
    assert fixed_address.region(0xA0700F40) == 'uncached_alias'
    assert fixed_address.region(0x1F800000) == 'scratch_pad'
    assert fixed_address.region(-0x400) == 'not_address'


def test_remove_statement_whole_line():
    t = 'a;\n    p = (u8 *)0x1;\n    b;\n'
    s = t.index(';') + 1
    e = t.index(';', s) + 1
    assert fixed_address.remove_statement(t, s, e) == 'a;\n    b;\n'


def test_apply_file_strips_wrapping_parens_not_call_parens():
    t = 'x = (*(V **)0xA0700F5C)->value; f(*(s32 *)0x1);'
    a = t.index('*(V')
    b = t.index('0xA0700F5C') + len('0xA0700F5C')
    out = fixed_address.apply_file(t, [[a, b, 'D_A0700F5C']], None)
    assert out.startswith('x = D_A0700F5C->value;')
    c = t.index('*(s32')
    d = t.index('0x1)') + 3
    out = fixed_address.apply_file(t, [[c, d, 'D_00000001']], None)
    assert out.endswith('f(D_00000001);')


def test_normalise_literal_vs_symbol():
    names = {'dungeon_floor_flags': {0x800E296C}}
    assert fixed_address.normalise('\tlw\t$2,-2140135496', {})[0] == fixed_address.normalise('\tlw\t$2,D_80701FB8', names)[0]
    assert fixed_address.normalise('\tli\t$14,-2146566144\t\t\t# 0x800e0000', {})[0] == \
        fixed_address.normalise('\tlui\t$14,%hi(D_800DCF58) # high', {})[0]
    assert fixed_address.normalise('\tlbu\t$2,-12456($14)', {})[0] == fixed_address.normalise('\tlbu\t$2,%lo(D_800DCF58)($14)', {})[0]
    assert fixed_address.normalise('\tsw\t$3,-2146555540', {})[0] == fixed_address.normalise('\tsw\t$3,dungeon_floor_flags', names)[0]
    # a la of a symbol is two instructions; li of the page is one: never equal
    assert fixed_address.normalise('\tla\t$2,D_800E0000', {})[0] != fixed_address.normalise('\tli\t$2,-2146566144', {})[0]


def test_compare_streams_refuses_shape_change():
    b = '\tli\t$2,-2146566144\n\tlw\t$3,10604($2)\n'
    a = '\tlui\t$2,%hi(D_800E296C)\n\tlw\t$3,%lo(D_800E296C)($2)\n'
    assert len(fixed_address.compare_streams(b, a, {}, {})) == 2
    try:
        fixed_address.compare_streams(b, a + '\tnop\n', {}, {})
    except ValueError:
        pass
    else:
        raise AssertionError('line count change accepted')
    try:
        fixed_address.compare_streams('\tlw\t$3,10604($2)\n', '\tlw\t$4,10604($2)\n', {}, {})
    except ValueError:
        pass
    else:
        raise AssertionError('register change accepted')


def test_bytes_rows_code_shape_only(tmp_path):
    cols = ['group', 'file', 'function', 'line', 'cls', 'local', 'spellings', 'site_text', 'addresses', 'literal']
    wl = [dict(group='g1', file='a.c', function='f', line='3', cls='name_existing', local='p',
               spellings='obj.m@0x80080000', site_text='p = (T *)0x80080000;', addresses='0x800814A0',
               literal='0x80080000'),
          dict(group='g2', file='b.c', function='g', line='9', cls='game_state_member', local='',
               spellings='GAME_STATE->x@0x80013714', site_text='*(u16 *)0x80013714', addresses='0x80013714',
               literal='0x80013714'),
          dict(group='g3', file='a.c', function='f', line='5', cls='hold', local='', spellings='',
               site_text='q = (T *)0x80080000;', addresses='', literal='0x80080000')]
    fixed_address.write_tsv(tmp_path / 'worklist.tsv', wl, cols)
    fixed_address.write_tsv(tmp_path / 'refused.tsv',
                  [dict(group='g1', commit='c1', tu='a.c', diff_class='code_shape', detail='1 line more', files='a.c'),
                   dict(group='g2', commit='c2', tu='b.c', diff_class='compile_error', detail='undeclared',
                        files='b.c')], fixed_address.REFUSED_FIELDS)
    rows = fixed_address.bytes_rows(tmp_path / 'refused.tsv', tmp_path / 'worklist.tsv', tmp_path, 'd', 't')
    assert [(r['file'], r['plain_spelling']) for r in rows] == [('a.c', 'obj.m (page local dropped)')]


def test_remove_statement_keeps_leading_comment():
    text = 'int f(void) {\n    int a;\n    /* note */\n    p = (u8 *)0x80010000;\n    return a;\n}\n'
    s = text.index('\n    /* note */')
    e = text.index(';', text.index('p = ')) + 1
    out = fixed_address.remove_statement(text, s + 1, e)
    assert '/* note */' in out and 'p = ' not in out


def test_sched2_function_prologue_order():
    asm = ('\nfunc_80000000:\n\taddu\t$sp,$sp,-24\n\tli\t$3,-2147418112\t\t\t# 0x80010000\n'
           '\tsw\t$31,16($sp)\n\tlhu\t$2,14100($3)\n$L2:\n\tlw\t$4,4($3)\n\tj\t$31\n\t.end\tfunc_80000000\n')
    r = fixed_address.sched2_function(asm, ['func_80000000'], 0x80010000)
    assert r['result'].startswith('r118 shape') and r['page_ops'] == 2
    two = asm.replace('\tlhu\t$2,14100($3)\n', '\tlhu\t$2,14100($3)\n\tsw\t$16,20($sp)\n')
    assert fixed_address.sched2_function(two, ['func_80000000'], 0x80010000)['result'].startswith('partial')
    asm2 = asm.replace('\tsw\t$31,16($sp)\n', '')
    assert fixed_address.sched2_function(asm2, ['func_80000000'], 0x80010000)['result'].startswith('does not apply: no prologue saves')
    own = asm.replace('$3,', '$16,').replace('($3)', '($16)').replace('\tsw\t$31,16($sp)\n', '\tsw\t$31,16($sp)\n\tsw\t$16,20($sp)\n')
    assert fixed_address.sched2_function(own, ['func_80000000'], 0x80010000)['result'].startswith('confounded')


def test_sentinels_spec(tmp_path):
    import subprocess as sp
    root = tmp_path
    (root / 'include').mkdir()
    (root / 'src').mkdir()
    (root / 'include/h.h').write_text('#ifndef H_H\n#define H_H\n\n#endif\n')
    (root / 'src/a.c').write_text('void *f(void) { return (void *)1; }\n')
    spec = root / 'spec.tsv'
    spec.write_text('family\theader\tmacro\tdefinition\tcomment\tanchor\tfile\told\tnew\tcount\n'
                    'none\tinclude/h.h\tNONE_VALUE\t((void *)1)\tnone\t\tsrc/a.c\treturn (void *)1;\t'
                    'return NONE_VALUE;\t1\n')
    sp.run(['git', 'init', '-q', str(root)], check=True)
    sp.run(['git', '-C', str(root), 'add', '.'], check=True)
    sp.run(['git', '-C', str(root), '-c', 'user.name=t', '-c', 'user.email=t@t', 'commit', '-qm', 'x'], check=True)
    rc, applied = fixed_address.sentinels(root, spec)
    assert rc == 0 and len(applied) == 1
    assert '#define NONE_VALUE ((void *)1)' in (root / 'include/h.h').read_text()
    assert 'return NONE_VALUE;' in (root / 'src/a.c').read_text()
    rc, applied = fixed_address.sentinels(root, spec)
    assert rc == 0 and applied == []


def test_relabel_local_is_order_isomorphic():
    a = 'beq\t$2,$0,$L12\n$L12:\n\tj\t$L9\n'
    b = 'beq\t$2,$0,$L13\n$L13:\n\tj\t$L10\n'
    assert fixed_address.relabel_local(a) == fixed_address.relabel_local(b)
    c = 'beq\t$2,$0,$L13\n$L10:\n\tj\t$L13\n'
    assert fixed_address.relabel_local(a) != fixed_address.relabel_local(c)


# The same tests for `python3 -m unittest` (the preflight runs each changed tool's tests that way): one TestCase
# method per module-level test function; a tmp_path argument gets a fresh temporary directory.
import tempfile  # noqa: E402
import unittest  # noqa: E402


class FixedAddressTests(unittest.TestCase):
    pass


def _as_method(fn):
    if 'tmp_path' in fn.__code__.co_varnames[:fn.__code__.co_argcount]:
        def method(self):
            with tempfile.TemporaryDirectory() as d:
                fn(Path(d))
    else:
        def method(self):
            fn()
    method.__name__ = fn.__name__
    return method


for _name, _fn in list(globals().items()):
    if _name.startswith('test_') and callable(_fn):
        setattr(FixedAddressTests, _name, _as_method(_fn))


if __name__ == '__main__':
    unittest.main()
