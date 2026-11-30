"""Test the function scope of the field-access folder."""

from pathlib import Path
import tempfile
import unittest

from tools.typing import cast_fold


class CastFoldTests(unittest.TestCase):
    def test_function_scope(self):
        source = """\
typedef struct Record { int first; int second; } Record;
int update(Record *body) { return *(int *)((char *)body + 4); }
int update_other(Record *body) { return *(int *)((char *)body + 4); }
"""
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            file = 'effect.c'
            (root / file).write_text(source)
            args = (str(root), file, None, [file], True)
            full = cast_fold.scan_tu((*args, frozenset()))
            scoped = cast_fold.scan_tu((*args, frozenset({'update'})))

            self.assertIsNone(full['error'])
            self.assertIsNone(scoped['error'])
            self.assertEqual(len(full['sites']), 2)
            edits = cast_fold.select_edits(scoped['sites'])
            self.assertEqual(cast_fold.apply_edits(root, edits), {file: 1})
            self.assertEqual(
                (root / file).read_text(),
                source.replace(
                    'int update(Record *body) { return *(int *)((char *)body + 4); }',
                    'int update(Record *body) { return body->second; }',
                ),
            )


if __name__ == '__main__':
    unittest.main()
