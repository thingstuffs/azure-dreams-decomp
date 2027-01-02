"""Tests of tools/code_without_c.py: which ranges are routines without C, and what the list may say."""
import struct
import unittest

from tools import code_without_c as W

RA = [W.JR_RA, 0]
NOT_CODE = 0xFFFFFFFF


def made(seed, size=10):
    return [0x24020000 | seed << 16 | i for i in range(size)] + RA      # addiu with changing registers


def program(*parts):
    words = [w for part in parts for w in part]
    return struct.pack('<%dI' % len(words), *words)


class Scan(unittest.TestCase):
    def test_a_routine_outside_the_c_is_found(self):
        data = program([NOT_CODE], made(1), made(2))
        self.assertEqual(W.without_c({'a': (data, [[4, 52]])}), {'a': [(52, 48)]})

    def test_a_class_of_another_name_hides_nothing(self):
        data = program(made(1))
        rows = {'dungeon': (data, {'older_dungeon_head_bank': [[0, 48]]})}
        programs = {n: (d, [s for label in W.CODE for s in owned.get(label, ())]) for n, (d, owned) in rows.items()}
        self.assertEqual(W.without_c(programs), {'dungeon': [(0, 48)]})

    def test_a_copy_of_c_at_another_address_is_c(self):
        here = [0x0C010000] + made(1); there = [0x0C020000] + made(1)
        data = program([NOT_CODE], here, [NOT_CODE], there)
        self.assertEqual(W.without_c({'a': (data, [[4, 4 + 4 * len(here)]])}), {})

    def test_one_changed_instruction_is_no_copy(self):
        here, there = made(1), made(1); there[4] = 0x00431021
        data = program([NOT_CODE], here, [NOT_CODE], there)
        self.assertEqual(len(W.without_c({'a': (data, [[4, 52]])})['a']), 1)

    def test_another_offset_in_a_record_is_another_routine(self):
        here, there = [0x8C8200A0] + made(1), [0x8C820098] + made(1)           # lw v0,0xA0(a0) and lw v0,0x98(a0)
        self.assertEqual(len(W.without_c({'a': (program(here), [[0, 52]]), 'b': (program(there), [])})['b']), 1)

    def test_the_halves_of_an_address_do_not_count(self):
        here, there = [0x3C028010, 0x8C421234] + made(1), [0x3C028012, 0x8C425678] + made(1)     # lui v0; lw v0,lo(v0)
        self.assertEqual(W.without_c({'a': (program(here), [[0, 56]]), 'b': (program(there), [])}), {})

    def test_c_of_another_program_counts(self):
        self.assertEqual(W.without_c({'a': (program(made(1)), [[0, 48]]), 'b': (program(made(1)), [])}), {})

    def test_data_and_short_ends_are_no_routines(self):
        self.assertEqual(W.without_c({'a': (program([NOT_CODE] * 20, made(1, 4)), [])}), {})
        self.assertEqual(W.without_c({'a': (b'\0' + program(made(1))[:-1], [])}), {})      # a return at an odd address

    def test_c_that_ends_inside_a_routine_does_not_own_it(self):
        self.assertEqual(W.without_c({'a': (program(made(1)), [[0, 20]])}), {'a': [(0, 48)]})


class List(unittest.TestCase):
    ROW = ['a', '0x10', '0x30', '1', 'reason']

    def test_exact_list_passes(self):
        self.assertEqual(W.problems({'a': [(16, 48)]}, [self.ROW]), [])

    def test_an_unlisted_routine_is_refused(self):
        self.assertIn('in no row', W.problems({'a': [(16, 48), (64, 48)]}, [self.ROW])[0])
        self.assertIn('in no row', W.problems({'b': [(16, 48)]}, [])[0])

    def test_a_row_without_its_routine_is_refused(self):
        self.assertIn('listed', W.problems({}, [self.ROW])[0])

    def test_a_whole_program_is_held_to_its_sums(self):
        name = 'older menu'; row = [name, '*', '96', '2', 'reason']
        self.assertEqual(W.problems({name: [(0, 48), (48, 48)]}, [row]), [])
        self.assertIn('lower the row', W.problems({name: [(0, 48)]}, [row])[0])
        self.assertNotIn('lower the row', W.problems({name: [(0, 48), (48, 48), (96, 48)]}, [row])[0])

    def test_one_row_stands_for_no_other_program_and_for_no_more(self):
        self.assertIn('cannot stand', W.problems({'a': [(0, 48)]}, [['a', '*', '48', '1', 'reason']])[0])
        self.assertIn('cannot stand', W.problems({'older menu': [(0, 99999)]}, [['older menu', '*', '99999', '1', 'reason']])[0])

    def test_the_count_of_a_single_row_is_one(self):
        self.assertTrue(W.problems({'a': [(16, 48)]}, [['a', '0x10', '0x30', '9', 'reason']]))

    def test_a_row_needs_its_reason(self):
        with self.assertRaises(ValueError):
            W.read_known(W.HEAD + '\na\t0x10\t0x30\t1\t\n')
        with self.assertRaises(ValueError):
            W.read_known(W.HEAD + '\n' + '\t'.join(self.ROW) + '\n' + '\t'.join(self.ROW) + '\n')


if __name__ == '__main__':
    unittest.main()
