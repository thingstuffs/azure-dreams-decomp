"""Generated-view blocker census over synthetic facts and layouts (no clang)."""
import gzip
import json
from pathlib import Path
import tempfile
import unittest

from tools.typing import view_blockers as V


class FakeTypes:
    typedefs = {'u8': 'unsigned char', 's8': 'signed char', 'u16': 'unsigned short', 's16': 'short',
                'u32': 'unsigned int', 's32': 'int'}

    def __init__(self):
        self.layouts = {'Inner': {'size': 4}}

    def resolve(self, t):
        t = t.strip()
        if t.endswith('*'):
            return self.resolve(t[:-1].strip()) + '*'
        if t.endswith(']'):
            base, n = t[:-1].split('[')
            return self.resolve(base) + '[' + n + ']'
        if t.startswith(('struct ', 'union ')):
            return 'rec:' + t.split(' ', 1)[1]
        return self.typedefs.get(t, t)

    def size(self, t):
        r = self.resolve(t)
        return {'unsigned char': 1, 'signed char': 1, 'unsigned short': 2, 'short': 2, 'unsigned int': 4,
                'int': 4}.get(r, 4)

    def sign(self, t):
        r = self.resolve(t)
        return 'u' if r.startswith('unsigned') else 's'


DUMP = """
*** Dumping AST Record Layout
         0 | struct Body
         0 |   u16 timer
         2 |   s16 phase
         4 |   struct Inner inner
         4 |     union U u
         4 |       s32 word
         4 |       u8[4] bytes
         8 |   void * owner
        12 |   u8[4] pad_0C
           | [sizeof=16, align=4]
"""


def lay(leaves, size, name, file='include/dungeon/a.h', strong=False):
    return {'size': size, 'leaves': leaves, 'name': name, 'file': file, 'strong': strong}


BODY = lay([[0, 2, 'u', 1, 'timer'], [2, 2, 's', 1, 'phase'], [4, 4, 's', 1, 'inner.u.word'],
            [4, 1, 'u', 4, 'inner.u.bytes'], [8, 4, 'p', 1, 'owner'], [12, 1, 'u', 4, 'pad_0C']], 16, 'Body')


def fn(name, file='src/dungeon/a.c', params=(('void *', 'void*'),), casts=(), sites=()):
    return {'file': file, 'func': name, 'tu': file, 'line': 1, 'stores': [], 'calls': [], 'returns': [],
            'typed': [], 'casts': list(casts), 'sites': list(sites),
            'params': [{'name': 'p%d' % i, 'type': t, 'canon': c} for i, (t, c) in enumerate(params)]}


def cast(target, root, delta=0, opnd='void*', gen=True, name=None):
    return {'line': 3, 'target': target, 'name': name or target.rsplit(':', 1)[-1], 'strong': False, 'gen': gen,
            'ref': [root, delta], 'opnd': opnd, 'macro': False}


class LeafLayouts(unittest.TestCase):
    def test_nested_and_padding(self):
        out = V.leaf_layouts(DUMP, FakeTypes())
        body = out['Body']
        self.assertEqual(body['size'], 16)
        paths = {l[4]: l for l in body['leaves']}
        self.assertEqual(paths['timer'][:3], [0, 2, 'u'])
        self.assertEqual(paths['inner.u.word'][:3], [4, 4, 's'])
        self.assertEqual(paths['inner.u.bytes'][:4], [4, 1, 'u', 4])
        self.assertEqual(paths['owner'][2], 'p')
        self.assertNotIn('inner', paths)       # not a leaf


class Compare(unittest.TestCase):
    def test_ready(self):
        view = lay([[0, 2, 'u', 1, 'unk_00'], [8, 4, 'p', 1, 'unk_08'], [5, 1, 'u', 1, 'unk_05']], 12, 'S_80001001_0')
        self.assertEqual(V.compare(view, BODY, 0), [])

    def test_missing_beyond_sign_width(self):
        view = lay([[12, 4, 's', 1, 'unk_0C'], [16, 2, 's', 1, 'unk_10'], [0, 2, 's', 1, 'unk_00'],
                    [2, 1, 'u', 1, 'unk_02'], [4, 3, 'u', 1, 'pad_04']], 18, 'S_80001001_0')
        issues = {(b, d['off']): d for b, d in V.compare(view, BODY, 0)}
        self.assertIn(('missing_member', 12), issues)
        self.assertIn(('beyond_record', 16), issues)
        self.assertEqual(issues[('type_disagrees', 0)]['sub'], 'sign')
        self.assertEqual(issues[('type_disagrees', 2)]['sub'], 'width')
        self.assertEqual(len(issues), 4)            # the pad_ leaf is never a use

    def test_shift(self):
        view = lay([[0, 4, 'p', 1, 'unk_00']], 4, 'S_80001001_1')
        self.assertEqual(V.compare(view, BODY, 8), [])


class CompareUses(unittest.TestCase):
    def test_store_accepts_the_other_integer_sign_at_the_same_width(self):
        view = lay([[0, 2, 's', 1, 'slot']], 2, 'ValueView')
        self.assertEqual(V.compare(view, BODY, 0, {'slot'}, {'slot'}), [])
        self.assertEqual(V.compare(view, BODY, 0, {'slot'})[0][1]['sub'], 'sign')
        self.assertEqual(V.compare(view, BODY, 4, {'slot'}, {'slot'})[0][0], 'type_disagrees')

    def test_used_members_only_and_sign_view_leaf(self):
        view = lay([[0, 2, 'u', 1, 'unk_00'], [12, 4, 's', 1, 'unk_0C']], 16, 'S_80001001_0')
        self.assertEqual(V.compare(view, BODY, 0, {'unk_00'}), [])
        rec = lay([[0, 4, 's', 1, 'x.v'], [0, 2, 'u', 1, 'x.w.frac'], [0, 2, 'u', 1, 'x.unsigned_parts.lo']], 4, 'P')
        v2 = lay([[0, 2, 'u', 1, 'unk_00']], 2, 'S_80001001_1')
        self.assertEqual([i[0] for i in V.compare(v2, rec, 0)], [])
        rec2 = lay([[0, 2, 's', 1, 'x.w.frac'], [0, 2, 'u', 1, 'x.unsigned_parts.lo']], 4, 'P2')
        self.assertEqual([i[0] for i in V.compare(v2, rec2, 0)], ['alt'])


class Classify(unittest.TestCase):
    def build(self, funcs, layouts, kinds=None, installs=None):
        td = tempfile.mkdtemp()
        with gzip.open(Path(td) / 'facts.jsonl.gz', 'wt') as fh:
            for f in funcs:
                fh.write(json.dumps(f) + '\n')
        with gzip.open(Path(td) / 'layouts.json.gz', 'wt') as fh:
            json.dump(layouts, fh)
        if kinds is not None:
            (Path(td) / 'kinds.json').write_text(json.dumps({'kinds': kinds}))
        if installs is not None:
            (Path(td) / 'installs.json').write_text(json.dumps(installs))
        return V.Census(td, ['src/dungeon', 'include/dungeon'])

    def test_kind_callback_and_record(self):
        vid = 'src/dungeon/a.c:S_80001001_0'
        view = lay([[0, 2, 'u', 1, 'unk_00'], [12, 4, 's', 1, 'unk_0C']], 16, 'S_80001001_0', file='src/dungeon/a.c')
        funcs = [fn('update_a', casts=[cast(vid, 'p:update_a:0'), cast(vid, 'p:update_a:0')]),
                 fn('update_b', params=(('Body *', 'rec:Body*'),))]
        kinds = [{'kind': 'k1', 'callbacks': [{'func': 'update_a', 'file': 'src/dungeon/a.c'},
                                              {'func': 'update_b', 'file': 'src/dungeon/a.c'}]}]
        rows = {r['view']: r for r in self.build(funcs, {vid: view, 'include/dungeon/a.h:Body': BODY},
                                                 kinds, []).run()}
        r = rows['S_80001001_0']
        self.assertEqual((r['object'], r['record'], r['blocker'], r['casts']), ('kind:k1', 'Body', 'missing_member', 2))
        ub = V.unblockers(list(rows.values()))
        self.assertEqual(ub[0]['class'], 'missing_member')
        self.assertEqual(ub[0]['key'], 'Body|0xC|s4')

    def test_typed_operand_ready_and_unused(self):
        vid = 'include/dungeon/a.h:S_80001002_0'
        view = lay([[2, 2, 's', 1, 'unk_02']], 4, 'S_80001002_0')
        unused = lay([[0, 4, 's', 1, 'unk_00']], 4, 'S_80001003_0')
        funcs = [fn('f', casts=[cast(vid, 'p:f:0', opnd='rec:Body*')])]
        rows = {r['view']: r for r in self.build(funcs, {vid: view, 'include/dungeon/a.h:S_80001003_0': unused,
                                                         'include/dungeon/a.h:Body': BODY}).run()}
        self.assertEqual((rows['S_80001002_0']['record'], rows['S_80001002_0']['blocker']), ('Body', 'ready'))
        self.assertEqual(rows['S_80001003_0']['blocker'], 'unused')

    def test_allocation_no_record_and_unknown(self):
        vid = 'src/dungeon/a.c:S_80001004_0'
        uid = 'src/dungeon/a.c:S_80001005_0'
        view = lay([[0, 4, 's', 1, 'unk_00']], 4, 'S_80001004_0', file='src/dungeon/a.c')
        uv = lay([[0, 4, 's', 1, 'unk_00']], 4, 'S_80001005_0', file='src/dungeon/a.c')
        funcs = [fn('create', casts=[cast(vid, 'c:1:allocate_list_node', 0x20)]),
                 fn('g', casts=[cast(uid, 'v:x:1')]),
                 fn('upd')]
        kinds = [{'kind': 'k2', 'callbacks': [{'func': 'upd', 'file': 'src/dungeon/a.c'}]}]
        installs = [{'func': 'create', 'file': 'src/dungeon/a.c', 'line': 4, 'node': ['c:1:allocate_list_node', 0],
                     'role': 'update', 'cb': 'upd', 'via': 'store'}]
        rows = {r['view']: r for r in self.build(funcs, {vid: view, uid: uv}, kinds, installs).run()}
        self.assertEqual((rows['S_80001004_0']['object'], rows['S_80001004_0']['blocker']), ('kind:k2', 'no_record'))
        self.assertEqual(rows['S_80001005_0']['blocker'], 'identity_unknown')

    def test_two_objects(self):
        vid = 'src/dungeon/a.c:S_80001006_0'
        view = lay([[0, 2, 'u', 1, 'unk_00']], 2, 'S_80001006_0', file='src/dungeon/a.c')
        other = lay([[0, 2, 'u', 1, 'flags']], 4, 'Other')
        funcs = [fn('f', casts=[cast(vid, 'p:f:0', opnd='rec:Body*'), cast(vid, 'p:f:1', opnd='rec:Other*')])]
        rows = {r['view']: r for r in self.build(funcs, {vid: view, 'include/dungeon/a.h:Body': BODY,
                                                         'include/dungeon/a.h:Other': other}).run()}
        self.assertEqual(rows['S_80001006_0']['blocker'], 'two_objects')


    def test_header_shift_caller_and_global(self):
        hdr = lay([[0, 4, 'p', 1, 'next'], [16, 4, 'p', 1, 'update_callback'], [30, 2, 'u', 1, 'flags']], 32,
                  'ObjectNodeHeader', file='include/shared/object_node.h', strong=True)
        hid = 'src/dungeon/a.c:S_80001007_0'
        hv = lay([[0, 2, 'u', 1, 'unk_00']], 2, 'S_80001007_0', file='src/dungeon/a.c')
        cid = 'src/dungeon/a.c:S_80001008_0'
        cv = lay([[2, 2, 's', 1, 'unk_02']], 4, 'S_80001008_0', file='src/dungeon/a.c')
        gid = 'src/dungeon/a.c:S_80001009_0'
        gv = lay([[8, 4, 'p', 1, 'unk_08']], 12, 'S_80001009_0', file='src/dungeon/a.c')
        funcs = [fn('f', params=(('Body *', 'rec:Body*'),), casts=[cast(hid, 'p:f:0', -2)],
                    sites=[]),
                 fn('helper', casts=[cast(cid, 'p:helper:0')]),
                 fn('caller', params=(('Body *', 'rec:Body*'),)),
                 fn('g', casts=[cast(gid, 'g:the_body')])]
        funcs[2]['calls'] = [{'line': 9, 'callee': 'helper', 'res': 'c:9:helper', 'args': [['p:caller:0', 0]],
                              'consts': []}]
        hv['file'] = 'src/dungeon/a.c'
        c = self.build(funcs, {'src/dungeon/a.c:S_80001007_0': hv, cid: cv, gid: gv,
                               'include/dungeon/a.h:Body': BODY, 'include/shared/object_node.h:ObjectNodeHeader': hdr})
        c.global_types = {'the_body': 'rec:Body'}
        rows = {r['view']: r for r in c.run()}
        self.assertEqual((rows['S_80001007_0']['record'], rows['S_80001007_0']['blocker']), ('ObjectNodeHeader', 'ready'))
        self.assertEqual((rows['S_80001008_0']['object'], rows['S_80001008_0']['blocker']), ('caller:type:Body', 'ready'))
        self.assertEqual((rows['S_80001009_0']['object'], rows['S_80001009_0']['blocker']), ('data:the_body', 'ready'))


def runtime_db(rows_kind, rows_arg, rows_def=()):
    import sqlite3
    path = Path(tempfile.mkdtemp()) / 'rt.sqlite3'
    db = sqlite3.connect(str(path))
    db.execute('CREATE TABLE kind(id TEXT, role TEXT, allocator TEXT, creator_file TEXT, creator TEXT, line INT, '
               'flags TEXT, size INT)')
    db.execute('CREATE TABLE argument(file TEXT, function TEXT, arg INT, calls INT, observations INT, '
               'heap_kinds INT, old_type TEXT, cells TEXT)')
    db.execute('CREATE TABLE definition(file TEXT, function TEXT, start INT, end INT, signature TEXT, params TEXT, '
               'addresses TEXT)')
    db.executemany('INSERT INTO kind VALUES (?,?,?,?,?,?,?,?)', rows_kind)
    db.executemany('INSERT INTO argument VALUES (?,?,?,1,1,1,"",?)', rows_arg)
    db.executemany('INSERT INTO definition VALUES (?,?,1,2,"",?,"")', rows_def)
    db.commit()
    db.close()
    return str(path)


class Roots(unittest.TestCase):
    def build(self, funcs, layouts, kinds, installs=(), runtime=None, roots=V.ROOTS):
        td = tempfile.mkdtemp()
        with gzip.open(Path(td) / 'facts.jsonl.gz', 'wt') as fh:
            for f in funcs:
                fh.write(json.dumps(f) + '\n')
        with gzip.open(Path(td) / 'layouts.json.gz', 'wt') as fh:
            json.dump(layouts, fh)
        (Path(td) / 'kinds.json').write_text(json.dumps({'kinds': kinds}))
        (Path(td) / 'installs.json').write_text(json.dumps(list(installs)))
        return V.Census(td, ['src/dungeon', 'include/dungeon'], runtime=runtime, roots=roots)

    def test_runtime_site_kind_and_two_kinds(self):
        vid = 'src/dungeon/a.c:S_80002001_0'
        wid = 'src/dungeon/a.c:S_80002002_0'
        view = lay([[0, 2, 'u', 1, 'unk_00']], 2, 'S_80002001_0', file='src/dungeon/a.c')
        wview = lay([[0, 2, 'u', 1, 'unk_00']], 2, 'S_80002002_0', file='src/dungeon/a.c')
        other = lay([[0, 2, 'u', 1, 'flags']], 4, 'Other')
        funcs = [fn('helper', casts=[cast(vid, 'p:helper:0')]), fn('shared', casts=[cast(wid, 'p:shared:0')]),
                 fn('upd_a', params=(('Body *', 'rec:Body*'),)), fn('upd_b', params=(('Other *', 'rec:Other*'),))]
        kinds = [{'kind': 'ka', 'callbacks': [{'func': 'upd_a', 'file': 'src/dungeon/a.c'}],
                  'creators': [{'func': 'make_a', 'lines': [10]}]},
                 {'kind': 'kb', 'callbacks': [{'func': 'upd_b', 'file': 'src/dungeon/a.c'}],
                  'creators': [{'func': 'make_b', 'lines': [20]}]}]
        db = runtime_db([('rk1', 'pool', 'allocate_list_node', 'src/dungeon/a.c', 'make_a', 11, '0x2', 292),
                         ('rk2', 'pool', 'allocate_list_node', 'src/dungeon/a.c', 'make_b', 20, '0x2', 292)],
                        [('src/dungeon/a.c', 'helper', 0, 'rk1+0x20=5'),
                         ('src/dungeon/a.c', 'shared', 0, 'rk1+0x20=5, rk2+0x20=2')])
        c = self.build(funcs, {vid: view, wid: wview, 'include/dungeon/a.h:Body': BODY,
                               'include/dungeon/a.h:Other': other}, kinds, runtime=V.Runtime([db]))
        rows = {r['view']: r for r in c.run()}
        self.assertEqual((rows['S_80002001_0']['record'], rows['S_80002001_0']['blocker']), ('Body', 'ready'))
        self.assertIn('runtime', rows['S_80002001_0']['detail']['evidence'])
        self.assertEqual(rows['S_80002002_0']['blocker'], 'two_objects')
        off = self.build(funcs, {vid: view, wid: wview, 'include/dungeon/a.h:Body': BODY}, kinds,
                         runtime=V.Runtime([db]), roots=())
        self.assertEqual({r['view']: r for r in off.run()}['S_80002001_0']['blocker'], 'identity_unknown')

    def test_header_member_below_body(self):
        hdr = lay([[0, 4, 'p', 1, 'next', 'struct ObjectNodeHeader *'],
                   [12, 4, 'p', 1, 'sprite', 'struct SpriteFrameState *'], [30, 2, 'u', 1, 'flags', 'u16']], 32,
                  'ObjectNodeHeader', file='include/shared/object_node.h', strong=True)
        sprite = lay([[0, 2, 's', 1, 'frame'], [4, 4, 'p', 1, 'table']], 8, 'SpriteFrameState')
        vid = 'src/dungeon/a.c:S_80002003_0'
        view = lay([[0, 2, 's', 1, 'unk_00']], 2, 'S_80002003_0', file='src/dungeon/a.c')
        funcs = [fn('f', params=(('Body *', 'rec:Body*'),), casts=[cast(vid, '*(p:f:0-20)')])]
        layouts = {vid: view, 'include/dungeon/a.h:Body': BODY, 'include/shared/object_node.h:ObjectNodeHeader': hdr,
                   'include/shared/sprite.h:SpriteFrameState': sprite}
        r = {r['view']: r for r in self.build(funcs, layouts, []).run()}['S_80002003_0']
        self.assertEqual((r['record'], r['blocker'], r['evidence']), ('SpriteFrameState', 'ready', ['header']))

    def test_flow_and_typed_local(self):
        vid = 'src/dungeon/a.c:S_80002004_0'
        view = lay([[2, 2, 's', 1, 'unk_02']], 4, 'S_80002004_0', file='src/dungeon/a.c')
        tid = 'src/dungeon/a.c:S_80002005_0'
        tview = lay([[0, 2, 'u', 1, 'unk_00']], 2, 'S_80002005_0', file='src/dungeon/a.c')
        f = fn('f', params=(('Body *', 'rec:Body*'),), casts=[cast(vid, 'v:x:1'), cast(tid, 't:Body*:v:b:2')])
        f['stores'] = [{'line': 2, 'lhs': ['v:x:1', 0], 'rhs': ['p:f:0', 0], 'text': 'x', 'const': None}]
        rows = {r['view']: r for r in self.build([f], {vid: view, tid: tview, 'include/dungeon/a.h:Body': BODY},
                                                 []).run()}
        self.assertEqual((rows['S_80002004_0']['record'], rows['S_80002004_0']['blocker']), ('Body', 'ready'))
        self.assertEqual((rows['S_80002005_0']['record'], rows['S_80002005_0']['blocker']), ('Body', 'ready'))

    def test_slot_type_names_parameter(self):
        holder = lay([[0, 4, 'p', 1, 'on_hit', 'void (*)(Body *, s32)']], 4, 'Holder')
        vid = 'src/dungeon/a.c:S_80002006_0'
        view = lay([[0, 2, 'u', 1, 'unk_00']], 2, 'S_80002006_0', file='src/dungeon/a.c')
        inst = fn('install', params=(('Holder *', 'rec:Holder*'),))
        inst['stores'] = [{'line': 3, 'lhs': ['p:install:0', 0], 'rhs': ['fn:hit', 0], 'text': 'h->on_hit',
                           'const': None}]
        funcs = [inst, fn('hit', casts=[cast(vid, 'p:hit:0')])]
        r = {r['view']: r for r in self.build(funcs, {vid: view, 'include/dungeon/a.h:Body': BODY,
                                                      'include/dungeon/a.h:Holder': holder}, []).run()}
        self.assertEqual((r['S_80002006_0']['record'], r['S_80002006_0']['evidence']), ('Body', ['slot']))


class ProjectedInventory(unittest.TestCase):
    def test_town_inputs_count_each_cast_site_once_per_view(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            universe = root / 'views.tsv'
            universe.write_text('unit\ttype:record\tmostly_pad_view\tsrc/town/a.c\t0\t0\tTinyView\n')
            casts = root / 'casts.tsv.gz'
            with gzip.open(casts, 'wt') as stream:
                stream.write('state\tfile\tclass\ttarget\toperand_type\n'
                             'NOT\tsrc/town/a.c\tgenerated_view\tstruct TinyView *\tTinyView *\n'
                             'NOT\tsrc/town/a.c\tgenerated_view\tvoid *\tTinyView *\n'
                             'NOT\tsrc/dungeon/a.c\tgenerated_view\tTinyView *\tvoid *\n')
            noncanon, counts, views = V.load_finish_line(None, ['src/town/'], [universe], casts)
            self.assertEqual(noncanon, {'TinyView'})
            self.assertEqual(counts, {'TinyView': 2})
            self.assertEqual(views, {('src/town/a.c', 'TinyView'): 'mostly_pad_view'})


class Prune(unittest.TestCase):
    def test_prune_only_definition_only_names(self):
        td = Path(tempfile.mkdtemp())
        (td / 'include/dungeon').mkdir(parents=True)
        (td / 'src/dungeon').mkdir(parents=True)
        (td / 'include/dungeon/a.h').write_text(
            '#include "x.h"\n\ntypedef struct S_80001000_0 {\n    u8 pad_00[4];\n    s16 unk_04;\n} S_80001000_0;\n\n'
            'typedef struct { u8 b; } S_80001000_1;\ntypedef struct S_80001000_2 {\n    s32 unk_00;\n} S_80001000_2;\n'
            'void f(S_80001000_2 *p);\n')
        (td / 'src/dungeon/a.c').write_text('/* S_80001000_1 mentioned */\n')
        deleted, kept = V.prune(td, ['S_80001000_0', 'S_80001000_1', 'S_80001000_2'], ['include/dungeon'], apply=True)
        self.assertEqual([d[0] for d in deleted], ['S_80001000_0'])
        self.assertEqual(sorted(k[0] for k in kept), ['S_80001000_1', 'S_80001000_2'])
        text = (td / 'include/dungeon/a.h').read_text()
        self.assertNotIn('S_80001000_0', text)
        self.assertIn('typedef struct { u8 b; } S_80001000_1;', text)
        self.assertIn('#include "x.h"\n\ntypedef struct { u8 b; }', text)


if __name__ == '__main__':
    unittest.main()
