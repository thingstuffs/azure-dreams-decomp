"""Whole-TU batches of native module members (tools/lanes/lanekit/native_member.py). No live tree."""
import hashlib
import json
import os
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

TOOLS = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(TOOLS/'lanes'), str(TOOLS/'lanes/lanekit'), str(TOOLS)]
import native_member as N


def digest(text):
    return hashlib.sha256(text.encode()).hexdigest()


class Fixture(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(dir=os.environ.get('TMPDIR'))
        self.base = Path(self.temp.name); self.root = self.base/'tree'; self.root.mkdir()
        self.lane = self.root/'lane'; self.lane.mkdir(parents=True)
        self.m = dict(key='fixture_module', container='dungeon', source='src/dungeon/modules/tu.c',
            headers=['include/m.h'], review_inputs=[], imports=[], owned_data=[dict(size=4)],
            members=[dict(id='dungeon/a', source='src/dungeon/a.c',function='fa',foff=0,vma=0x1000,size=8,body_offset=4),
                     dict(id='dungeon/b', source='src/dungeon/b.c',function='fb',foff=8,vma=0x1008,size=4,body_offset=0)])
        self.rows=[dict(id=a['id'],kind='overlay',cfg='2.7.2-cdk-G0') for a in self.m['members']]
        for rel, data in {'src/dungeon/a.c':'int fa(){goto done; done:return 0;}\n',
            'src/dungeon/b.c':'int fb(){goto done; done:return 0;}\n',
            'src/dungeon/modules/tu.c':'#include "../a.c"\n#include "../b.c"\n',
            'include/m.h':'', 'config/overlays/modules.json':json.dumps(dict(modules=[self.m])),
            'work/disc/containers/test.bin':'HEADAAAABBBB'}.items():self.write(rel,data)
        self.addCleanup(self.temp.cleanup)
        for patcher in [patch.object(N.kitlib,'ROOT',self.root)]:
            patcher.start();self.addCleanup(patcher.stop)

    def write(self, rel, data):
        p=self.root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(data);return p

    def authority(self):
        return SimpleNamespace(CONTAINERS={'dungeon':'test.bin'}, all_members=lambda m:m['members'],
            module_first=lambda m:dict(foff=0,vma=0x1000),module_size=lambda m:12)

    def measure(self, data=b'HEADAAAABBBB', placed=None, texts=None, fingerprints=None):
        placed=placed or dict(fa=(0x1004,4),fb=(0x1008,4));texts=texts or dict.fromkeys([r['id'] for r in self.rows],'candidate')
        metrics=lambda a,b:dict(exact=a==b,total=sum(x!=y for x,y in zip(a,b)),subs=0,indels=0)
        with patch.object(N,'membership',return_value=self.m),patch.object(N,'gate',return_value=self.authority()), \
             patch.object(N,'fingerprint',side_effect=fingerprints or ['stable','stable']), \
             patch.object(N.kitlib,'bootstrap',return_value=self.lane), \
             patch.object(N,'byte_stats',side_effect=metrics), \
             patch.object(N,'compile_object',return_value=(data,placed,{})) as compile:
            (self.lane/'tmp').mkdir(exist_ok=True)
            result=N.score_batch([r for r in self.rows if r['id'] in texts],texts,self.m)
            self.assertEqual(compile.call_count,1)
            self.assertEqual(compile.call_args.kwargs['texts'],texts)
            return result

    def test_batch_one_compile_and_every_byte_checked(self):
        result=self.measure();self.assertTrue(result['exact']);self.assertEqual(result['module_bytes'],12)
        self.assertEqual(result['selected_members'],['dungeon/a','dungeon/b'])

    def test_selected_exact_sibling_broken_refused(self):
        result=self.measure(b'HEADAAAAFAIL',texts={'dungeon/a':'candidate'})
        self.assertTrue(result['selected_exact']);self.assertFalse(result['exact'])
        self.assertEqual([r['id'] for r in result['other_members_changed']],['dungeon/b'])

    def test_owned_data_extent_and_addresses_fail_closed(self):
        self.assertFalse(self.measure(b'FAILAAAABBBB')['exact'])
        self.assertFalse(self.measure(b'HEADAAAABBBBTAIL')['exact'])
        self.assertFalse(self.measure(placed=dict(fa=(0x1004,4),fb=(0x1009,4)))['exact'])
        with self.assertRaisesRegex(RuntimeError,'context changed'):
            self.measure(fingerprints=['before','after'])

    def test_one_member_wrapper_retains_aggregate_verdict(self):
        batch=self.measure(b'HEADAAAAFAIL',texts={'dungeon/a':'candidate'})
        with patch.object(N,'_score_batch',return_value=batch):
            result=N.score(self.rows[0],'candidate',self.m)
        self.assertFalse(result['exact']);self.assertTrue(result['member_exact'])
        self.assertEqual(result['kind'],'NATIVE_MEMBER_DIAGNOSTIC')

    def test_batch_rejects_duplicates_foreign_cfg_and_modules(self):
        with self.assertRaises(ValueError):N.score_batch([self.rows[0]]*2,{'dungeon/a':'candidate'})
        with patch.object(N,'membership',side_effect=[self.m,{**self.m,'key':'other'}]),self.assertRaises(ValueError):
            N.score_batch(self.rows,dict.fromkeys([r['id'] for r in self.rows],'candidate'))
        with patch.object(N,'gate',return_value=SimpleNamespace(load_modules=lambda root:[self.m])):
            self.m['recipe']={'cfg':'2.7.2-cdk-G0'}
            with self.assertRaisesRegex(ValueError,'recipe differs'):
                N.membership({**self.rows[0],'cfg':'2.8.0'})
            self.write('config/overlay_modules_disabled','')
            self.assertIsNone(N.membership(self.rows[0]))

    def test_copy_rows_fileless_only_for_module_homes(self):
        # A copy of a module member is a fileless module placement: stage the home instead.
        with self.assertRaisesRegex(ValueError,'fileless placement'):
            N.membership(dict(id='dungeon/copy_of_a',kind='overlay',cfg='2.7.2-cdk-G0',source_row='dungeon/a'))
        # A link-list copy of an ordinary (non-module) home keeps the ordinary route.
        self.assertIsNone(N.membership(dict(id='dungeon/copy_of_x',kind='overlay',cfg='2.7.2-cdk-G0',source_row='dungeon/x')))

    def test_physical_tu_replaces_all_members_once(self):
        ca=self.base/'a.c';cb=self.base/'b.c';ca.write_text('candidate a');cb.write_text('candidate b')
        texts={'src/dungeon/a.c':ca,'src/dungeon/b.c':cb}
        source=N.source_text_many(self.m,texts)
        self.assertIn(str(ca),source);self.assertIn(str(cb),source)
        self.write(self.m['source'],'#include "../a.c"\n#include "../a.c"\n')
        with self.assertRaisesRegex(ValueError,'exactly once'):N.source_text_many(self.m,texts)
        with self.assertRaisesRegex(ValueError,'function members'):N.source_text_many(self.m,{'src/data.c':ca})

    def test_tu_escape_refused(self):
        ca=self.base/'a.c';ca.write_text('candidate')
        (self.root/'src/dungeon/b.c').unlink();(self.root/'src/dungeon/b.c').symlink_to(ca)
        with self.assertRaisesRegex(ValueError,'escapes root'):
            N.source_text_many(self.m,{'src/dungeon/a.c':ca})

@unittest.skipUnless((TOOLS.parent/"baserom/slus_006.14").is_file(), "baserom/slus_006.14 (made by tools/setup.sh) is not here")
class WindowBoundaries(unittest.TestCase):
    def test_window_cutting_through_member_never_builds_or_projects_raw_bytes(self):
        gate = N.gate()
        member = dict(id='dungeon/fixture', source='src/dungeon/fixture.c',
                      function='fixture', foff=0x200, vma=0x80010200, size=0x100)
        module = dict(key='fixture', container='dungeon', members=[member])
        partial = SimpleNamespace(start=0x240, end=0x300, size=0xC0,
                                  kind='c', match=SimpleNamespace())
        with patch.object(gate, 'load_modules', return_value=[module]), \
             patch.object(gate, 'build') as build:
            with self.assertRaisesRegex(ValueError, 'partial'):
                gate.project_segments([partial], Path('unused'),
                                      'dungeon_fixture', root=Path.cwd())
            build.assert_not_called()


if __name__ == '__main__':
    unittest.main()
