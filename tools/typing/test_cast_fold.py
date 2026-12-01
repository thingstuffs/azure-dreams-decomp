"""Test the scope filters of the field-access folder."""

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
            full = cast_fold.scan_tu((*args, frozenset(), frozenset(), False))
            scoped = cast_fold.scan_tu((*args, frozenset({'update'}), frozenset(), False))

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

    def test_record_and_view_scope(self):
        source = """\
typedef struct Actor { int flags; } Actor;
typedef struct Sprite { int x; } Sprite;
typedef struct View { int word; } View;
int update(Actor *actor, Sprite *sprite) {
    return ((View *)actor)->word + *(int *)actor + ((View *)sprite)->word;
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            file = 'effect.c'
            (root / file).write_text(source)
            args = (str(root), file, None, [file], False, frozenset(), frozenset({'Actor'}), True)
            scoped = cast_fold.scan_tu(args)

            self.assertIsNone(scoped['error'])
            edits = cast_fold.select_edits(scoped['sites'])
            self.assertEqual(cast_fold.apply_edits(root, edits), {file: 1})
            self.assertEqual((root / file).read_text(), source.replace('((View *)actor)->word', 'actor->flags'))


if __name__ == '__main__':
    unittest.main()
