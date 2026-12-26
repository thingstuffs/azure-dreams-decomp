"""slot_names.py: the slot in a name, a file name or a comment against the registered slot."""
import io
import os
from contextlib import redirect_stdout
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import slot_names as S


def routine(name, slot, comment=''):
    return ('%s\nvoid %s(TownObjectRecord *object, ObjectPosition *position) {\n'
            '    register_object_slot_with_tables(object, %s, a, b, c,\n        d);\n}\n' % (comment, name, slot))


def wrong(path, text):
    return [(what, stated, slot) for _, what, stated, slot in S.check(path, text)[1]]


class Names(unittest.TestCase):
    def test_numbers(self):
        for name, number in [('initialize_scene_slot_38', 38), ('initialize_scene_slot_1_context', 1), ('init_person_slot_eight', 8),
                             ('init_person_slot_fifty_one', 51), ('initialize_scene_slot_forty_sprite', 40),
                             ('init_person_slot_nineteen', 19), ('init_granny_person', None), ('initialize_scene_slot_b', None),
                             ('init_reaction_object_slot_clut', None), ('configure_actor_slot_e_g01193', None)]:
            self.assertEqual(S.in_name(name), number, name)


class Pass(unittest.TestCase):
    def test_agree(self):
        text = routine('initialize_scene_slot_38', '38', '/* Registers the object in scene slot 38. */') + \
            routine('configure_actor_slot_21_and_render_state', '0x15', '/* Registers the object in scene slot 0x15. */') + \
            routine('initialize_scene_slot_82', '82', '/* Slot 82, with the tables of scene slot 31. */')
        calls, bad = S.check('src/town/person/slots.c', text)
        self.assertEqual([c[2] for c in calls], [38, 21, 82])
        self.assertEqual(bad, [])

    def test_slot_from_a_variable(self):
        self.assertEqual(S.check('src/town/a.c', routine('init_slot_3', 'slot')), ([], []))


class Fail(unittest.TestCase):
    def test_routine(self):
        self.assertEqual(wrong('src/town/a.c', routine('initialize_scene_slot_38', '39')), [('routine initialize_scene_slot_38', 38, 39)])

    def test_words(self):
        self.assertEqual(wrong('src/town/a.c', routine('init_person_slot_fifty_one', '50')), [('routine init_person_slot_fifty_one', 51, 50)])

    def test_file_named_after_the_hexadecimal_digits(self):
        self.assertEqual(wrong('src/town/person/init_actor_slot_30.c', routine('init_granny_person', '0x30')), [('file name', 30, 48)])

    def test_comment(self):
        self.assertEqual(wrong('src/town/a.c', routine('init_person', '4', '/* Registers the object in scene slot 5. */')),
                         [('comment of init_person', 5, 4)])


class People(unittest.TestCase):
    NAMES = {'TOWN_PERSON_WREATH': 4, 'TOWN_PERSON_WEEDY': 5}

    def bad(self, *args):
        return [(what, stated, slot) for _, what, stated, slot in S.check('src/town/a.c', routine(*args), self.NAMES)[1]]

    def test_agree(self):
        text = routine('init_wreath_person', 'TOWN_PERSON_WREATH', '/* Registers the object as TOWN_PERSON_WREATH. */')
        self.assertEqual(S.check('src/town/a.c', text, self.NAMES), ([(3, 'init_wreath_person', 4)], []))

    def test_number_in_the_name(self):
        self.assertEqual(self.bad('init_person_slot_five', 'TOWN_PERSON_WREATH'), [('routine init_person_slot_five', 5, 4)])

    def test_other_person_in_the_comment(self):
        self.assertEqual(self.bad('init_wreath_person', 'TOWN_PERSON_WREATH', '/* Registers TOWN_PERSON_WEEDY. */'),
                         [('comment of init_wreath_person', 5, 4)])

    def test_unknown_person(self):
        self.assertEqual(len(self.bad('init_a_person', 'TOWN_PERSON_NOBODY')), 1)


class Tree(unittest.TestCase):
    def run_main(self, files):
        with tempfile.TemporaryDirectory() as root:
            for name, text in files.items():
                path = Path(root) / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text)
            out = io.StringIO()
            with redirect_stdout(out):
                code = S.main(['--root', root])
            return code, out.getvalue()

    def test_exit_codes(self):
        self.assertEqual(self.run_main({'src/town/a.c': routine('init_slot_7', '7')})[0], 0)
        code, out = self.run_main({'src/town/a.c': routine('init_slot_7', '8')})
        self.assertEqual(code, 1)
        self.assertIn('src/town/a.c:3: routine init_slot_7 says 7, the call registers 8', out)

    def test_names_come_from_the_header(self):
        head = {S.PEOPLE: 'enum TownPersonId {\n    TOWN_PERSON_WREATH = 4,\n};\n'}
        self.assertEqual(self.run_main({'src/town/a.c': routine('init_slot_4', 'TOWN_PERSON_WREATH'), **head})[0], 0)
        self.assertEqual(self.run_main({'src/town/a.c': routine('init_slot_5', 'TOWN_PERSON_WREATH'), **head})[0], 1)

    def test_no_call_is_not_a_pass(self):
        self.assertEqual(self.run_main({'src/town/a.c': 'int a;\n'})[0], 1)


if __name__ == '__main__':
    unittest.main()
