"""Check unused typedef removal and replay guards."""

from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.typing.retire_unused_views import planned_edits


class RetireUnusedViewsTests(unittest.TestCase):
    def test_nested_view_and_existing_reference(self):
        with TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'src').mkdir()
            (root / 'include').mkdir()
            header = Path('include/effect.h')
            path = root / header
            start = '#define FEATURE_ENABLED 1\n'
            end = 'int update(void);\n'
            path.write_text(start + 'typedef struct View {\n'
                            '    union { int word; short half; } data;\n'
                            '} View; /* old update argument */\n' + end)
            source = root / 'src/effect.c'
            source.write_text('int update(View *body) { return body->data.word; }\n')
            requests = {header: {'View'}}

            with self.assertRaisesRegex(ValueError, 'no other references'):
                planned_edits(root, requests)

            source.write_text(end)
            edits, removed = planned_edits(root, requests)
            self.assertEqual(removed, 1)
            self.assertEqual(edits, {header: start + end})
            path.write_text(edits[header])
            self.assertEqual(planned_edits(root, requests), ({}, 0))

    def test_directive_inside_typedef_is_preserved(self):
        with TemporaryDirectory() as folder:
            root = Path(folder)
            (root / 'src').mkdir()
            (root / 'include').mkdir()
            header = Path('include/effect.h')
            (root / header).write_text('typedef struct View {\n#define ACTIVE 1\n    int a;\n} View;\n')
            with self.assertRaisesRegex(ValueError, 'one tagged typedef'):
                planned_edits(root, {header: {'View'}})


if __name__ == '__main__':
    unittest.main()
