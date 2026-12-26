"""A name of another program at the same address is found; the ways a name rightly reaches another place are not."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

TOOLS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TOOLS), str(TOOLS / 'lint')]
import wrong_program_refs as W                                                    # noqa: E402

SCENE, OTHER, LEVEL, BANK, BANK2 = 0x65B000, 0x48E000, 0x2A3000, 0x995000, 0x99B000


def row(container, foff, vma, size=0x20, source_row=None):
    out = dict(id='%s/func_%08X' % (container, foff + 0x80080000), container=container, func='func_%08X' % (foff + 0x80080000),
               true_name='func_%08X' % vma, size=size, foff=foff)
    if source_row:
        out['source_row'] = source_row
    return out


class WrongProgram(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory()
        cls.root = Path(cls.tmp.name)
        cls.rows, cls.layout, cls.names, cls.views = [], [], [], {}

        def image(name, foff, size, vma):
            cls.views[name] = dict(schema='azure-clean.linklist.v0', image=name, container=name.split('/')[0], foff=hex(foff),
                                   size=hex(size), vma=hex(vma), evidence='test', entries=[])

        def unit(view, foff, name, text, path, scope=''):
            v = cls.views[view]
            vma = foff - int(v['foff'], 16) + int(v['vma'], 16)
            r = row(v['container'], foff, vma)
            cls.rows.append(r)
            cls.layout.append(dict(id=r['id'], path=path))
            v['entries'].append(dict(row=r['id'], home=r['id'], tu=path, foff=hex(foff), vma=hex(vma), size=0x20, evidence='test'))
            cls.names.append(('0x%08X' % vma, 'func_%08X' % vma, name, path, scope))
            cls.write(path, text)
            return r['id']

        def copy(view, foff, home, path, **bindings):
            v = cls.views[view]
            vma = foff - int(v['foff'], 16) + int(v['vma'], 16)
            r = row(v['container'], foff, vma, source_row=home)
            cls.rows.append(r)
            v['entries'].append(dict(row=r['id'], home=home, tu=path, foff=hex(foff), vma=hex(vma), size=0x20, evidence='test', **bindings))

        image('town/scene_a', SCENE, 0x2000, 0x80016000)
        image('town/scene_b', OTHER, 0x2000, 0x80016000)
        image('dungeon/level', LEVEL, 0x2000, 0x80016000)
        image('town/engine', 0xB000, 0x8000, 0x80088760)
        image('dungeon/engine', 0xA3000, 0x8000, 0x80088760)
        image('dungeon/bank_995000', BANK, 0x2000, 0x80170800)
        image('dungeon/bank_99b000', BANK2, 0x2000, 0x8016A800)
        header = 'void clear_grid(void);\nvoid clear_fields(void);\nvoid town_step(void);\nvoid level_step(void);\nvoid act(void);\n#define STEP() level_step()\n'
        cls.write('include/all.h', header)
        # the two faults this check was written for
        unit('dungeon/level', LEVEL + 0x144C, 'clear_grid', 'void clear_grid(void) { }\n', 'src/dungeon/clear_grid.c')
        unit('dungeon/level', LEVEL + 0x1560, 'clear_fields', 'void clear_fields(void) { }\n', 'src/dungeon/clear_fields.c')
        unit('town/scene_a', SCENE + 0x144C, 'get_state_count', 'int get_state_count(void) { return 1; }\n', 'src/town/get_state_count.c')
        unit('town/scene_a', SCENE + 0x114, 'forward', '#include "all.h"\n\nvoid forward(void) { clear_grid(); }\n', 'src/town/forward.c')
        unit('town/scene_b', OTHER + 0x100, 'install', '#include "all.h"\nvoid (*callback)(void);\nvoid install(void) {\n    callback = clear_fields;\n}\n', 'src/town/install.c')
        # each container has its own engine at the same addresses
        unit('town/engine', 0xB100, 'town_step', 'void town_step(void) { }\n', 'src/town/town_step.c')
        unit('dungeon/engine', 0xA3100, 'level_step', 'void level_step(void) { }\n', 'src/dungeon/level_step.c')
        unit('town/scene_a', SCENE + 0x200, 'walk', '#include "all.h"\nvoid walk(void) { town_step(); }\n', 'src/town/walk.c')
        unit('town/scene_a', SCENE + 0x240, 'walk_wrong', '#include "all.h"\nvoid walk_wrong(void) { STEP(); }\n', 'src/town/walk_wrong.c')
        unit('dungeon/level', LEVEL + 0x200, 'crawl', '#include "all.h"\nvoid crawl(void) { level_step(); /* town_step */ }\n', 'src/dungeon/crawl.c')
        # one text in two banks: the copy reaches the routine of its own bank
        unit('dungeon/bank_995000', BANK + 0x400, 'act', 'void act(void) { }\n', 'src/dungeon/act.c')
        unit('dungeon/bank_99b000', BANK2 + 0x500, 'act_other', 'void act_other(void) { }\n', 'src/dungeon/act_other.c')
        home = unit('dungeon/bank_995000', BANK + 0x100, 'turn', '#include "all.h"\nvoid turn(void) { act(); }\n', 'src/dungeon/turn.c')
        copy('dungeon/bank_99b000', BANK2 + 0x100, home, 'src/dungeon/turn.c', bindings={'0x80170C00': '0x8016AD00'})
        # a native module is linked by its import list
        native = unit('town/scene_b', OTHER + 0x300, 'native', '#include "all.h"\nvoid native(void) { clear_grid(); }\n', 'src/town/native.c')
        unit('town/scene_b', OTHER + 0x700, 'local_grid', 'void local_grid(void) { }\n', 'src/town/local_grid.c')
        cls.write('config/overlays/modules.json', json.dumps(dict(modules=[dict(key='native', members=[dict(id=native)], imports=[
            dict(symbol='func_8001744C', vma=0x80016700)])])))
        cls.write('config/overlays/module_placements.json', json.dumps(dict(placements=[])))
        # a recorded copy link: the name reaches the copy in the caller's own image
        shared = unit('town/scene_b', OTHER + 0x900, 'shared', 'void shared(void) { }\n', 'src/town/shared.c')
        copy('town/scene_a', SCENE + 0x940, shared, 'src/town/shared.c')
        unit('town/scene_a', SCENE + 0x900, 'other_there', 'void other_there(void) { }\n', 'src/town/other_there.c')
        for foff, name in ((SCENE + 0x300, 'linked'), (SCENE + 0x340, 'unlinked')):
            caller = unit('town/scene_a', foff, name, '#include "all.h"\nvoid %s(void) { shared(); }\n' % name, 'src/town/%s.c' % name)
            if name == 'linked':
                cls.write('config/link/copy_links.json', json.dumps(dict(schema='azure-clean.copy-links.v1', units={caller: {
                    'func_80016900': dict(copy='func_80016940', source='src/town/shared.c')}})))
        # a program linked for another build keeps its own addresses
        unit('town/scene_a', SCENE + 0x1000, 'stale', '#include "all.h"\nvoid stale(void) { clear_grid(); }\n', 'src/town/stale.c')
        cls.write('include/town/stale_imports.h', '/* foreign-program: town 0x%X-0x%X */\n' % (SCENE + 0x1000, SCENE + 0x1100))
        for name, view in cls.views.items():
            view['entries'].sort(key=lambda e: int(e['foff'], 16))
            cls.write('config/link/%s.json' % name, json.dumps(view))
        cls.write('config/names.tsv', ''.join('\t'.join(n).rstrip('\t') + '\n' for n in cls.names))
        cls.write('ledger/rows.jsonl', ''.join(json.dumps(r) + '\n' for r in cls.rows))
        cls.write('ledger/layout.jsonl', ''.join(json.dumps(r) + '\n' for r in cls.layout))
        cls.checker = W.Checker(cls.root)

    @classmethod
    def tearDownClass(cls):
        cls.tmp.cleanup()

    @classmethod
    def write(cls, path, text):
        path = cls.root / path
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def found(self, path, *grades):
        return [(r['line'], r['symbol'], r['kind'], r['right_owner']) for r in self.checker.check(path) if r['grade'] in (grades or ('sure', 'likely'))]

    def test_call_of_a_routine_of_the_other_program(self):
        self.assertEqual(self.found('src/town/forward.c', 'sure'), [(3, 'clear_grid', 'call', 'get_state_count (src/town/get_state_count.c)')])

    def test_routine_name_where_the_image_has_data(self):
        self.assertEqual(self.found('src/town/install.c', 'sure'), [(4, 'clear_fields', 'value', 'data')])

    def test_each_container_has_its_own_engine(self):
        self.assertEqual(self.found('src/town/walk.c') + self.found('src/dungeon/crawl.c'), [])

    def test_name_inside_a_macro(self):
        self.assertEqual(self.found('src/town/walk_wrong.c', 'sure'), [(2, 'level_step', 'value', 'town_step (src/town/town_step.c)')])

    def test_copy_in_another_bank_is_no_fault(self):
        self.assertEqual(self.found('src/dungeon/turn.c'), [])
        self.assertEqual([x[1] for x in self.found('src/dungeon/turn.c', 'copy')], ['act'])

    def test_module_import_decides_the_address(self):
        self.assertEqual([x[3] for x in self.found('src/town/native.c')], ['local_grid (src/town/local_grid.c)'])

    def test_copy_link_decides_the_address(self):
        self.assertEqual(self.found('src/town/linked.c'), [])
        self.assertEqual([x[3] for x in self.found('src/town/unlinked.c', 'sure')], ['other_there (src/town/other_there.c)'])

    def test_foreign_program_is_left_out(self):
        self.assertEqual(self.found('src/town/stale.c'), [])

    def run_tool(self, *arguments):
        return subprocess.run([sys.executable, '-B', str(TOOLS / 'lint/wrong_program_refs.py'), '--root', str(self.root), *arguments],
                              capture_output=True, text=True)

    def test_exit_codes_and_known_rows(self):
        bad = self.run_tool('src/town/forward.c')
        self.assertEqual((bad.returncode, bad.stdout.count('WRONG PROGRAM')), (1, 1), bad.stderr)
        self.assertEqual(self.run_tool('src/town/walk.c').returncode, 0)
        known = self.root / 'known.tsv'
        known.write_text('source\tsymbol\treason\nsrc/town/forward.c\tclear_grid\tread\n')
        self.assertEqual(self.run_tool('src/town/forward.c', '--known', str(known)).returncode, 0)
        known.write_text('source\tsymbol\treason\nsrc/town/forward.c\tclear_grid\t\n')
        self.assertEqual(self.run_tool('src/town/forward.c', '--known', str(known)).returncode, 1)
        self.assertEqual(self.run_tool('src/town/forward.c', '--known', str(self.root / 'absent')).returncode, 2)

        self.assertEqual(self.run_tool('src/town/absent.c').returncode, 2)

    def test_the_table_of_the_tree_and_its_old_rows(self):
        table, head = self.root / W.KNOWN, 'source\tsymbol\treason\n'
        table.parent.mkdir(parents=True, exist_ok=True)
        self.addCleanup(table.unlink)

        def said(rows, *arguments):
            table.write_text(head + rows)
            out = self.run_tool(*arguments)
            return out.returncode, [l.split(', but ')[1] for l in out.stdout.splitlines() if l.startswith('WRONG PROGRAM list: ')]
        good = 'src/town/forward.c\tclear_grid\tread\n'
        self.assertEqual(said(good, 'src/town/forward.c'), (0, []))
        self.assertEqual(said(good, 'src/town/walk.c'), (0, []))                                # not looked at, still there
        self.assertEqual(said(good + 'src/town/absent.c\tclear_grid\tread\n', 'src/town/walk.c'), (1, ['there is no such source: take the row out']))
        self.assertEqual(said(good + 'src/town/walk.c\tclear_grid\tread\n', 'src/town/forward.c'), (1, ['the source does not use the name: take the row out']))
        self.assertEqual(said('src/town/walk.c\ttown_step\tread\n', 'src/town/walk.c'), (1, ['the place is no finding any more: take the row out']))

    def test_a_name_in_a_comment_is_no_use(self):
        self.assertEqual(W.gone([('a.c', 'work')], lambda path: '/* work */ int x;'), {('a.c', 'work'): 'the source does not use the name'})
        self.assertEqual(W.gone([('a.c', 'work')], lambda path: 'work();'), {})

    def test_base_takes_changed_sources_and_users_of_a_changed_name(self):
        git = lambda *a: subprocess.run(['git', '-C', str(self.root), '-c', 'user.name=t', '-c', 'user.email=t@t', *a], check=True, capture_output=True)
        git('init', '-q')
        git('add', '-A')
        git('commit', '-qm', 'base')
        self.assertEqual(self.run_tool('--base', 'HEAD').returncode, 0)

        def changed(path, old, new):
            file = self.root / path
            kept = file.read_text()
            self.assertIn(old, kept)
            file.write_text(kept.replace(old, new))
            try:
                return self.run_tool('--base', 'HEAD')
            finally:
                file.write_text(kept)
        out = changed('config/names.tsv', '\tclear_grid\tsrc/dungeon/clear_grid.c', '\tclear_grid\tsrc/dungeon/clear_grid.c: again')
        self.assertEqual((out.returncode, 'src/town/forward.c:3' in out.stdout), (1, True), out.stderr)
        out = changed('include/all.h', '#define STEP() level_step()', '#define STEP() (level_step())')
        self.assertEqual((out.returncode, 'src/town/walk_wrong.c:2' in out.stdout), (1, True), out.stderr)
        out = changed('include/all.h', 'void act(void);', 'int act(void);')
        self.assertEqual((out.returncode, out.stdout), (0, ''), out.stderr)
        links = json.loads((self.root / 'config/link/copy_links.json').read_text())['units']
        self.assertEqual(len(links), 1)
        out = changed('config/link/copy_links.json', next(iter(links)), 'town/func_0')
        self.assertEqual((out.returncode, 'src/town/linked.c' in out.stdout), (1, True), out.stderr)
        table = self.root / W.KNOWN
        table.parent.mkdir(parents=True, exist_ok=True)
        table.write_text('source\tsymbol\treason\nsrc/town/forward.c\tclear_grid\tread\nsrc/town/absent.c\tclear_grid\tgone at the base too\n')
        self.addCleanup(table.unlink)
        out = changed('src/town/forward.c', 'clear_grid', 'get_state_count')
        self.assertEqual((out.returncode, out.stdout.count('WRONG PROGRAM list'), 'forward.c' in out.stdout), (1, 1, True), out.stderr)


if __name__ == '__main__':
    unittest.main()
