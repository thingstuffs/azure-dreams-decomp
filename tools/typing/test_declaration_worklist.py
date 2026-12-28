import csv
import json
from pathlib import Path
import sqlite3
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
from declaration_worklist import Worklist, main


def header(content, guard='API_H'):
    return f'#ifndef {guard}\n#define {guard}\n{content}#endif\n'


class WorklistTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def write(self, files):
        for rel, text in files.items():
            path = self.root / rel
            path.parent.mkdir(exist_ok=True, parents=True)
            path.write_text(text)

    def check(self, path, name, kind='local_redeclaration', clause='prototype'):
        rows = {2: {'file': path, 'site': name, 'class': kind, 'clause': clause}}
        changed, report = Worklist(self.root, rows).collect({2}, set())
        return changed, report[0][4]

    def test_module_import_needs_exact_owner_binding_and_source(self):
        source, home = 'src/town/menu/window.c', 'include/town/menu/window.h'
        decl = 'void func_80010000(int);'
        self.write({home: header(''), source: '#include "town/menu/window.h"\nextern ' + decl +
                    '\nvoid use(void) { func_80010000(0); }\n'})
        entry = dict(symbol='func_80010000', kind='function', vma=0x80010000)
        mod = dict(source=source, headers=[home], imports=[entry], container='town')
        path = 'config/overlays/modules.json'
        for mods in ([], [mod, mod], [dict(mod, source='src/town/menu/other.c')], [dict(mod, headers=[])],
                     [dict(mod, imports=[dict(entry, vma=0x80010004)])],
                     [dict(mod, imports=[dict(entry, kind='data')])]):
            self.write({path: json.dumps(dict(modules=mods))})
            self.assertEqual(self.check(source, entry['symbol']), ({}, 'hold'))
        witness = dict(source='src/town/owner.c', data_members=[dict(source=source)])
        self.write({path: json.dumps(dict(modules=[mod, witness]))})
        self.assertEqual(self.check(source, entry['symbol']), ({}, 'hold'))
        self.write({path: json.dumps(dict(modules=[dict(mod, data_members=[dict(source=source)])]))})
        changed, status = self.check(source, entry['symbol'])
        self.assertEqual(status, 'plan')
        self.assertIn(decl, changed[home])
        self.assertNotIn('extern', changed[source])
        self.write(changed)
        self.assertEqual(self.check(source, entry['symbol']), ({}, 'gone'))

    def test_import_does_not_publish_a_local_typedef(self):
        rel = 'src/town/menu/window.c'
        entry = dict(symbol='func_80010000', kind='function', vma=0x80010000)
        home = 'include/town/menu/window.h'
        mod = dict(source=rel, headers=[home], imports=[entry], container='town')
        self.write({'config/overlays/modules.json': json.dumps(dict(modules=[mod])),
                    home: header(''), rel: '#include "town/menu/window.h"\ntypedef int Local;\n'
                    'extern void func_80010000(Local);\n'})
        self.assertEqual(self.check(rel, entry['symbol']), ({}, 'hold'))

    def test_unused_needs_lexical_and_link_evidence(self):
        home = 'include/api.h'
        self.write({home: header('void unused(int);\n'), 'config/link/copy_links.json': '{}',
                    'config/overlays/modules.json': '{"modules":[]}', 'config/overlays/module_placements.json': '{}'})
        def check():
            return self.check(home, 'unused', 'declared_unused')
        self.assertEqual(check(), ({}, 'hold'))
        (self.root / 'build').mkdir()
        db = sqlite3.connect(self.root / 'build/codemap.db')
        self.addCleanup(db.close)
        db.executescript('CREATE TABLE call_site(callee TEXT); CREATE TABLE call_bind(callee TEXT);')
        self.assertEqual(check(), ({home: header('')}, 'plan'))
        self.write({'src/use.c': '#define use unused\n'})
        self.assertEqual(check(), ({}, 'hold'))
        self.write({'src/use.c': '', 'config/link/copy_links.json': '{"copy": "unused"}'})
        self.assertEqual(check(), ({}, 'hold'))
        self.write({'config/link/copy_links.json': '{}'})
        db.executescript("INSERT INTO call_bind VALUES('unused');")
        self.assertEqual(check(), ({}, 'hold'))

    def test_data_uses_the_same_visible_typedef_not_an_unrelated_private_copy(self):
        src = 'src/town/use.c'
        home = 'include/town/data.h'
        text = 'extern Number quantity;\n'
        self.write({'include/common.h': header('typedef int Number;\n', 'COMMON_H'),
                    home: header('#include "common.h"\n'), 'src/other.c': 'typedef short Number;\n',
                    src: '#include "common.h"\n' + text + 'Number read(void) { return quantity; }\n',
                    'config/names.tsv': '0x80012000\tD_80012000\tquantity\tobject\n',
                    'ledger/instance_load_regions.jsonl': ''})
        def check():
            return self.check(src, 'quantity', 'declared_outside_header', 'type:data')
        changed, status = check()
        self.assertEqual(status, 'plan')
        self.assertIn(text, changed[home])
        self.assertNotIn(text, changed[src])
        self.write({src: 'typedef short Number;\n' + text})
        self.assertEqual(check(), ({}, 'hold'))
        self.write({src: text + '#include "common.h"\n'})
        self.assertEqual(check(), ({}, 'hold'))

    def test_no_partial_data_move_with_conflicting_extents_or_unplaced_address(self):
        source = 'src/town/file.c'
        self.write({'include/town/data.h': header(''), 'ledger/instance_load_regions.jsonl': '',
                    source: 'extern int values[2];\n', 'src/town/other.c': 'extern int values[3];\n'})
        def check():
            return self.check(source, 'values', 'declared_outside_header', 'type:data')
        self.assertEqual(check(), ({}, 'hold'))
        self.write({'src/town/other.c': ''})
        self.assertEqual(check(), ({}, 'hold'))
        self.write({'config/names.tsv': '0x80100000\tD_80100000\tvalues\tarray\n',
                    'ledger/instance_load_regions.jsonl': json.dumps(
                        dict(container='town', foff=128, size=100, base=0x80100000))})
        self.assertEqual(check(), ({}, 'hold'))

    def test_definition_text_and_call_screen(self):
        home = 'include/api.h'
        self.write({home: header('int look();\n'),
                    'src/api/look.c': 'int look(int index) { return index; }\n'})
        def check():
            return self.check(home, 'look', 'unprototyped_declaration')
        self.assertEqual(check(), ({home: header('int look(int index);\n')}, 'plan'))
        self.write({'src/other.c': 'int read(void) { return look(3, 4); }\n'})
        self.assertEqual(check(), ({}, 'hold'))

    def test_cli_only_changes_selected_rows_and_repeats_cleanly(self):
        source = 'src/api/use.c'
        self.write({'include/api.h': header('int look(int index);\nint other(void);\n'),
                    source: '#include "api.h"\nextern int look(int);\nextern int other(void);\n'
                            'int look(int index) { return index; }\nint other(void) { return look(0); }\n',
                    'input.tsv': 'clause\tclass\tsite\tfile\n' +
                    ''.join(f'prototype\tlocal_redeclaration\t{name}\t{source}\n' for name in ('look', 'other')),
                    'only': '2\n'})
        args = ['--root', str(self.root), '--worklist', str(self.root / 'input.tsv'),
                '--out', str(self.root / 'out'), '--only', str(self.root / 'only')]
        main(args + ['--dry-run'])
        self.assertIn('extern int look', (self.root / source).read_text())
        main(args + ['--apply'])
        self.assertNotIn('extern int look', (self.root / source).read_text())
        self.assertIn('extern int other', (self.root / source).read_text())
        main(args + ['--apply'])
        self.assertEqual((self.root / 'out/paths.txt').read_text(), '')
        with (self.root / 'out/report.tsv').open() as stream:
            self.assertEqual([r['status'] for r in csv.DictReader(stream, delimiter='\t')], ['gone', 'skip'])

    def test_module_import_follows_the_recorded_function_alias_in_a_folder(self):
        source = 'src/town/menu/setup.c'
        home = 'include/town/menu.h'
        mod = dict(source=source, headers=[home], container='town',
                   imports=[dict(symbol='func_80010000', kind='function', vma=0x80010000)])
        mapping = '0x80010000\tfunc_80010000\tsetup_task\tentry\n'
        self.write({source: '#include "town/menu.h"\nextern int setup_task(int);\n'
                            'int start(void) { return setup_task(3); }\n',
                    home: header(''), 'config/names.tsv': mapping,
                    'config/overlays/modules.json': json.dumps(dict(modules=[mod]))})
        changed, status = self.check(source, 'setup_task')
        self.assertEqual(status, 'plan')
        self.assertIn('int setup_task(int);', changed[home])
        self.write({'config/names.tsv': mapping + '0x80010004\tfunc_80010004\tsetup_task\tcopy\n'})
        self.assertEqual(self.check(source, 'setup_task'), ({}, 'hold'))

    def test_image_import_requires_one_translation_at_the_address(self):
        source, home = 'src/town/setup.c', 'include/town.h'
        region = 'ledger/instance_load_regions.jsonl'
        def images(*pairs):
            return ''.join(json.dumps(dict(container='town', base=0x80010000, foff=offset, size=size)) + '\n'
                           for offset, size in pairs)
        self.write({source: '#include "town.h"\nextern int func_80010010(int);\n'
                            'int start(void) { return func_80010010(3); }\n',
                    home: header(''), region: images((128, 40), (128, 50)),
                    'config/link_graph/tus.000.jsonl': json.dumps(
                        dict(id='town/setup', source=source, allocations=[dict(foff=135)]))})
        self.assertEqual(self.check(source, 'func_80010010')[1], 'plan')
        self.write({region: images((128, 40), (130, 40))})
        self.assertEqual(self.check(source, 'func_80010010'), ({}, 'hold'))
        self.write({region: images((128, 12))})
        self.assertEqual(self.check(source, 'func_80010010'), ({}, 'hold'))

    def test_guard_prelude_does_not_authorize_conditional_declarations(self):
        src = 'src/api/get.c'
        home = 'include/api.h'
        self.write({src: '#include "api.h"\nextern int read_value(int);\n'
                         'int read_value(int x) { return x; }\n',
                    home: '#include "types.h"\n' + header('int read_value(int x);\n'),
                    'include/types.h': header('', 'TYPES_H')})
        self.assertEqual(self.check(src, 'read_value')[1], 'plan')
        self.write({home: '#include "types.h"\n' + header('#ifdef SPECIAL\nint read_value(int x);\n#endif\n')})
        self.assertEqual(self.check(src, 'read_value'), ({}, 'hold'))

    def test_data_header_groups_frame_tables_without_widening_the_includes(self):
        source = 'src/dungeon/monster/wing/use.c'
        home = 'include/dungeon/monster/wing_frames.h'
        self.write({source: '#include "common.h"\nextern int wing_start_frames[];\n'
                            'int start(void) { return wing_start_frames[0]; }\n',
                    'include/common.h': header('', 'COMMON_H'),
                    'ledger/instance_load_regions.jsonl': '',
                    'config/names.tsv': '0x80010040\tD_80010040\twing_start_frames\tarray\n'})
        changed, status = self.check(source, 'wing_start_frames', 'declared_outside_header', 'type:data')
        self.assertEqual(status, 'plan')
        self.assertIn('#include "dungeon/monster/wing_frames.h"', changed[source])
        self.assertIn('extern int wing_start_frames[];', changed[home])
        self.write(changed)
        self.assertEqual(self.check(source, 'wing_start_frames', 'declared_outside_header', 'type:data'),
                         ({}, 'gone'))

    def test_a_later_include_must_precede_every_use_to_be_reused(self):
        source = 'src/town/use.c'
        decl = 'extern int amount;\n'
        include = '#include "town/data.h"\n'
        use = 'int read(void) { return amount; }\n'
        self.write({source: decl + include + use, 'include/town/data.h': header(''),
                    'config/names.tsv': '0x80010100\tD_80010100\tamount\tstorage\n',
                    'ledger/instance_load_regions.jsonl': ''})
        def check():
            return self.check(source, 'amount', 'declared_outside_header', 'type:data')
        self.assertEqual(check()[0][source], include + use)
        self.write({source: decl + use + include})
        self.assertTrue(check()[0][source].startswith(include + use))

    def test_no_write_to_unchanged_owner_and_no_redundant_include_in_a_header(self):
        source, home, old = 'src/town/use.c', 'include/town/data.h', 'include/town/api.h'
        decl = 'extern int quantity;\n'
        include = '#include "town/data.h"\n'
        self.write({source: '#include "town/api.h"\nint read(void) { return quantity; }\n',
                    'src/town/other.c': decl + 'int get(void) { return quantity; }\n',
                    home: header(decl, 'DATA_H'), old: header(decl + include),
                    'ledger/instance_load_regions.jsonl': '',
                    'config/names.tsv': '0x80010040\tD_80010040\tquantity\tstorage\n'})
        changed, status = self.check(old, 'quantity', 'declared_in_several_headers', 'type:data')
        self.assertEqual(status, 'plan')
        self.assertEqual(changed, {old: header(include),
                                   'src/town/other.c': include + 'int get(void) { return quantity; }\n'})

    def test_array_needs_a_complete_record_in_the_header(self):
        source, home = 'src/town/use.c', 'include/town/data.h'
        local = 'struct Entry { int value; };\n'
        src = '#include "town/data.h"\n'
        uses = 'extern Entry entries[];\nint read(void) { return entries[0].value; }\n'
        self.write({source: src + local + uses, home: header('typedef struct Entry Entry;\n'),
                    'config/names.tsv': '0x80012000\tD_80012000\tentries\tobject\n',
                    'ledger/instance_load_regions.jsonl': ''})
        def check():
            return self.check(source, 'entries', 'declared_outside_header', 'type:data')
        self.assertEqual(check(), ({}, 'hold'))
        self.write({source: src + uses, home: header('typedef struct Entry { int value; } Entry;\n')})
        changed, status = check()
        self.assertEqual(status, 'plan')
        self.assertIn('extern Entry entries[];', changed[home])

    def test_unknown_type_can_be_retained_but_not_added_to_a_header(self):
        source, home = 'src/town/use.c', 'include/town/data.h'
        decl = 'extern M2C_UNK object;\n'
        files = {'include/common.h': header('typedef int M2C_UNK;\n', 'COMMON_H'),
                 home: header('#include "common.h"\n'),
                 source: '#include "town/data.h"\n' + decl + 'void *get(void) { return &object; }\n',
                 'config/names.tsv': '0x80012000\tD_80012000\tobject\tobject\n',
                 'ledger/instance_load_regions.jsonl': ''}
        self.write(files)
        def check():
            return self.check(source, 'object', 'declared_outside_header', 'type:data')
        self.assertEqual(check(), ({}, 'hold'))
        self.write({home: header('#include "common.h"\n' + decl)})
        self.assertEqual(check(), ({source: files[source].replace(decl, '')}, 'plan'))

    def test_only_a_plain_external_storage_marker_can_follow_a_move(self):
        source, home = 'src/town/use.c', 'include/town/data.h'
        decl = 'extern int balance;'
        use = 'int read(void) { return balance; }\n'
        self.write({home: header(''), 'config/names.tsv': '0x80012000\tD_80012000\tbalance\tobject\n',
                    'ledger/instance_load_regions.jsonl': ''})
        def check(tail):
            self.write({source: decl + '    ' + tail + '\n' + use})
            return self.check(source, 'balance', 'declared_outside_header', 'type:data')
        for tail in ('/* extern */ /* shared */', '/* extern from a copy */', 'extern int other;'):
            self.assertEqual(check(tail), ({}, 'hold'))
        changed, status = check('/* extern */')
        self.assertEqual(status, 'plan')
        self.assertEqual(changed[source], '#include "town/data.h"\n' + use)
        self.assertIn(decl, changed[home])


if __name__ == '__main__':
    unittest.main()
