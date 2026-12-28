"""Return and arity candidate policy tests."""
import contextlib
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest import mock

import proto_check
from proto_check import M, check, mismatch, stale


class ProtoPolicyTests(unittest.TestCase):
    def test_alias_normalization(self):
        vis = {
            's16': M.TypedefInfo('s16', 'include/common.h', ('short',), 0, '', False),
            's32': M.TypedefInfo('s32', 'include/common.h', ('int',), 0, '', False),
            'Point': M.TypedefInfo('Point', 'include/point.h', ('struct', 'Point'), 0, '', False),
        }
        self.assertEqual(M.canon(('s16',), 0, vis), M.canon(('short',), 0, vis))
        self.assertEqual(M.canon(('s32',), 0, vis), M.canon(('int',), 0, vis))
        self.assertEqual(M.canon(('Point',), 1, vis), M.canon(('struct', 'Point'), 1, vis))

    def test_return_and_explicit_arity(self):
        definition = (('s32', 0, 'int'), (('s16', 0, 'int'),), False)
        self.assertEqual(mismatch(definition, definition), '')
        self.assertEqual(mismatch(definition, (('s32', 0, 'int'), None, False)), '')
        self.assertEqual(mismatch(definition, (('u32', 0, 'int'), (), False)), 'return_type+arity')

    def test_pointer_integer_parameter_kind(self):
        ret = ('void', 0, 'void')
        pointer = ('u16', 1, 'ptr')
        integer = ('s32', 0, 'int')
        other_pointer = ('void', 1, 'ptr')
        self.assertEqual(mismatch((ret, (pointer,), False), (ret, (integer,), False)), 'param_kind')
        self.assertEqual(mismatch((ret, (pointer,), False), (ret, (other_pointer,), False)), '')
        self.assertEqual(mismatch((ret, (pointer,), False), (ret, None, False)), '')
        self.assertEqual(mismatch((ret, (pointer,), False), (ret, (), False)), 'arity')
        self.assertEqual(mismatch((ret, (pointer, integer), False),
                                  (ret, (integer, integer), False)), 'param_kind')

    def test_ratcheted_sites(self):
        baseline = {'candidate_sites': ['a']}
        report = {'candidates': [{'site_id': 'a'}, {'site_id': 'b'}]}
        self.assertEqual(check(report, baseline), ['b'])

    def run_check(self, found, known):
        report = {'candidates': [{'site_id': s} for s in found], 'count': len(found),
                  'candidate_sites': len(found), 'duplicate_names': 0}
        err = io.StringIO()
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(proto_check, 'census', return_value=report), \
                contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(err):
            baseline = Path(tmp) / 'baseline.json'
            baseline.write_text(json.dumps({'candidate_sites': known}))
            code = proto_check.main(['--root', tmp, '--out', tmp + '/out.json', '--baseline', str(baseline), '--check'])
        return code, err.getvalue()

    def test_known_site_without_a_finding_is_refused(self):
        self.assertEqual(stale({'candidates': [{'site_id': 'a'}]}, {'candidate_sites': ['c', 'a', 'b']}), ['b', 'c'])
        code, err = self.run_check(['a'], ['a', 'gone'])
        self.assertEqual(code, 1)
        self.assertIn('without a finding', err)
        self.assertIn(': gone\n', err)
        self.assertNotIn('new prototype disagreement', err)

    def test_check_passes_when_known_and_found_agree(self):
        self.assertEqual(self.run_check(['a'], ['a']), (0, ''))
        self.assertEqual(self.run_check([], []), (0, ''))
        code, err = self.run_check(['b'], [])
        self.assertEqual(code, 1)
        self.assertIn('new prototype disagreement: b', err)


if __name__ == '__main__':
    unittest.main()
