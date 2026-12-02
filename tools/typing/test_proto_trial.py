"""Prototype cast stripping keeps only changes that pass the comparison."""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import proto_trial as T


class StripOnlyTest(unittest.TestCase):
    def test_keeps_required_cast_and_preserves_other_prototype(self):
        source = (
            's16 caller(s32 first, s32 second) {\n'
            '    return query((s16)first, (s16)second);\n'
            '}\n'
        )
        shared = 'src/shared.c'
        separate = 'src/separate.c'
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / 'src').mkdir()
            for unit in (shared, separate):
                (root / unit).write_text(source)
            with patch.object(T, 'RecipeCompiler'):
                trial = T.Trial(root, 'query', 'include/query.h', 's16 query(s16 a, s16 b);')

            def check(path, _baseline):
                self.assertEqual(path, shared)
                retained = '(s16)second' in (root / path).read_text()
                return {'status': 'identical' if retained else 'differs'}

            views = {
                shared: {'effective': 's16 (s16,s16)', 'params': ['s16', 's16'], 'ret': 's16'},
                separate: {'effective': 's16 (s32,s32)', 'params': ['s32', 's32'], 'ret': 's16'},
            }
            with patch.object(trial, 'units', return_value=[shared, separate]), \
                 patch.object(trial, 'keys', return_value={shared: '1', separate: '2'}), \
                 patch.object(trial, 'compile', return_value={shared: {}, separate: {}}), \
                 patch.object(trial, 'base_prototypes', return_value=views), \
                 patch.object(trial, 'check', side_effect=check):
                preview = trial.strip_only()
                self.assertEqual((root / shared).read_text(), source)
                applied = trial.strip_only(apply=True)

            for result in (preview, applied):
                self.assertEqual(result['casts_removed'], 1)
                self.assertEqual(result['casts_kept'], 1)
                self.assertEqual(result['per_unit'][shared]['status'], 'stripped')
                self.assertEqual(result['per_unit'][separate]['status'], 'skipped')
            self.assertEqual((root / shared).read_text(), source.replace('(s16)first', 'first'))
            self.assertEqual((root / separate).read_text(), source)


if __name__ == '__main__':
    unittest.main()
