"""Correctness controls for persistent gate workers and stamped read caches."""
import hashlib
import importlib.util
import json
import math
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

REPO=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(REPO/'tools/gate'))
import gate_read_cache as R
from test_gate_all_scoped_inputs import G

class ReadCache(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory();self.addCleanup(t.cleanup)
        self.path=Path(t.name)/'input';R._CACHE.clear()

    def test_digest_invalidates_even_if_size_and_mtime_are_restored(self):
        self.path.write_bytes(b'old');st=self.path.stat();before=R.digest(self.path)
        self.path.write_bytes(b'new');os.utime(self.path,ns=(st.st_atime_ns,st.st_mtime_ns))
        self.assertNotEqual(before,R.digest(self.path))
        self.assertEqual(R.digest(self.path),hashlib.sha256(b'new').hexdigest())

    def test_replacement_with_same_size_and_mtime_invalidates(self):
        self.path.write_bytes(b'old');st=self.path.stat();before=R.digest(self.path)
        other=self.path.with_suffix('.replacement');other.write_bytes(b'new')
        os.utime(other,ns=(st.st_atime_ns,st.st_mtime_ns));other.replace(self.path)
        self.assertNotEqual(before,R.digest(self.path))

    def test_removed_file_fails_instead_of_serving_cached_input(self):
        self.path.write_bytes(b'old');R.digest(self.path);self.path.unlink()
        with self.assertRaises(FileNotFoundError):R.digest(self.path)

    def test_decoded_mutations_cannot_poison_next_reader(self):
        self.path.write_text('{"nested":{"rows":[1]}}\n')
        first=R.read_json(self.path);first['nested']['rows'].append(2)
        self.assertEqual(R.read_json(self.path),{'nested':{'rows':[1]}})
        first=R.read_jsonl(self.path);first[0]['nested']['rows'].append(2)
        self.assertEqual(R.read_jsonl(self.path),({'nested':{'rows':[1]}},))

    def test_invalid_json_after_edit_still_fails(self):
        self.path.write_text('{}');R.read_json(self.path);self.path.write_text('bad')
        with self.assertRaises(json.JSONDecodeError):R.read_json(self.path)

    def test_cache_bound_and_only_latest_stamp_retained(self):
        with patch.object(R,'_LIMIT',2):
            for i in range(4):
                self.path.write_text(str(i));R.digest(self.path)
            self.assertEqual(len(R._CACHE),1)
            for i in range(3):
                p=self.path.with_suffix('.'+str(i));p.write_text('x');R.digest(p)
            self.assertEqual(len(R._CACHE),2)

class Scheduling(unittest.TestCase):
    def test_unknown_invalid_longest_first_with_stable_ties(self):
        names=['a','b','c','d','e','f','g']
        paths=[Path(n+'.overlay.yaml') for n in names]
        prior={n:{'secs':s} for n,s in [('a',1),('b',200),('d',float('nan')),('e',-1),('f',200),('g','bad')]}
        self.assertEqual([p.stem.replace('.overlay','') for p in G.schedule_windows(paths,prior)],['c','d','e','g','b','f','a'])
        self.assertEqual(paths,[Path(n+'.overlay.yaml') for n in names])

if __name__=='__main__':unittest.main()
