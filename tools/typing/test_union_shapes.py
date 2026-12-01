#!/usr/bin/env python3
"""Unit tests for tools/typing/union_shapes.py (lexical: no compiler needed)."""
from __future__ import annotations

import json
from pathlib import Path
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE.parent), str(HERE)]

import union_shapes as US  # noqa: E402
import union_view_retire as UVR  # noqa: E402


def members_of(text):
    return UVR.union_members(text, 0, len(text))[0]


class ShapeTest(unittest.TestCase):
    def test_names_padding_order_and_spelling_are_ignored(self):
        a = members_of('union { s32 word; struct { u16 lo; s16 hi; } half; } f;')
        b = members_of('union { struct { unsigned short fraction; short whole; } parts; int value; } g;')
        self.assertEqual(US.union_shape(a), US.union_shape(b))
        c = members_of('union { struct { s32 v; } at00; struct { u8 pad[0x2]; s16 v; } at02; } h;')
        d = members_of('union { s32 word; s16 hi_only_at_2_is_not_this; } h;')
        self.assertNotEqual(US.union_shape(c), US.union_shape(d))
        self.assertEqual(US.shape_text(US.union_shape(c)), 's32@0 | s16@2')

    def test_cover_needs_every_leaf(self):
        shared = US.union_shape(members_of(
            'union { int v; struct { unsigned short frac; short i; } w; '
            'struct { unsigned short fraction; unsigned short integer; } unsigned_parts; } x;'))
        self.assertTrue(US.covers(shared, US.union_shape(members_of(
            'union { s32 word; struct { u8 pad[2]; u16 v; } at02; } y;'))))
        self.assertFalse(US.covers(shared, US.union_shape(members_of(
            'union { s32 word; struct { s16 lo; s16 hi; } half; } y;'))))      # s16 at +0 is not a member

    def test_census_groups_rows_and_names_the_shared_type(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / 'include/shared').mkdir(parents=True)
            (root / 'ledger').mkdir()
            (root / 'include/shared/fix.h').write_text(
                'typedef union Fixed { int v; struct { unsigned short frac; short i; } w; } Fixed;\n')
            (root / 'include/a.h').write_text(
                'typedef struct A { union { s32 word; struct { u16 lo; s16 hi; } half; } p; } A;\n'
                'typedef struct B { union { struct { s32 v; } at00; struct { u8 pad[2]; s16 v; } at02; } q; } B;\n'
                'typedef struct C { union { s32 word; u8 bytes[4]; } r; } C;\n')
            rows = [
                dict(id='include/shared/fix.h::Fixed.Fixed', file='include/shared/fix.h', owner='Fixed', path='Fixed',
                     status='unproven', hold_reason='claimed', members=[]),
                dict(id='include/a.h::A.p', file='include/a.h', owner='A', path='p', status='unproven',
                     hold_reason='no_single_view_spelling', members=[dict(name='word'), dict(name='half')]),
                dict(id='include/a.h::B.q', file='include/a.h', owner='B', path='q', status='unproven',
                     hold_reason='bytes_need_both_views', members=[dict(name='at00'), dict(name='at02')]),
                dict(id='include/a.h::C.r', file='include/a.h', owner='C', path='r', status='unproven',
                     hold_reason='no_single_view_spelling', members=[dict(name='word'), dict(name='bytes')]),
            ]
            (root / 'ledger/unions.jsonl').write_text(''.join(json.dumps(r) + '\n' for r in rows))
            table, unlocated = US.census(root, rows)
        self.assertEqual(unlocated, [])
        by_shape = {t['shape']: t for t in table}
        fixed_like = [t for t in table if t['shared_type'] == 'Fixed']
        self.assertEqual(len(fixed_like), 2)          # {u16@0, s16@2} | s32@0 and s16@2 | s32@0
        self.assertEqual(sum(t['copies'] for t in fixed_like), 2)
        self.assertIn('unproven (claimed)', fixed_like[0]['shared_status'])
        self.assertEqual(by_shape['s32@0 | u8[4]@0']['shared_type'], '')


if __name__ == '__main__':
    unittest.main()
