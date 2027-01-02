import contextlib
import hashlib
import io
import json
import struct
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import physical_census as census
from tools import monster_bank_loads
from tools.decoded.lz import encode


class PhysicalCensusTests(unittest.TestCase):
    def test_devkit_scene_fields_follow_table_and_override(self):
        data = bytearray(140)
        scene, override, table, table_end = 24, 84, 124, 136
        link_base = 0x1000
        # Two selectors share a list. The final slot is empty.
        struct.pack_into('<II', data, table, link_base + scene, link_base + scene)
        for terminal in (65, 105):
            data[terminal] = 0x80
        result = census.devkit_scene_fields(data, 20, override, table, table_end, -link_base)
        self.assertEqual(result, [[25, 26], [36, 40], [45, 46], [56, 60], [65, 66],
                                  [85, 86], [96, 100], [105, 106], [124, 132]])
        self.assertIn(census.DEVKIT_SCENE_FIELDS, census.CHECKED_CLASSES)
        self.assertLess(census.CLASSES.index(census.REPEATED_BLOCK),
                        census.CLASSES.index(census.DEVKIT_SCENE_FIELDS))

        with self.subTest('missing terminator'):
            damaged = data.copy()
            damaged[65] = 0
            with self.assertRaisesRegex(ValueError, 'terminator'):
                census.devkit_scene_fields(damaged, 20, override, table, table_end, -link_base)
        with self.subTest('pointer lands in a record'):
            damaged = data.copy()
            struct.pack_into('<I', damaged, table, link_base + scene + 4)
            with self.assertRaisesRegex(ValueError, 'row boundaries'):
                census.devkit_scene_fields(damaged, 20, override, table, table_end, -link_base)
        with self.subTest('pointer outside lists'):
            damaged = data.copy()
            struct.pack_into('<I', damaged, table, link_base + table)
            with self.assertRaisesRegex(ValueError, 'pointer is outside'):
                census.devkit_scene_fields(damaged, 20, override, table, table_end, -link_base)

    def test_spawn_tables_contribute_to_checked_bytes(self):
        report = {'dungeon': {'classes': {'dungeon_floor_spawn_table_read': 2048}}}
        self.assertEqual(census.headline(report),
                         '0 bytes with C, 2,048 bytes with a checked class, '
                         '0 bytes with a declared class, 0 bytes unclassed')

    def test_summary_rejects_changed_classes_even_when_file_total_is_equal(self):
        report = {'town': dict(file_bytes=24, classes={'c_text': 8, 'unclassed': 16},
                               c_placement_bytes=0)}
        with tempfile.TemporaryDirectory() as temporary:
            summary = Path(temporary) / 'coverage.tsv'
            summary.write_text(census.table(report))
            census.check_summary(report, summary)
            report['town']['classes']['c_text'] += 4
            report['town']['classes']['unclassed'] -= 4
            with self.assertRaisesRegex(ValueError, 'class totals differ'):
                census.check_summary(report, summary)

    def test_summary_carries_the_opaque_read_subtotal_and_reads_back(self):
        report = {'town': dict(file_bytes=40, classes={'c_text': 8, 'scene_resource_read': 20, 'unclassed': 12},
                               c_placement_bytes=4, opaque_reads={'scene_resource_read': 6, 'card_labels': 3}),
                  'main': dict(file_bytes=10, classes={'c_text': 10}, c_placement_bytes=0)}
        text = census.table(report)
        self.assertTrue(text.endswith('opaque_read_subtotal\t0\t9\t9\n'))
        back = census.read_table(text)
        self.assertEqual(census.table(back), text)
        self.assertEqual(census.totals(back), census.totals(report))
        self.assertEqual(census.readme_row(back), census.readme_row(report))
        # the subtotal is not a class: it never enters the class totals
        self.assertNotIn('opaque_read_subtotal', back['town']['classes'])
        # a table written before the subtotal row reads back with no opaque reads
        older = census.read_table(text.rsplit('opaque_read_subtotal', 1)[0])
        self.assertEqual(census.opaque_read_bytes(older), 0)
        self.assertEqual(census.totals(older), census.totals(report))
        with self.assertRaisesRegex(ValueError, 'does not add up'):
            census.read_table(text.replace('opaque_read_subtotal\t0\t9\t9', 'opaque_read_subtotal\t0\t9\t8'))

    def test_check_prints_scan_limit_rows(self):
        report = {'town': dict(file_bytes=24, classes={'c_text': 8, 'unclassed': 16},
                               c_placement_bytes=0, unclassed_bytes_in_verified_copies=16)}
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            summary = root / census.SUMMARY
            summary.parent.mkdir(parents=True)
            summary.write_text(census.table(report))
            guide = census.coverage_markdown(report, census.RECORD_BEGIN + census.RECORD_END)
            (root / census.COVERAGE_DOC).write_text(guide)
            (root / census.README).write_text('# Fixture\n\n' + census.readme_row(report) + '\n')
            args = ['physical_census.py', '--root', temporary, '--slus-map', 'fixture.map',
                    '--slus-image', 'fixture.bin', '--check']
            stdout = io.StringIO()
            # the fixture has no programs: what stands in them without C has tests of its own (test_code_without_c.py)
            with patch('sys.argv', args), patch.object(census, 'census', return_value=report), \
                    patch.object(census.code_without_c, 'check', return_value={'town': [(0, 8), (8, 4)]}):
                with contextlib.redirect_stdout(stdout):
                    census.main()
            headline, *notes, repeats, first, floor, without_c, id_control = stdout.getvalue().splitlines()
            self.assertEqual(headline, census.headline(report))
            self.assertEqual([line.split('\t', 2)[:2] for line in notes],
                             [['NOTE', key] for key, _ in census.SCAN_NOTES])
            self.assertIn('computed targets', next(line for line in notes if '\tcall_scan\t' in line))
            self.assertEqual(repeats, 'NOTE\tverified_copies\t16 unclassed physical bytes lie in verified copy ranges.')
            self.assertEqual(first, 'NOTE\tfirst_instances\t0 unclassed physical bytes are first instances of repeated blocks.')
            self.assertTrue(floor.startswith('NOTE\tstream_floor\tThe stream scan accepts 0 parses'))
            self.assertTrue(without_c.startswith('NOTE\tcode_without_c\ttown: 2 routines, 12 bytes'))
            self.assertTrue(id_control.startswith('NOTE\tname_record_id_control\t0/512 shuffled trials'))
        self.assertIn('sixteen leading zero bytes', next(line for line in notes if '\tcompressed_streams\t' in line))
        self.assertIn('GPU drawing', next(line for line in notes if '\tvideo_readback\t' in line))
        fill = dict(census.SCAN_NOTES)['generated_fill']
        self.assertIn('a linear congruential generator reproduces these bytes byte for byte', fill.lower())
        self.assertNotIn('generator output', fill)
        streams = dict(census.SCAN_NOTES)['compressed_stream']
        self.assertIn("the tree's decoder", streams)
        self.assertNotIn("game's decoder", streams)
        self.assertIn('image command lists name', streams)
        copies = dict(census.SCAN_NOTES)['copies']
        self.assertIn('equal to a checked range elsewhere on the disc', copies)
        self.assertIn('not which was written first', copies)
        self.assertNotIn('copy of', copies.lower())
        self.assertNotIn('repeats earlier', copies)
        self.assertNotIn('streams under 128 bytes are weak evidence', streams)
        self.assertIn('128 bytes', streams)
        self.assertIn('image_command_list', dict(census.SCAN_NOTES))

    def test_copy_and_fill_classes_count_as_checked_and_take_only_unowned_bytes(self):
        report = {'town': {'classes': {census.ZERO_FILL: 8, census.GENERATED_FILL: 8, census.COPY_OF_CONTENT: 16,
                                       census.COPY_OF_EXTENT: 32, census.REPEATED_BLOCK: 64, 'unclassed': 8}}}
        self.assertEqual(census.headline(report),
                         '0 bytes with C, 128 bytes with a checked class, '
                         '0 bytes with a declared class, 8 bytes unclassed')
        owned, unclassed = census.partition(64, {
            'verified_asset': [[0, 16]], census.ZERO_FILL: [[8, 24]], census.REPEATED_BLOCK: [[16, 48]]})
        self.assertEqual(owned[census.ZERO_FILL], [[16, 24]])
        self.assertEqual(owned[census.REPEATED_BLOCK], [[24, 48]])
        self.assertEqual(unclassed, [[48, 64]])

    def test_name_record_ids_require_a_full_run_of_unowned_anchored_fields(self):
        count = census.NAME_RECORD_MIN_FIELDS
        offsets = [5 + index * 36 for index in range(count)]
        retail = bytearray(offsets[-1] + 36)
        entries, unknown = [], []
        for index, start in enumerate(offsets):
            name_start = start + 4
            struct.pack_into('<I', retail, start, 700 + index)
            retail[name_start:name_start + 5] = b'Alpha'
            entries.append(dict(foff=name_start, size=5, extractor='fixture',
                                format='census data slice: format:ascii', hash_size=16,
                                sha256=hashlib.sha256(retail[name_start:name_start + 16]).hexdigest()))
            unknown.append([start - 2, name_start])

        fields = census.name_record_id_fields(retail, entries, unknown)
        self.assertEqual(census.name_record_id_spans(fields), [[start, start + 4] for start in offsets])
        self.assertIn(census.NAME_RECORD_ID, census.CHECKED_CLASSES)
        self.assertGreater(census.CLASSES.index(census.NAME_RECORD_ID), census.CLASSES.index(census.REPEATED_BLOCK))

        # A missing anchor, a slice too long for the slot, an owned byte, or a bad step breaks the run.
        short_maps = entries[1:]
        oversized = [dict(entries[0], size=33), *entries[1:]]
        partially_owned = [[offsets[0] + 1, unknown[0][1]], *unknown[1:]]
        altered = bytearray(retail)
        struct.pack_into('<I', altered, offsets[0], 800)
        for data, maps, unowned in ((retail, short_maps, unknown), (retail, oversized, unknown),
                                     (retail, entries, partially_owned), (altered, entries, unknown)):
            with self.subTest(maps=len(maps), first_size=maps[0]['size'], first_start=unowned[0][0],
                              altered=data is altered):
                fields = census.name_record_id_fields(data, maps, unowned)
                self.assertEqual(census.name_record_id_spans(fields), [])

    def test_name_record_id_runs_do_not_wrap_or_bridge_a_missing_record(self):
        fields = {0: 0xFFFFFFFE, 36: 0xFFFFFFFF, 72: 0, 108: 1, 180: 2}
        self.assertEqual(list(census.name_record_id_runs(fields)), [(0, 2), (72, 2), (180, 1)])

    def test_name_record_id_control_measures_shuffles_and_rejects_a_floor_with_hits(self):
        fields = {0: 10, 36: 30, 72: 50}
        with patch.object(census, 'NAME_RECORD_CONTROL_TRIALS', 2):
            self.assertEqual(census.name_record_id_control(fields), (1, 0))
            note = census.name_record_id_control_note({'town': {'name_record_id_control': (1, 0)}})
            self.assertIn('0/2 shuffled trials', note)
            self.assertIn('longest shuffled run is 1 fields', note)
            with self.assertRaisesRegex(ValueError, 'name ID floor'):
                census.name_record_id_control_note(
                    {'town': {'name_record_id_control': (census.NAME_RECORD_MIN_FIELDS, 1)}})

    @staticmethod
    def _noise(seed, size):
        out, state = bytearray(), seed
        while len(out) < size:
            state = (state * 1103515245 + 12345) & 0xFFFFFFFF
            out.append(state >> 16 & 0xFF)
        return bytes(out)

    @staticmethod
    def _copy(container, start, size, source, source_start, data):
        block = data[source][source_start:source_start + size]
        return dict(container=container, foff=start, size=size, source=dict(container=source, foff=source_start),
                    sha256=hashlib.sha256(block).hexdigest())

    def test_copy_records_compare_bytes_and_refuse_bad_sources(self):
        block = self._noise(1, 64)
        data = {'dungeon': block + self._noise(2, 64) + block, 'town': self._noise(3, 16) + block}
        good = self._copy('dungeon', 128, 64, 'dungeon', 0, data)
        cross = self._copy('town', 16, 64, 'dungeon', 0, data)
        check = census.checked_copies
        self.assertEqual(check([good, cross], data),
                         [('dungeon', 128, 192, 'dungeon', 0), ('town', 16, 80, 'dungeon', 0)])
        with self.assertRaisesRegex(ValueError, 'shorter than 16'):
            check([dict(good, size=15)], data)
        with self.assertRaisesRegex(ValueError, 'bytes differ'):
            check([self._copy('dungeon', 64, 64, 'dungeon', 0, data)], data)
        with self.assertRaisesRegex(ValueError, 'SHA-256 differs'):
            check([dict(good, sha256='0' * 64)], data)
        with self.assertRaisesRegex(ValueError, 'must precede'):
            check([self._copy('dungeon', 0, 64, 'dungeon', 128, data)], data)
        later = self._copy('dungeon', 128, 64, 'town', 16, data)
        self.assertEqual(check([later], data), [('dungeon', 128, 192, 'town', 16)])
        unclassed = {'dungeon': census.status_map({}, [[0, 192]]), 'town': census.status_map({}, [[0, 80]])}
        with self.assertRaisesRegex(ValueError, 'after its target must be checked'):
            census.copy_classes(check([later], data), unclassed)
        checked = dict(unclassed, town=census.status_map({'verified_asset': [[16, 80]]}, [[0, 16]]))
        classes, first = census.copy_classes(check([later], data), checked)
        self.assertEqual(dict(classes['dungeon']), {census.COPY_OF_CONTENT: [[128, 192]]})
        self.assertEqual(first, {})
        with self.assertRaisesRegex(ValueError, 'overlaps its target'):
            check([self._copy('dungeon', 32, 64, 'dungeon', 0, data)], data)
        with self.assertRaisesRegex(ValueError, 'itself a copy target'):
            check([good, self._copy('town', 16, 64, 'dungeon', 128, data)], data)
        with self.assertRaisesRegex(ValueError, 'targets overlap'):
            check([good, self._copy('dungeon', 160, 16, 'dungeon', 32, data)], data)
        with self.assertRaisesRegex(ValueError, 'exceeds its physical container'):
            check([dict(good, foff=150)], data)

    def test_copy_class_follows_the_source_owner_and_keeps_first_instances_unclassed(self):
        statuses = {'main': census.status_map(
            {'verified_asset': [[0, 16]], 'town_map_file_read': [[16, 32]], 'sdk_asm': [[32, 48]]},
            [[48, 128]])}
        rows = [('main', 64, 80, 'main', 0), ('main', 80, 96, 'main', 16), ('main', 96, 112, 'main', 48)]
        classes, first = census.copy_classes(rows, statuses)
        self.assertEqual(dict(classes['main']), {census.COPY_OF_CONTENT: [[64, 80]],
                                                 census.COPY_OF_EXTENT: [[80, 96]],
                                                 census.REPEATED_BLOCK: [[96, 112]]})
        self.assertEqual(first, {'main': [[48, 64]]})
        for row in (('main', 64, 96, 'main', 0), ('main', 96, 112, 'main', 32)):
            with self.assertRaisesRegex(ValueError, 'spans owners or has a declared owner'):
                census.copy_classes([row], statuses)

    def test_derived_copies_point_at_the_first_instance_and_split_by_owner(self):
        block, period = self._noise(4, 96), self._noise(5, 40)
        dungeon = block + self._noise(6, 32) + block + period * 3
        data = {'dungeon': dungeon, 'main': self._noise(7, 8) + block}
        unknown = {'dungeon': [[0, len(dungeon)]], 'main': [[0, 104]]}
        statuses = {'dungeon': census.status_map({'verified_asset': [[0, 48]]}, [[48, len(dungeon)]]),
                    'main': census.status_map({}, [[0, 104]])}
        records = census.copy_records(data, unknown, statuses)
        sources = [(r['container'], r['foff'], r['size'], r['source']['container'], r['source']['foff'])
                   for r in records]
        self.assertEqual(sources, [('dungeon', 128, 48, 'dungeon', 0), ('dungeon', 176, 48, 'dungeon', 48),
                                   ('dungeon', 264, 40, 'dungeon', 224), ('dungeon', 304, 40, 'dungeon', 224),
                                   ('main', 8, 48, 'dungeon', 0), ('main', 56, 48, 'dungeon', 48)])
        rows = census.checked_copies(records, data)
        classes, first = census.copy_classes(rows, statuses)
        self.assertEqual(classes['dungeon'][census.COPY_OF_CONTENT], [[128, 176]])
        self.assertEqual(first, {'dungeon': [[48, 96], [224, 264]]})
        self.assertEqual(census.dump_copies(records).count('\n'), len(records) + 2)

    def test_short_padding_gaps_copy_only_equal_whole_fields_and_preserve_the_first(self):
        short = self._noise(76, 18)
        too_short = self._noise(77, 15)
        ordinary_window = self._noise(78, 32)
        chunks = [short, short, short, short, too_short, too_short, ordinary_window, ordinary_window]
        retail = bytearray(16)
        padding, unknown = [[0, 16]], []
        for block in chunks:
            start = len(retail)
            retail.extend(block)
            end = len(retail)
            unknown.append([start, end])
            retail.extend(bytes(16))
            padding.append([end, len(retail)])

        owned = [self._copy('dungeon', 0, len(short), 'town', unknown[0][0], {'town': retail})]
        padding.remove([unknown[3][1], unknown[3][1] + 16])
        records = census.short_padding_gap_copies('town', bytes(retail), unknown, padding, owned)
        self.assertEqual(records, [
            self._copy('town', unknown[2][0], len(short), 'town', unknown[1][0], {'town': retail})])
        rows = census.checked_copies(records, {'town': bytes(retail)})
        statuses = census.status_map({'verified_zero_padding': padding}, unknown)
        copies, first = census.copy_classes(rows, {'town': statuses})
        self.assertEqual(copies['town'][census.REPEATED_BLOCK], [unknown[2]])
        self.assertEqual(first['town'], [unknown[1]])

    def test_generated_fill_regenerates_every_run_from_a_recovered_state(self):
        state = 0x2468AC
        self.assertEqual(census.fill_advance(census.fill_advance(state, 5000), -5000), state)
        stream = census.fill_bytes(state, 600)
        self.assertEqual(census.fill_bytes(census.fill_advance(state, 100), 20), stream[100:120])
        self.assertEqual(census.fill_states(stream[40:56]), [census.fill_advance(state, 40)])
        retail = bytearray(stream)
        retail[200:260] = bytes(range(60))
        retail = bytes(retail)
        streams = [dict(container='main', runs=[[300, 300], [16, 184]])]
        self.assertEqual(census.generated_fill_spans(streams, 'main', retail), [[16, 200], [300, 600]])
        check = census.generated_fill_spans
        with self.assertRaisesRegex(ValueError, 'differs from the disc'):
            check([dict(container='main', runs=[[16, 200]])], 'main', retail)
        with self.assertRaisesRegex(ValueError, 'short or exceeds'):
            check([dict(container='main', runs=[[16, 15]])], 'main', retail)
        with self.assertRaisesRegex(ValueError, 'runs overlap'):
            check([dict(container='main', runs=[[16, 100], [100, 50]])], 'main', retail)
        with self.assertRaisesRegex(ValueError, 'streams overlap'):
            check([dict(container='main', runs=[[16, 100]]), dict(container='main', runs=[[100, 50]])],
                  'main', retail)
        with self.assertRaisesRegex(ValueError, 'no single fill state'):
            check([dict(container='main', runs=[[200, 32]])], 'main', retail)
        derived = census.derive_fill('main', retail, [[0, 600]], probe_step=64)
        self.assertEqual(derived, [dict(container='main', runs=[[0, 200], [260, 340]])])
        self.assertEqual(census.generated_fill_spans(derived, 'main', retail), [[0, 200], [260, 600]])

    def test_compressed_stream_must_decode_exactly_and_expand(self):
        decoded = bytes(range(16)) * 4
        compressed = encode(decoded)
        retail = b'abcd' + compressed + b'tail'
        row = dict(container='town', foff=4, size=len(compressed), decoded_size=len(decoded),
                   decoded_sha256=hashlib.sha256(decoded).hexdigest())
        check = census.compressed_stream_spans
        self.assertEqual(check([row], 'town', retail), [[4, 4 + len(compressed)]])
        with self.assertRaisesRegex(ValueError, 'does not expand'):
            check([dict(row, decoded_size=len(compressed))], 'town', retail)
        with self.assertRaisesRegex(ValueError, 'SHA-256 differs'):
            check([dict(row, decoded_sha256='0' * 64)], 'town', retail)
        with self.assertRaisesRegex(ValueError, 'does not decode|differs'):
            check([dict(row, size=len(compressed) - 1)], 'town', retail)
        with self.assertRaisesRegex(ValueError, 'streams overlap'):
            check([row, row], 'town', retail)

    def test_readme_census_row_is_generated_and_checked(self):
        report = {'main': dict(file_bytes=1000, classes={'c_text': 100, census.GENERATED_FILL: 600,
                                                         'sdk_asm': 50, 'unclassed': 250}),
                  'town': dict(file_bytes=2000, classes={census.ZERO_FILL: 2000, 'unclassed': 0})}
        row = census.readme_row(report)
        self.assertEqual(row, '| Disc census, 3,000 bytes | **100** with C, **2,600** in checked classes, '
                              'including **0** in bounded reads with opaque contents, '
                              '**50** in declared classes, **250** unclassed |')
        text = '# Fixture\n\n| Measure | Value |\n| --- | --- |\n| Disc census, 9 bytes | **9** with C |\nafter\n'
        with self.assertRaisesRegex(ValueError, 'differs from the census'):
            census.check_readme(report, text)
        written = census.write_readme(report, text)
        self.assertEqual(written, text.replace('| Disc census, 9 bytes | **9** with C |', row))
        census.check_readme(report, written)
        with self.assertRaisesRegex(ValueError, 'differs from the census'):
            census.check_readme(report, written + row + '\n')
        with self.assertRaisesRegex(ValueError, 'exactly one census row'):
            census.write_readme(report, '# no row\n')

    def test_derived_streams_are_complete_expanding_streams_touching_unclassed_bytes(self):
        noise = self._noise(8, 3000)
        payload = bytes(range(32)) * 40 + self._echo(9, 30)
        stream = encode(payload)
        weak = encode(noise[:300])        # literals only: it does not expand
        other = encode(bytes(range(48)) * 20 + self._echo(10, 25))
        retail = noise[:500] + stream + noise[500:900] + weak + noise[900:1300] + other + noise[1300:1500]
        first, second = 500, 500 + len(stream) + 400 + len(weak) + 400
        groups = census.stream_groups(retail)
        self.assertEqual(groups[first + len(stream)], (first, len(payload)))
        self.assertEqual(groups[second + len(other)], (second, 1160))
        self.assertGreaterEqual(min(len(stream), len(other)), census.SCANNED_STREAM_MIN_SIZE)
        self.assertEqual(census.stream_tokens(stream)[1] > 0, True)
        records = census.derive_streams('town', retail, [[first + 10, first + 20], [len(retail) - 100, len(retail)]])
        self.assertEqual([(r['foff'], r['size'], r['decoded_size']) for r in records],
                         [(first, len(stream), len(payload))])
        self.assertEqual(records[0]['decoded_sha256'], hashlib.sha256(payload).hexdigest())
        self.assertEqual(census.compressed_stream_spans(records, 'town', retail), [[first, first + len(stream)]])
        both = census.derive_streams('town', retail, [[0, len(retail)]])
        self.assertEqual([r['foff'] for r in both], [first, second])
        self.assertEqual(census.dump_copies(both).count('\n'), 4)

    @classmethod
    def _echo(cls, seed, groups):
        """Noise in which every four bytes are repeated once: the encoder writes a reference per four literals."""
        source = cls._noise(seed, 4 * groups)
        return b''.join(source[index:index + 4] * 2 for index in range(0, 4 * groups, 4))

    @classmethod
    def _weak(cls, seed, size):
        """Noise with a three-byte repeat after every eight bytes: it expands less than 1.2 times."""
        source, payload, index = cls._noise(seed, size), bytearray(), 0
        while len(payload) < size:
            payload += source[index:index + 8]
            payload += payload[-3:]
            index += 8
        return bytes(payload[:size])

    def test_second_pass_takes_checked_sources_in_a_later_container(self):
        checked, loose = self._noise(31, 80), self._noise(32, 80)
        data = {'dungeon': self._noise(33, 16) + checked + self._noise(34, 16) + loose,
                'town': checked + self._noise(35, 16) + loose}
        unknown = {'dungeon': [[0, 192]], 'town': [[80, 176]]}
        statuses = {'dungeon': census.status_map({}, [[0, 192]]),
                    'town': census.status_map({'town_map_file_read': [[0, 80]]}, [[80, 176]])}
        records = census.copy_records(data, unknown, statuses)
        self.assertEqual([(r['container'], r['foff'], r['size'], r['source']['container'], r['source']['foff'])
                          for r in records], [('dungeon', 16, 80, 'town', 0), ('town', 96, 80, 'dungeon', 112)])
        classes, first = census.copy_classes(census.checked_copies(records, data), statuses)
        self.assertEqual(dict(classes['dungeon']), {census.COPY_OF_EXTENT: [[16, 96]]})
        self.assertEqual(dict(classes['town']), {census.REPEATED_BLOCK: [[96, 176]]})
        self.assertEqual(first, {'dungeon': [[112, 192]]})

    def test_a_repeated_block_whose_first_instance_copies_a_later_checked_source_ends_there(self):
        block = self._noise(41, 64)
        data = {'dungeon': block + self._noise(42, 16) + block, 'town': self._noise(43, 8) + block}
        unknown = {'dungeon': [[0, 144]], 'town': []}
        statuses = {'dungeon': census.status_map({}, [[0, 144]]),
                    'town': census.status_map({'verified_asset': [[0, 72]]}, [])}
        records = census.copy_records(data, unknown, statuses)
        self.assertEqual([(r['container'], r['foff'], r['size'], r['source']['container'], r['source']['foff'])
                          for r in records], [('dungeon', 0, 64, 'town', 8), ('dungeon', 80, 64, 'town', 8)])
        classes, first = census.copy_classes(census.checked_copies(records, data), statuses)
        self.assertEqual(dict(classes['dungeon']), {census.COPY_OF_CONTENT: [[0, 64], [80, 144]]})
        self.assertEqual(first, {})

    def test_listed_and_long_low_expansion_streams_are_derived(self):
        small, large, unlisted = self._weak(21, 512), self._weak(22, 2048), self._weak(23, 512)
        listed, scanned, other = encode(small), encode(large), encode(unlisted)
        for stream, payload in ((listed, small), (scanned, large), (other, unlisted)):
            self.assertTrue(len(stream) < len(payload) < 6 * len(stream) // 5)
        self.assertLess(len(listed), census.LOW_EXPANSION_MIN_SIZE)
        self.assertGreaterEqual(len(scanned), census.LOW_EXPANSION_MIN_SIZE)
        commands = struct.pack('<HHIhhhh', 1, 16, 0x40, 0, 0, 16, 16) + bytes(16)
        sector = commands + bytes(0x40 - len(commands)) + listed
        sector += self._noise(24, 2048 - len(sector))
        retail = sector + scanned + self._noise(25, 300) + other + self._noise(26, 300)
        self.assertEqual(census.listed_streams(retail), {0x40: len(small)})
        self.assertEqual(census.image_list_spans(retail), [[0, 20]])
        unnamed = struct.pack('<HHIhhhh', 1, 16, 0x40, 0, 0, 16, 8) + sector[16:]
        self.assertEqual(census.image_list_spans(unnamed + retail[2048:]), [])
        broken = struct.pack('<HHIhhhh', 1, 12, 0x40, 0, 0, 16, 16) + sector[16:]
        self.assertEqual(census.listed_streams(broken + retail[2048:]), {})
        records = census.derive_streams('town', retail, [[0, len(retail)]])
        self.assertEqual([(r['foff'], r['size'], r['decoded_size']) for r in records],
                         [(0x40, len(listed), len(small)), (2048, len(scanned), len(large))])
        self.assertEqual(census.compressed_stream_spans(records, 'town', retail),
                         [[0x40, 0x40 + len(listed)], [2048, 2048 + len(scanned)]])

    def test_scanned_streams_under_the_floor_are_dropped_but_listed_ones_are_kept(self):
        payload = self._echo(50, 18)
        short = encode(payload)
        retail = self._noise(51, 300) + short + self._noise(52, 300)
        start, end = 300, 300 + len(short)
        self.assertLess(len(short), census.SCANNED_STREAM_MIN_SIZE)
        self.assertTrue(census.scanned_stream_ok(retail, start, end, 144))
        with patch.object(census, 'SCANNED_STREAM_MIN_SIZE', len(short)):
            self.assertEqual([r['foff'] for r in census.derive_streams('town', retail, [[0, len(retail)]])], [start])
        with patch.object(census, 'SCANNED_STREAM_MIN_SIZE', len(short) + 1):
            self.assertEqual(census.derive_streams('town', retail, [[0, len(retail)]]), [])
        self.assertEqual(census.derive_streams('town', retail, [[0, len(retail)]]), [])
        row = dict(container='town', foff=start, size=len(short), decoded_size=144,
                   decoded_sha256=hashlib.sha256(payload).hexdigest())
        self.assertEqual(census.compressed_stream_spans([row], 'town', retail), [[start, end]])
        self.assertEqual(census.compressed_stream_spans([row], 'town', retail, {start: 144}), [[start, end]])
        with self.assertRaisesRegex(ValueError, 'no image command list names'):
            census.compressed_stream_spans([row], 'town', retail, {})
        # A list names a short stream: it keeps no floor.
        commands = struct.pack('<HHIhhhh', 1, 16, 0x40, 0, 0, 12, 6) + bytes(16)
        sector = commands + bytes(0x40 - len(commands)) + short
        listed = sector + self._noise(53, 2048 - len(sector)) + self._noise(54, 200)
        self.assertEqual(census.listed_streams(listed), {0x40: 144})
        self.assertEqual([(r['foff'], r['size']) for r in census.derive_streams('town', listed, [[0, len(listed)]])],
                         [(0x40, len(short))])

    def test_the_stream_floor_control_measures_parses_inside_given_spans(self):
        short = encode(self._echo(50, 18))
        data = self._noise(55, 200) + short + self._noise(56, 200)
        self.assertEqual(census.strict_parse_control(data, [[0, 200]]), (0, 0))
        self.assertEqual(census.strict_parse_control(data, [[0, len(data)]]), (1, len(short)))
        self.assertEqual(census.strict_parse_control(data, [[0, 200 + len(short) - 1]]), (0, 0))
        report = {'town': dict(strict_parses_in_c=3, longest_strict_parse_in_c=census.SCANNED_STREAM_MIN_SIZE - 1),
                  'main': dict(strict_parses_in_c=2, longest_strict_parse_in_c=40)}
        self.assertIn(f'accepts 5 parses that lie wholly inside bytes with C; the longest is '
                      f'{census.SCANNED_STREAM_MIN_SIZE - 1} input bytes', census.stream_floor_note(report))
        report['main']['longest_strict_parse_in_c'] = census.SCANNED_STREAM_MIN_SIZE
        with self.assertRaisesRegex(ValueError, 'floor .* must exceed it'):
            census.stream_floor_note(report)

    def test_lists_of_raw_images_and_palette_rows_class_their_extents(self):
        pack = struct.Struct('<HHIhhhh').pack
        image, palette = self._noise(61, 8 * 4 * 2), self._noise(62, 2 * 32)
        commands = pack(5, 16, 0x24, 0, 0, 8, 4) + pack(2, 16, 0x24 + len(image), 0x7000, 2, 0, 0) + bytes(4)
        sector = commands + image + palette
        sector += self._noise(63, 2048 - len(sector))
        retail = sector + self._noise(64, 512)
        lists = census.image_lists(retail)
        self.assertEqual([(start, end, named) for start, end, named, _ in lists], [(0, 0x24, {})])
        self.assertEqual(census.image_list_spans(retail), [[0, 0x24]])
        self.assertEqual(census.image_list_source_spans(retail), [[0x24, 0x24 + len(image) + len(palette)]])
        self.assertEqual(census.listed_streams(retail), {})
        outside = pack(5, 16, 0x24, 1020, 0, 8, 4) + commands[16:]
        self.assertEqual(census.image_lists(outside + retail[len(outside):]), [])
        odd = commands[:16] + pack(2, 16, 0x25 + len(image), 0x7000, 2, 0, 0) + bytes(4)
        self.assertEqual(census.image_lists(odd + retail[len(odd):]), [])
        palette_only = pack(2, 16, 0x14, 0x7000, 2, 0, 0) + bytes(4)
        self.assertEqual(census.image_lists(palette_only + retail[len(palette_only):]), [])
        beyond = pack(5, 16, 0x24, 0, 0, 512, 4) + commands[16:]
        self.assertEqual(census.image_lists(beyond + retail[len(beyond):]), [])
        self.assertIn(census.IMAGE_SOURCE, census.CHECKED_CLASSES)
        self.assertNotIn(census.IMAGE_SOURCE, census.CONTENT_CLASSES)
        order = census.CLASSES
        self.assertLess(order.index(census.COMPRESSED_STREAM), order.index(census.IMAGE_SOURCE))
        self.assertLess(order.index(census.IMAGE_SOURCE), order.index(census.COPY_OF_CONTENT))

    def test_command_six_has_a_checked_source_when_the_upload_runs(self):
        pack = census.IMAGE_COMMAND.pack
        image = self._noise(65, 64)
        palette = self._noise(66, 96)
        image_start, palette_start = 36, 36 + len(image)
        image_command = pack(5, 16, image_start, 0, 0, 8, 4)

        def list_with_palette(source, slot, blocks, flags, payload=palette):
            command = pack(6, 16, source, slot, blocks, flags, 0)
            return image_command + command + bytes(4) + image + payload

        retail = list_with_palette(palette_start, 0x7000, 3, 0)
        self.assertEqual(census.image_list_spans(retail), [[0, image_start]])
        self.assertEqual(census.image_list_source_spans(retail), [[image_start, len(retail)]])
        for data in (list_with_palette(palette_start, 0x7000, 3, 1),
                     list_with_palette(palette_start + 1, 0x7000, 2, 0),
                     list_with_palette(palette_start, 0, 3, 0),
                     list_with_palette(palette_start, 0x7000, 3, 0, palette[:-1])):
            with self.subTest(data_size=len(data)):
                self.assertEqual(census.image_list_source_spans(data), [])

    def test_palette_sources_when_bit_zero_skips_the_upload(self):
        pack = census.IMAGE_COMMAND.pack
        image_start = 36
        palette = self._noise(66, 96)
        encoded = encode(bytes(64))
        encoded_command = pack(1, 16, image_start, 0, 0, 8, 4)
        alignment = bytes(len(encoded) % 2)
        palette_start = image_start + len(encoded) + len(alignment)
        span = [[palette_start, palette_start + len(palette)]]
        # The encoded image still anchors the list when the palette command skips its upload.
        after_first = [[palette_start + 2, len(palette) + palette_start]]
        each_row = [[i + 2, i + 32] for i in range(palette_start, palette_start + len(palette), 32)]
        for command, skipped in ((2, []), (6, []), (7, after_first), (8, each_row)):
            for flags, expected in ((0, span), (1, skipped)):
                with self.subTest(command=command, flags=flags):
                    row = pack(command, 16, palette_start, 0x7000, 3, flags, 0)
                    retail = encoded_command + row + bytes(4) + encoded + alignment + palette
                    self.assertEqual(census.image_list_source_spans(retail), expected)
                    self.assertEqual(census.listed_streams(retail), {image_start: 64})

    def test_relocation_offsets_follow_three_groups_to_a_verified_image_stream(self):
        pack = census.IMAGE_COMMAND.pack
        stream = encode(bytes(64))
        list_end = 52
        table = list_end + 36
        first = table + 48
        second = first + len(stream)
        commands = (pack(1, 16, first, 0, 0, 8, 4) + pack(1, 16, second, 8, 0, 8, 4)
                    + pack(9, 16, table, 6, 0, 0, 0) + bytes(4))
        targets = [list_end, table, list_end + 12, table + 16, list_end + 24, table + 32]
        offsets = b''.join(struct.pack('<II', 99, target) for target in targets)
        retail = commands + bytes(36) + offsets + stream * 2
        self.assertEqual(census.listed_streams(retail), {first: 64, second: 64})
        self.assertEqual(census.image_list_relocation_spans(retail, census.image_lists(retail)),
                         [[row + 4, row + 8] for row in range(table, first, 8)])
        self.assertIn(census.IMAGE_RELOCATION_OFFSETS, census.CHECKED_CLASSES)
        self.assertNotIn(census.IMAGE_RELOCATION_OFFSETS, census.CONTENT_CLASSES)

        for pos, value in ((table + 4, list_end + 4), (table + 28, table), (32 + 8, 5)):
            with self.subTest(position=pos):
                damaged = bytearray(retail)
                struct.pack_into('<I', damaged, pos, value)
                lists = census.image_lists(damaged)
                self.assertEqual(census.listed_streams(damaged, lists), {first: 64, second: 64})
                self.assertEqual(census.image_list_relocation_spans(damaged, lists), [])

    def test_coverage_guide_replaces_one_section_and_counts_only_owned_bytes(self):
        report = {'dungeon': dict(classes={census.IMAGE_SPRITES: 38}, unclassed_first_instance_bytes=7)}
        guide = 'Intro\n' + census.RECORD_BEGIN + '\nold\n' + census.RECORD_END + '\nTail'
        result = census.coverage_markdown(report, guide)
        self.assertIn('38 bytes', result)
        self.assertIn('7 first-instance bytes', result)
        self.assertTrue(result.startswith('Intro\n'))
        self.assertTrue(result.endswith('\nTail'))
        self.assertEqual(census.coverage_markdown(report, result), result)
        for broken in ('', guide * 2, census.RECORD_END + census.RECORD_BEGIN):
            with self.assertRaisesRegex(ValueError, 'one marked'):
                census.coverage_markdown(report, broken)

    def test_observations_describe_disjoint_gaps_without_owning_them(self):
        self.assertEqual(set(census.RECORD_CHECKS), set(census.RECORD_CLASSES) | set(census.STRUCTURE_ONLY))
        self.assertFalse(set(census.STRUCTURE_ONLY) & (set(census.CLASSES) | census.CHECKED_CLASSES))
        self.assertTrue(set(census.RECORD_CLASSES) <= census.CHECKED_CLASSES)
        self.assertEqual(len(census.CLASSES), len(set(census.CLASSES)))
        prior = census.CLASSES.index(census.NAME_RECORD_ID)
        self.assertTrue(all(census.CLASSES.index(k) > prior for k in census.RECORD_CLASSES))
        owned, gaps = census.partition(32, {
            census.NAME_RECORD_ID: [[4, 8]], census.STATE_IMAGE: [[0, 12]],
        })
        self.assertEqual(owned[census.NAME_RECORD_ID], [[4, 8]])
        self.assertEqual(owned[census.STATE_IMAGE], [[0, 4], [8, 12]])
        observations = census.structural_spans({
            census.STATE_IMAGE: [[0, 16], [12, 20]], census.COLOUR_RAMP: [[16, 24]],
        }, gaps)
        self.assertEqual(observations, {census.STATE_IMAGE: [[12, 20]], census.COLOUR_RAMP: [[20, 24]]})
        self.assertEqual(gaps, [[12, 32]])
        report = {'town': dict(file_bytes=32, classes={census.STATE_IMAGE: 8, census.NAME_RECORD_ID: 4,
                                                      'unclassed': 20},
                              structural_only={census.STATE_IMAGE: 8, census.COLOUR_RAMP: 4})}
        self.assertEqual(census.totals(report), (32, 0, 12, 0, 20))
        text = census.coverage_markdown(report, census.RECORD_BEGIN + census.RECORD_END)
        self.assertIn('8 bytes checked, 8 structural only', text)
        self.assertIn('0 bytes checked, 4 structural only', text)

    def test_opaque_reads_count_net_ownership_and_compare_payload_with_disc(self):
        data = bytes(range(64))
        disc = unittest.mock.Mock()
        disc.slice.side_effect = lambda volume, pos, n: data[pos:pos+n]
        report = {}
        for name, labels in census.OPAQUE_READS.items():
            classes = {label: [[8*i, 8*i+8]] for i, label in enumerate(labels)}
            classes['c_text'] = [[0, 3]]
            owned, _ = census.partition(len(data), classes)
            report[name] = dict(file_bytes=len(data), classes={k: census.C.size(v) for k, v in owned.items()},
                                opaque_reads=census.opaque_read_counts(name, owned, {}))
            census.verify_record_reads(disc, name, data, classes)
            for label in labels:
                start, end = owned[label][0]
                for pos in (start, end-1):
                    damaged = bytearray(data)
                    damaged[pos] ^= 1
                    with self.subTest(label=label, pos=pos), self.assertRaisesRegex(ValueError, label):
                        census.verify_record_reads(disc, name, damaged, classes)
        report['town']['classes'][census.STATE_IMAGE] = 11
        self.assertEqual(census.opaque_read_bytes(report), 10*8 - 6)
        row = census.readme_row(report)
        self.assertIn('**74**', row)
        with self.assertRaisesRegex(ValueError, 'differs'):
            census.check_readme(report, row.replace('**74**', '**75**'))
        guide = census.coverage_markdown(report, census.RECORD_BEGIN + census.RECORD_END)
        self.assertIn('**74 bytes**', ' '.join(guide.split()))

    def test_partial_opaque_reads_exclude_other_owners_and_later_copies(self):
        report = {}
        for name, label in [('town', census.RELATIVE_SECTOR), ('main', census.CARD_LABELS)]:
            direct = [[4, 16], [12, 20]]
            owned, _ = census.partition(48, {'c_text': [[0, 8]], label: direct + [[32, 48]]})
            counts = census.opaque_read_counts(name, owned, {label: direct})
            self.assertEqual(census.C.size(owned[label]), 28)
            self.assertEqual(counts[label], 12)
            report[name] = dict(classes={label: 28}, opaque_reads=counts)
        self.assertEqual(census.opaque_read_bytes(report), 24)
        guide = census.coverage_markdown(report, census.RECORD_BEGIN + census.RECORD_END)
        for label in (census.RELATIVE_SECTOR, census.CARD_LABELS):
            self.assertIn(f'`{label}` (12)', guide)
        self.assertEqual(' '.join(guide.split()).count('28 bytes checked including 12 opaque'), 2)
        self.assertIn('**24** in bounded reads', census.readme_row(report))

    def test_reader_replay_compares_the_entire_source_with_the_disc(self):
        data = bytes(range(64))
        disc = unittest.mock.Mock()
        disc.slice.side_effect = lambda volume, pos, n: data[pos:pos+n]
        classes = {census.OBJECT_CACHE: [[4, 28]], census.HUT_SCENE: [[12, 36]]}
        check = census.verify_record_reads
        check(disc, 'town', data, classes)
        self.assertEqual(disc.slice.call_args_list, [
            unittest.mock.call('TOWN/TOWN.BIN', 4, 24), unittest.mock.call('TOWN/TOWN.BIN', 12, 24)])
        for pos in (4, 12, 27, 35):
            damaged = bytearray(data)
            damaged[pos] ^= 1
            with self.subTest(pos=pos), self.assertRaisesRegex(ValueError, 'differs from disc read'):
                check(disc, 'town', damaged, classes)
        with self.assertRaises(ValueError):
            check(disc, 'town', data, {census.HUT_SCENE: [[-1, 4]]})

    def test_sprite_frames_require_complete_chains_in_the_uploaded_rectangles(self):
        pack = census.IMAGE_COMMAND.pack
        stream = encode(bytes(32 * 16 * 2))
        stream += bytes(-len(stream) % 4)
        images = stream * 2 + bytes(2 * 32)
        parts = b''.join(census.SPRITE_PART.pack(flag, 0x2c, -8, 2, 2, 0x7001, 248, 8, 8, 8)
                         for flag in (0x41, 0xc0, 0xc1, 0xc0))
        for images_first in (True, False):
            base = 68 + (len(images) if images_first else 0)
            table = base + len(parts)
            end = table + 6 * 8
            first = 68 if images_first else end
            commands = (pack(1, 16, first, 128, 0, 32, 16)
                        + pack(1, 16, first + len(stream), 160, 0, 32, 16)
                        + pack(6, 16, first + len(stream) * 2, 0x7000, 2, 0, 0)
                        + pack(9, 16, table, 6, 0, 0, 0) + bytes(4))
            # The first frame can refer to a later chain.
            frames = b''.join(census.SPRITE_FRAME.pack(4, 2, base + offset)
                              + census.SPRITE_FRAME.pack(0, 1, table + i * 16)
                              for i, offset in enumerate((24, 0, 36)))
            data = commands + (images + parts + frames if images_first else parts + frames + images)

            def spans(blob):
                return census.image_sprite_spans(blob, census.image_lists(blob))

            fixed = {pos+i for pos in range(base, table, 12) for i in (1, 4, 5, 7, 10, 11)}
            fixed.update(pos+i for pos in range(table, end, 16)
                         for i in (1, 2, 3, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15))
            fixed.add(table+20)  # The only reference to the first chain.
            expected = census.C.merge([[p, p+1] for p in fixed])
            self.assertEqual(spans(data), expected)
            for pos, value in ((base, 0x40), (base+2, 7), (base+3, 0), (base+6, 0),
                               (base+8, 240), (base+9, 0), (table, 6), (table+10, 0)):
                with self.subTest(images_first=images_first, variable=pos):
                    changed = bytearray(data)
                    changed[pos] = value
                    credited = spans(changed)
                    self.assertTrue(credited)
                    self.assertFalse(any(a <= pos < b for a, b in credited))
            unused = bytearray(data)
            struct.pack_into('<I', unused, table+4, base)
            observations = []
            remaining = census.image_sprite_spans(unused, census.image_lists(unused),
                                                   structural=observations)
            self.assertEqual(remaining, census.C.subtract(expected, [[base+24, base+36], [table+20, table+21]]))
            self.assertEqual(observations, census.C.subtract([[base, end]], remaining))
            self.assertIn(census.IMAGE_SPRITES, census.CHECKED_CLASSES)
            self.assertNotIn(census.IMAGE_SPRITES, census.CONTENT_CLASSES)
            for pos, fmt, value in ((base, 'B', 0x61), (base + 1, 'B', 0),
                                    (base + 4, 'H', 3), (base + 6, 'H', 0x7002),
                                    (base + 10, 'B', 16), (base + 11, 'B', 16),
                                    (table - 12, 'B', 0x40), (table, 'H', 0),
                                    (table + 4, 'I', base + 12), (table + 12, 'I', table + 8),
                                    (48 + 8, 'H', 5), (16 + 8, 'H', 192)):
                with self.subTest(images_first=images_first, position=pos, value=value):
                    damaged = bytearray(data)
                    struct.pack_into('<' + fmt, damaged, pos, value)
                    self.assertEqual(spans(damaged), [])
            # The tiny fixture has too few distinct boundaries to survive the control.
            with self.assertRaisesRegex(ValueError, 'shuffled sprite chains'):
                census.image_sprite_spans(data, census.image_lists(data), control=True)

    def test_sprite_record_credit_rejects_every_single_byte_substitution(self):
        # Exercise the field rules directly, without the container digest or disc.
        base = 68
        data = bytearray(base)
        for u, v, w, h in ((248, 8, 8, 8), (0, 0, 32, 16), (8, 0, 24, 8)):
            data += census.SPRITE_PART.pack(0xc0, 0x2c, -1, 2, 2, 0x7000, u, v, w, h)
        table = len(data)
        for offset in (0, 12, 24):
            group = len(data)
            data += census.SPRITE_FRAME.pack(4, 2, base+offset)
            data += census.SPRITE_FRAME.pack(0, 1, group)

        def check(colors):
            return census.sprite_record_spans(data, 0, base, table, len(data), 2, 0x7000, colors, 16)

        for colors in (1, 2):
            fields = check(colors)
            fixed = {i for a, b in fields for i in range(a, b)}
            self.assertEqual(base+6 in fixed, colors == 1)
            self.assertIn(base+12+9, fixed)  # Only v=0 fits the full height.
            self.assertNotIn(base+12+10, fixed)  # Several widths fit.
            for pos in range(base, len(data)):
                original = data[pos]
                for delta in range(1, 256):
                    data[pos] = original ^ delta
                    if check(colors):
                        self.assertNotIn(pos, fixed, (colors, pos, delta))
                        break
                else:
                    self.assertIn(pos, fixed)
                data[pos] = original

    def test_sprite_pixels_check_output_size_and_packet_boundaries(self):
        for raw, consumed in (
            ([0, 4, 0, 2, 3, 4, 5], 7), ([0, 4, 0, 2, 3, 4], 0),
            ([1, 0x7f, 0], 3), ([1, 0x6f, 0], 3), ([1, 0x5f, 0], 0), ([1, 0x7f], 0),
            ([1, 4, 0, 0, 1, 2, 0], 7), ([1, 4, 0, 0, 1, 2], 0),
            ([4, 4, 0, 0x70], 4), ([4, 4, 0, 0x60], 4), ([4, 4, 0, 0x80], 4),
            ([4, 4, 0, 5, 1, 1, 1, 1, 1], 8), ([4, 3, 0, 0x70], 0), ([6, 4, 0, 0x70], 0),
        ):
            with self.subTest(raw=raw):
                self.assertEqual(census.sprite_pixel_input(bytes(raw), 3, 1), consumed)

    def test_sprite_reader_rejects_a_one_byte_pointer_change_at_the_metadata_boundary(self):
        sprites = census.sprite_read_spans
        split = sprites.METADATA_SECTORS * sprites.SECTOR
        data = bytearray(split + sprites.IMAGE_SECTORS * sprites.SECTOR)
        struct.pack_into('<III', data, 0, 0x28, 1, 0x34)
        struct.pack_into('<III', data, 0x28, 0x2c, 0, split-4)
        data[split] = data[split+0x8000] = 1
        sprites.check_payload(data)
        for pos in (0x2a, 0x32):
            changed = data.copy()
            changed[pos] ^= 1
            with self.subTest(pos=pos), self.assertRaisesRegex(ValueError, 'metadata pointer'):
                sprites.check_payload(changed)

    def test_displaced_sprite_bundle_requires_consistent_cut_and_pixel_coverage(self):
        split = census.sprite_read_spans.METADATA_SECTORS * 2048
        data = bytearray(split + 17 * 2048)
        groups = (60, 100, 116, 132, 148, 164)
        cut, end = groups[3], groups[-1]
        # Four absent frames. One chain, one reverse offset, one packet and four quadrants.
        missing = end - cut
        textures = end + 4 + 5 * 12
        image = textures + 4
        struct.pack_into('<10I', data, 0, 40, 5, end, textures, 5, image, 4, image + 32768, 16, 0)
        struct.pack_into('<5I', data, 40, *groups[:-1])
        struct.pack_into('<5I', data, 60, 0, 100, 7, 132, 11)
        for j in range(3):
            pos = max(84, groups[j])
            struct.pack_into('<HHI', data, pos, 4, 2, end + 4)
            struct.pack_into('<HHI', data, pos + 8, 0, 0, groups[j])
        census.SPRITE_PART.pack_into(data, cut + 4, 0, 44, 0, 0, 0, 0, 0, 0, 3, 1)
        for i in range(4):
            flags = 0xc0 if i == 3 else 0x40
            census.SPRITE_PART.pack_into(data, cut + 16 + i*12, flags, 44, 0, 0, 0, 0,
                                         i//2 * 128, i%2 * 128, 1, 1)
            data[split + i*8192 - missing if i else image - missing] = 7
        data[split + 32768 - missing + 2] = 1
        data[textures - missing:image - missing] = bytes((1, 0x70, 0, 0))
        expected = [[0, 80], [84, image], [split, split + 32768 - missing]]
        self.assertEqual(census.displaced_sprite_spans(data, control=True), expected)
        self.assertIn(census.DISPLACED_SPRITE, census.STRUCTURE_ONLY)
        # A different color can still fit the same rectangles.
        changed = data.copy()
        changed[image-missing] ^= 1
        self.assertEqual(census.displaced_sprite_spans(changed), expected)
        self.assertNotIn(census.DISPLACED_SPRITE, census.CHECKED_CLASSES)
        with self.assertRaisesRegex(ValueError, 'metadata pointer'):
            census.sprite_read_spans.check_payload(changed)
        for at in (0, 4, 12, 16, 20, 24, 28, 40, 60, 88, 96, cut + 2, cut + 12, cut + 16,
                   textures - missing + 2, image - 1, split, split + 32768 - missing):
            with self.subTest(at=at):
                data[at] ^= 2
                self.assertEqual(census.displaced_sprite_spans(data), [])
                data[at] ^= 2

    def test_familiar_spells_follow_training_equipment_and_initial_stats(self):
        scene = census.scene_read_spans
        items = bytearray(17 * 20)
        handlers = bytearray(16 * 4)
        action = scene.DUNGEON_ENGINE_DELTA + scene.MAGIC_BALL_HANDLER[0]
        for i in (1, 2, 8, 16):
            struct.pack_into('<HhI', items, i * 20, 0x10 if i == 2 else 1, 0, 123)
            struct.pack_into('<I', handlers, (i - 1) * 4, action)
        stats = bytearray(24)
        stats[8:11] = bytes((46, 1, 1))
        alternate = bytearray(49)
        alternate[1:4] = bytes((50, 57, 64))
        alternate[22:25] = bytes((54, 61, 68))
        alternate[46:49] = bytes((71, 72, 73))
        self.assertEqual(census.familiar_spell_banks(items, handlers, alternate, stats),
                         {0, 1, 2, 21, 22, 23, 45, 51, 58, 66, 54, 61, 68, 71})
        with self.assertRaisesRegex(ValueError, 'outside alternate'):
            census.familiar_spell_banks(items, handlers, alternate[:46], stats)
        with self.assertRaisesRegex(ValueError, 'initial ability'):
            census.familiar_spell_banks(items, handlers, alternate, bytes(24))
        handlers[0] ^= 1
        with self.assertRaisesRegex(ValueError, 'action record'):
            census.familiar_spell_banks(items, handlers, alternate, stats)

    def test_familiar_spell_requires_exact_native_entry_after_switch_tables(self):
        base = census.scene_read_spans.SPELL_MODULE_BASE
        data = bytearray(80)
        struct.pack_into('<4I', data, 0, base + 16, 0, base + 20, base + 36)
        unit = dict(id='unit', foff=100, vma=base, body_offset=16, function=f'func_{base + 16:08X}', size=32)
        body = dict(kind='overlay', container='dungeon', foff=100, size=32, exists=True,
                    c_path='example.c', true_name=f'func_{base:08X}')
        code = [[116, 132], [136, 140]]
        census.familiar_spell_entry(data, 100, {}, {116: unit}, {'unit': body}, code)
        for bad in (base + 12, base + 17, base + 32, base + 80):
            with self.subTest(case=bad), self.assertRaisesRegex(ValueError, 'switch'):
                struct.pack_into('<I', data, 12, bad)
                census.familiar_spell_entry(data, 100, {}, {116: unit}, {'unit': body}, code)
        with self.assertRaisesRegex(ValueError, 'native body offset'):
            census.familiar_spell_entry(data, 100, {}, {116: dict(unit, body_offset=20)}, {'unit': body}, code)
        direct = dict(body, foff=116, size=16, true_name=unit['function'])
        census.familiar_spell_entry(data, 100, {116: direct}, {}, {}, code)
        with self.assertRaisesRegex(ValueError, 'compiled text'):
            census.familiar_spell_entry(data, 100, {116: direct}, {}, {}, [[116, 128]])
        with self.assertRaisesRegex(ValueError, 'registered body'):
            census.familiar_spell_entry(data, 100, {116: body}, {}, {}, code)

    def test_standalone_palette_commands_follow_distinct_sources_in_any_order(self):
        data = bytearray(52 + 2 * 512)
        for i, offset in enumerate((564, 52, 564)):
            census.IMAGE_COMMAND.pack_into(data, 16*i, 6, 16, offset, 0x7000 + i*64, 16, 2, 0)
        check = census.palette_list_spans
        self.assertEqual(check(data), [[0, len(data)]])
        self.assertEqual(check(data[:-1]), [])
        self.assertEqual(check(b'\0' + data), [])
        for at, value in ((0, 2), (2, 12), (4, 50), (8, 0x7103), (10, 15), (12, 3),
                          (20, 56), (24, 0x7000), (40, 0x6fc0), (48, 6)):
            with self.subTest(at=at):
                changed = data.copy()
                struct.pack_into('<H', changed, at, value)
                self.assertEqual(check(changed), [])

    def test_paired_sites_require_a_diverse_window_with_an_independent_earlier_owner(self):
        spans = census.PairedSpans()
        spans.add(64, 0, 64)
        data = bytes(range(64)) * 2
        self.assertEqual(spans.copies(data, []), [])
        self.assertEqual(spans.copies(data, [[64, 128]]), [])
        self.assertEqual(spans.copies(data, [[0, 31]]), [])
        self.assertEqual(spans.copies(data, [[0, 32]]), [[64, 96]])
        self.assertEqual(spans.copies(data, [[0, 64]]), [[64, 128]])
        self.assertEqual(spans.copies(bytes(128), [[0, 64]]), [])
        for diversity in (11, 12):
            repeated = bytes(i % diversity for i in range(64)) * 2
            self.assertEqual(spans.copies(repeated, [[0, 64]]), [] if diversity == 11 else [[64, 128]])
        for pos in range(len(data)):
            changed = bytearray(data)
            changed[pos] ^= 1
            with self.subTest(pos=pos):
                self.assertFalse(any(a <= 64+pos%64 < b for a, b in spans.copies(changed, [[0, 64]])))
                changed[pos ^ 64] ^= 1
                self.assertEqual(spans.copies(changed, []), [])
        for label in census.PAIRED_CLASSES:
            self.assertEqual(census.owner_status(label), 'declared')
        with self.assertRaisesRegex(ValueError, 'overlap'):
            spans.add(0, 1, 64)
        spans.add(0, 128, 32)
        with self.assertRaisesRegex(ValueError, 'outside'):
            spans.copies(data, [[0, 64]])

    def test_home_layout_excludes_unexplained_differences_and_rejects_shifts(self):
        sample = bytearray(hashlib.shake_256(b'addressed records').digest(2048))
        other = sample.copy()
        other[12] ^= 1
        other[51:55] = bytes(4)
        pair = [(0, sample), (3000, other)]
        self.assertEqual(census.paired_fields(pair, control=True),
                         [[0, 12], [13, 51], [55, 2048]])
        other[:32] = bytes(32)
        self.assertEqual(census.paired_fields(pair), [])
        self.assertEqual(census.paired_fields([(0, sample), (3000, sample[1:]+sample[:1])]), [])
        with self.assertRaisesRegex(ValueError, 'shifted'):
            census.paired_fields([(0, bytes(2048)), (3000, bytes(2048))], control=True)

    def test_home_caches_require_a_unique_displacement_for_both_ranks(self):
        sector = census.scene_read_spans.SECTOR_BYTES
        data = bytearray(7 * sector)
        headers = [(71, 16), (72, sector+16), (74, 16), (75, sector+16)]
        offsets = [sector, 2*sector, 4*sector, 5*sector]
        for i, (start, (_, size)) in enumerate(zip(offsets, headers)):
            struct.pack_into('<I', data, start, 8+i%2)
            data[start+size-9] = 1
        self.assertEqual(census.paired_cache_bases(data, headers), offsets)
        self.assertEqual(census.paired_cache_bases(data + data, headers), [])
        self.assertEqual(census.paired_cache_bases(data, headers[:-1]), [])
        self.assertEqual(census.paired_cache_bases(data, headers[:-1] + [(76, sector+16)]), [])
        self.assertEqual(census.paired_cache_bases(data, headers[:-1] + [(75, sector+12)]), [])
        for index in (sector, sector+8, 4*sector-1, 4*sector, 5*sector, 6*sector+7):
            with self.subTest(index=index):
                damaged = data.copy()
                damaged[index] ^= 1
                self.assertEqual(census.paired_cache_bases(damaged, headers), [])

    def test_home_layout_compares_both_door_lists_to_active_maps(self):
        scene = census.scene_read_spans
        base = scene.TOWN_SCENE_BASE
        active, old = bytearray(0x2400), bytearray(512)
        struct.pack_into('<I', active, 0x22a4+140+16, base+12)
        for image in (active, old):
            struct.pack_into('<I', image, 240, base+300)
            for k, pos in enumerate((300, 260, 280)):
                struct.pack_into('<4HI', image, pos, 12, 37+k, 128, 224, base+340+8*k)
                struct.pack_into('<II', image, 340+8*k, 1 << 23, 78+k+(3 if image is old else 0))
        for i, ptr in enumerate((240, 260, 280)):
            x = 192+64*i
            struct.pack_into('<IIHH', active, 40+20*i, base+ptr, scene.TOWN_DOOR_CALLBACK_ID, x+64, 64)
            for j in (0, 100):
                struct.pack_into('<BBHBBBBIIHH', old, j+20*i, 0, 0x40, 1, 0, 0, 0, i == 0, base+ptr,
                                 scene.TOWN_DOOR_CALLBACK_ID, x, 64)
                old[j+61] = 0x80
        for index in (16, 37, 40, 58, 61, 264, 282, 360):
            with self.subTest(index=index):
                damaged = old.copy()
                damaged[index] ^= 1
                with self.assertRaises(ValueError):
                    census.normalize_home_doors(damaged, {base, base+100}, 2, active)
        census.normalize_home_doors(old, {base, base+100}, 2, active)
        self.assertEqual(old[16:20], bytes(4))
        self.assertEqual(old[280:288], bytes(8))
        self.assertEqual(old[360:364], bytes(4))

    def test_short_room_cache_uses_installed_length_and_checks_packed_size(self):
        base = census.scene_read_spans.TOWN_SCENE_BASE
        data = bytearray(4096)
        struct.pack_into('<II', data, 2048, 8, 1)
        header = struct.pack('<II', 1 << 23, 71)
        self.assertEqual(census.short_room_cache(data, 70, header, base, 16, 16), [2048, 2064])
        with self.assertRaises(ValueError):
            census.short_room_cache(data, 70, header, base, 12, 16)
        for bad in (header[:4], struct.pack('<II', 2 << 23, 71), struct.pack('<II', 1 << 23, 72)):
            with self.assertRaises(ValueError):
                census.short_room_cache(data, 70, bad, base, 16, 16)
        self.assertEqual(census.town_room_extent(data, 70, 0x816000, 71), [2048, 4096])
        for packed in (0x816004, 0x1016000, 0x16000):
            with self.assertRaises(ValueError):
                census.town_room_extent(data, 70, packed, 71)

    def test_relative_programs_need_a_matching_sector_and_whole_branches(self):
        payload = bytearray(2048)
        struct.pack_into('<I', payload, 0, 4)
        for i in range(4):
            struct.pack_into('<BHI', payload, 4+7*i, 0x18, i, 43+i)
        struct.pack_into('<BBBII', payload, 32, 0x19, 2, 0x1a, 47, 48)
        payload[43:49] = bytes([1]*6)
        payload[49:177] = bytes([0x11]*127 + [1])
        self.assertEqual(census.relative_sector_program(payload), 177)
        self.assertEqual(census.C.merge(census.relative_sector_spans(payload).observed), [])
        self.assertEqual(census.C.merge(census.relative_sector_spans(payload*2).observed), [[0, 177], [2048, 2225]])
        for offset, value in ((0, 0), (7, 1), (7, 5), (35, 3), (33, 1), (177, 0x4c)):
            with self.subTest(offset=offset):
                damaged = payload.copy()
                damaged[offset] = value
                self.assertEqual(census.C.merge(census.relative_sector_spans(damaged*2).observed), [])
        struct.pack_into('<BI', payload, 49, 0x17, 43)
        self.assertEqual(census.relative_sector_program(payload), 0)
        self.assertIn(census.RELATIVE_SECTOR, census.CHECKED_CLASSES)

    def test_palette_first_pack_needs_the_page_order_and_color_layout(self):
        def padded(blob, alignment=2048):
            blob.extend(bytes(-len(blob) % alignment))

        colors = list(range(0x8010, 0x8001, -1))
        cycle = sum((colors[s:]+colors[:s]+[0x8000] for s in (0, 3, 7, 11)), [])
        rows = [cycle + [0]*192] + [[256*i+k for k in range(256)] for i in range(1, 15)]
        widths = (32, 64, 64, 64, 64, 64, 32, 32, 32, 64, 32, 32, 32)
        payloads = [census.encode(bytes([i+1]) * (w*256)) for i, w in enumerate(widths)]
        pack = bytearray()
        for row in rows[:13]:
            pack += struct.pack('<256H', *row)
        for stream in payloads[:11]:
            pack += stream
            padded(pack, 4)
        padded(pack)

        def append_list(pages, palettes):
            at = len(pack)
            count = len(pages) + len(palettes)
            pack.extend(bytes(16*count+4))
            for j, i in enumerate(pages):
                census.IMAGE_COMMAND.pack_into(pack, at+j*16, 1, 16, len(pack)-at, 0, 0, widths[i], 128)
                pack.extend(payloads[i])
                padded(pack, 4)
            for j, i in enumerate(palettes):
                census.IMAGE_COMMAND.pack_into(pack, at+(len(pages)+j)*16, 6, 16, len(pack)-at,
                                               0x7000+j*64, 16, 2, 0)
                pack.extend(struct.pack('<256H', *rows[i]))
            padded(pack)

        append_list([0], [0])
        append_list(range(1, 6), range(1, 8))
        append_list(range(6, 13), range(8, 15))
        groups = census.image_lists(bytes(pack))
        self.assertEqual(census.packed_graphics_spans(bytes(pack), groups), [[0, 13*512]])
        self.assertIn(census.PACKED_GRAPHICS, census.CHECKED_CLASSES)
        for i in (32, 513, 13*512):
            with self.subTest(i=i):
                bad = pack.copy()
                bad[i] ^= 128
                self.assertEqual(census.packed_graphics_spans(bytes(bad), groups), [])

    def test_half_palette_requires_ordered_colors_and_uniform_index_tiles(self):
        ref = [v << 5 for v in range(128)] + [0]*128
        def ramp(offset):
            return [((31-i//4) << 5) + offset + 4-i%4 for i in range(128)] + [0]*128
        self.assertTrue(census.palette_row_match(ramp(0), ramp(1)))
        self.assertFalse(census.palette_row_match(ramp(0), ref))
        self.assertTrue(census.packed_tile_halves(bytes(16384)))
        self.assertFalse(census.packed_tile_halves(bytes([128]) + bytes(16383)))

    def test_sector_copies_require_complete_independent_sources(self):
        page = bytes(range(256))*8
        data = {'a': page, 'b': page}
        target = [(0, 17, 'unclassed'), (17, 2048, 'extent')]
        source = [(0, 512, 'content'), (512, 2048, 'extent')]
        self.assertIn(census.SECTOR_COPY, census.CHECKED_CLASSES)
        self.assertEqual(census.checked_sector_copies(data, {'a': target, 'b': source}),
                         {'a': [[0, 2048]]})
        changed = dict(data, b=page[:-1]+b'\0')
        self.assertEqual(census.checked_sector_copies(changed, {'a': target, 'b': source}), {})
        for status in ('declared', 'unclassed'):
            other = [(0, 2047, 'extent'), (2047, 2048, status)]
            with self.subTest(status=status):
                self.assertEqual(census.checked_sector_copies(data, {'a': target, 'b': other}), {})
        self.assertEqual(census.checked_sector_copies(dict.fromkeys(data, bytes(2048)),
                                                      {'a': target, 'b': source}), {})

    def test_sector_copies_within_a_file_are_forward_only(self):
        page = bytes(range(256))*8
        statuses = {'a': [(0, 2048, 'unclassed'), (2048, 4096, 'extent'),
                          (4096, 6152, 'unclassed')]}
        self.assertEqual(census.checked_sector_copies({'a': page*3+page[:8]}, statuses),
                         {'a': [[4096, 6144]]})

    def test_sepia_pages_require_matching_grids_pixel_indices_and_ordered_colors(self):
        def page(delta, pixels=bytes(range(128))*128):
            values = [31-i//4 for i in range(127)]
            colors = [0] + [0x8000 + 33*v + max(0, v-delta) * 1024 for v in values]
            colors.extend(0x8200 + 2*(i%16) + 64*(i//16) for i in range(128))
            packed = struct.pack('<256H', *colors) + census.encode(pixels)
            return packed + bytes(-len(packed) % 2048)

        one, two = page(1), page(2)
        n = len(one)
        self.assertIn(census.SEPIA_PAGE, census.CHECKED_CLASSES)
        observed = []
        self.assertEqual(census.sepia_palette_spans(one+two, structural=observed),
                         [[0, 2], [256, 512], [n, n+2], [n+256, n+512]])
        self.assertEqual(observed, [[2, 256], [n+2, n+256]])
        for other in (b'', one, page(2, bytes(range(127))*129+b'\x00'),
                      page(2, bytes(range(1, 129))*128)):
            with self.subTest(size=len(other)):
                self.assertEqual(census.sepia_palette_spans(one+other), [])
        for offset in (0, 7, 25, 254, 277, 511, 512, n-1):
            with self.subTest(offset=offset):
                bad = bytearray(one+two)
                bad[offset] ^= 128
                self.assertEqual(census.sepia_palette_spans(bytes(bad)), [])

    def test_normal_factory_transfers_need_seven_agreeing_cache_slots(self):
        size = 12*2048
        start = 0x80170800
        bank = bytearray(7*size)
        code, entries = [], set()
        for j in range(7):
            pos = j * size
            table = [start-pos+128+4*i for i in range(21)]
            struct.pack_into('<21I', bank, pos, *table)
            code.append([pos+112, pos+256])
            entries.add(pos+128)
        witnesses = [(a, a+size) for a in (0, size, 2*size)]
        expected = [[j*size, (j+1)*size] for j in range(7)]

        def geometry(resource, slot):
            self.assertNotIn(resource, (49, 56))
            return 0, start-slot*size, (resource-1)*7*size + slot*size

        with patch.object(census, 'normal_geometry', geometry):
            spans = census.sibling_bank_spans
            self.assertIn(census.SIBLING_BANK, census.CHECKED_CLASSES)
            self.assertEqual(spans(bank, code, entries, witnesses), expected)
            self.assertEqual(spans(bank, code, entries, witnesses[:2]), [])
            self.assertEqual(spans(bank, code, entries-{128}, witnesses), [])
            for relative in (0, 4, 80, 128, 191):
                with self.subTest(relative=relative):
                    bad = bank.copy()
                    bad[6*size+relative] ^= 4
                    self.assertEqual(spans(bad, code, entries, witnesses), [])
            for j in range(7):
                struct.pack_into('<I', bank, j*size+80, start-j*size+108)
            self.assertEqual(spans(bank, code, entries, witnesses), [])

    def test_monster_image_reads_need_both_calls_and_one_descriptor_in_seven_slots(self):
        size, sectors, target = 12*2048, 3, 0x80041588
        start, first = 0x80170800, 7*size
        source = 0x600
        lba = census.DUNGEON_LBA + first//2048
        call = 3 << 26 | (target & 0xfffffff) >> 2
        data = bytearray(first + (sectors + 1)*2048)
        code = []
        for j in range(7):
            at, address = j*size, start - j*size + source
            high, low = address + 0x8000 >> 16, address & 0xffff
            for i, execute in enumerate((0, 1)):
                # A branch and its delay slot come before the two arguments.
                struct.pack_into('<6I', data, at + 256 + 64*i, 0x10400008, 0x24040001,
                                 0x3c040000 | high, 0x24840000 | low, call, 0x24060000 | execute)
            struct.pack_into('<2I', data, at + source, sectors << 23 | 0x14a000, lba)
            code.append([at + 128, at + 512])

        def geometry(species, slot):
            return 0, start - slot*size, (species - 1)*len(data) + slot*size

        def reads(blob, text=code, lists=((first, first + 68, {}, []),)):
            return census.monster_image_reads(bytes(blob), text, lists, target)

        with patch.object(census, 'normal_geometry', geometry):
            expected = {1: [first, first + sectors*2048]}
            self.assertEqual(reads(data), expected)
            self.assertEqual(reads(data, lists=()), {})
            # The call and its delay slot must both lie in compiled text.
            self.assertEqual(reads(data, code[:-1]), {})
            self.assertEqual(reads(data, code[:-1] + [[code[-1][0], 6*size + 256 + 64 + 20]]), {})
            last = 6*size
            for name, pos, value in (('sector', last + source + 4, lba + 1),
                                     ('count', last + source, sectors + 1 << 23 | 0x14a000),
                                     ('destination', last + source, sectors << 23 | 0x14a800),
                                     ('call target', last + 256 + 16, call + 1),
                                     ('first argument', last + 256 + 12, 0x24840000 | low + 8),
                                     ('run flag', last + 256 + 20, 0x24060001),
                                     ('unknown argument', last + 256 + 8, 0x8c440000)):
                with self.subTest(name):
                    changed = data.copy()
                    struct.pack_into('<I', changed, pos, value)
                    self.assertEqual(reads(changed), {})
            for value, wanted in ((sectors + 1, expected[1][1] + 2048), (sectors - 1, expected[1][1] - 2048),
                                  (sectors + 2, None), (0, None)):
                with self.subTest(count=value):
                    changed = data.copy()
                    for j in range(7):
                        struct.pack_into('<I', changed, j*size + source, value << 23 | 0x14a000)
                    self.assertEqual(reads(changed), {1: [first, wanted]} if wanted else {})

    def test_monster_image_reader_and_transfer_ends_are_compared(self):
        address, body = 0x80041588, bytes(range(64))
        executable = bytearray(0x800 + 128)
        struct.pack_into('<I', executable, 0x18, address - 16)
        executable[0x810:0x850] = body
        retail = bytes(range(256))*2
        extent = [16, 400]
        disc = unittest.mock.MagicMock()
        disc.__enter__.return_value = disc
        disc.locate.return_value = census.DUNGEON_LBA, len(retail)
        disc.slice.side_effect = lambda volume, pos, n: retail[pos:pos+n]
        with (patch.object(census.name_inputs, 'table', return_value={census.IMAGE_READER: f'func_{address:08X}'}),
              patch.object(census, 'IMAGE_READER_BODY', (64, hashlib.sha256(body).hexdigest())),
              patch.object(census, 'monster_image_reads', return_value={4: extent}),
              patch.object(census.scene_read_spans, 'Disc', return_value=disc)):
            def check(blob, program=executable):
                return census.checked_image_reads(Path('.'), blob, program, [], [])

            self.assertEqual(check(retail), [extent])
            for pos in (extent[0], extent[1] - 1):
                changed = bytearray(retail)
                changed[pos] ^= 1
                with self.subTest(pos=pos), self.assertRaisesRegex(ValueError, 'transfer differs'):
                    check(bytes(changed))
            changed = executable.copy()
            changed[0x84f] ^= 1
            with self.assertRaisesRegex(ValueError, 'checked body'):
                check(retail, changed)

    def test_relocated_factory_needs_all_seven_edits_and_leaves_one_byte_open(self):
        base, size, n = 0x80170800, 24576, 2048
        bank = bytearray(14*size)
        code, fill = [], []
        for j in range(14):
            at = j*size
            alt = j >= 7
            addr = base - j%7*size - 4096*alt
            code.append([at+112, at+256])
            if alt:
                fill.append([at+n, at+size])
            for i in range(21):
                struct.pack_into('<I', bank, at+i*4, addr+112+4*i)
            for i in range(40):
                struct.pack_into('<I', bank, at+256+4*i, addr+144+4*i)
            struct.pack_into('<I', bank, at+500, 0x80040000-4096*alt)
            struct.pack_into('<BI', bank, at+640, 0x4c, 0x80038000-1024*alt)
            bank[at+n-12] = 1
            bank[at+n-11] = j

        def geometry(resource, slot):
            self.assertEqual(resource, 55)
            return 0, base-size*slot, size*slot

        origin = 7*size
        with patch.object(census, 'normal_geometry', geometry):
            def check(data, end=origin):
                return census.alternate_factory_spans(data, code, [[0, end]], fill)

            spans = check(bank)
            self.assertIn(census.ALT_FACTORY, census.CHECKED_CLASSES)
            self.assertEqual(len(spans), 14)
            self.assertEqual(spans[:2], [[origin+256, origin+n-11], [origin+n-10, origin+n]])
            self.assertEqual(check(bank, origin-1), [])
            for offset in (16, 256, 500, 640, 641, 1024, n-12, n-1):
                with self.subTest(offset=offset):
                    bad = bank.copy()
                    bad[13*size+offset] ^= 4
                    self.assertEqual(check(bad), [])
            fill.pop()
            self.assertEqual(check(bank), [])

    def test_tree_page_reconstructs_the_search_path_and_final_reference(self):
        header = struct.pack('<4I', 0, 0, 1, 16)
        pixels = bytes(8192)
        data = census.pack_tree_page(pixels)
        self.assertIn(census.TREE_PAGE, census.STRUCTURE_ONLY)
        changed = bytearray(data)
        changed[1] ^= 1
        self.assertNotEqual(census.unpack_tree_page(changed)[0], pixels)
        self.assertEqual(census.tree_page_spans(header+changed), [[16, 16+len(data)]])
        self.assertNotIn(census.TREE_PAGE, census.CHECKED_CLASSES)
        self.assertEqual(census.unpack_tree_page(data), (pixels, len(data)))
        self.assertEqual(census.tree_page_spans(header+data), [[16, 16+len(data)]])
        # Both distances decode identically. Only one is chosen by the tree.
        other = data[:-2] + bytes([2]) + data[-1:]
        self.assertNotEqual(data, other)
        self.assertEqual(census.unpack_tree_page(other), (pixels, len(other)))
        self.assertEqual(census.tree_page_spans(header+other), [])
        self.assertEqual(census.tree_page_spans(header+data[:-1]), [])
        self.assertEqual(census.tree_page_spans(bytes(16)+data), [])

    def test_tree_page_checks_both_reference_formats_and_bounds(self):
        data = bytes((v%11 if v%7 else v%143) for v in range(8192))
        matches = list(census.tree_page_matches(data))
        self.assertTrue(any(2 <= n <= 5 and d <= 16 for _, n, d in matches))
        self.assertTrue(any(d > 16 for _, _, d in matches))
        compressed = census.pack_tree_page(data)
        self.assertEqual(census.unpack_tree_page(compressed), (data, len(compressed)))
        for invalid in (bytes([1, 0x80]), bytes([1, 255]), bytes([1, 192]),
                        bytes([1, 0]), bytes([1, 0, 0]), bytes(9217)):
            with self.subTest(size=len(invalid)):
                self.assertIsNone(census.unpack_tree_page(invalid))
        with self.assertRaises(ValueError):
            census.pack_tree_page(b'')

    def test_same_offset_copies_cross_only_independently_verified_boundaries(self):
        payload = bytes(range(64))
        files = {'a': b'x'+payload+b'y', 'b': b'z'+payload+b'w'}
        statuses = {'a': [(0, 66, 'unclassed')],
                    'b': [(0, 12, 'content'), (12, 66, 'extent')]}
        self.assertIn(census.SAME_OFFSET_COPY, census.CHECKED_CLASSES)
        self.assertEqual(census.same_offset_copies(files, statuses), {'a': [[1, 65]]})
        for other in (b'z'+payload[:63]+b'ww', payload+b'zz', bytes(66)):
            with self.subTest(prefix=other[:1]):
                self.assertEqual(census.same_offset_copies(dict(files, b=other), statuses), {})
        for kind in ('declared', 'unclassed'):
            statuses['b'] = [(0, 12, 'content'), (12, 13, kind), (13, 66, 'extent')]
            with self.subTest(kind=kind):
                self.assertEqual(census.same_offset_copies(files, statuses), {})
        blank = dict.fromkeys(files, bytes(66))
        statuses['b'] = [(0, 66, 'content')]
        self.assertEqual(census.same_offset_copies(blank, statuses), {})
        split = {'a': b'a'*2016+payload, 'b': b'b'*2016+payload}
        statuses = {'a': [(0, 2080, 'unclassed')], 'b': [(0, 2080, 'content')]}
        self.assertEqual(census.same_offset_copies(split, statuses), {})

    def test_spell_sprite_source_requires_pointer_installation_and_byte_access(self):
        base = census.scene_read_spans.SPELL_MODULE_BASE
        source = census.SPRITE_PART.pack(0xc0, 0x2c, -8, -8, 3, 0x7d43, 64, 128, 16, 16)
        image = bytearray(12*2048)
        struct.pack_into('<5I', image, 0, base+4, 0x3c028002, 0x24424014, 0xae020008, 0x90434020)
        image[20:32] = source
        code = [[4, 20]]
        with patch.object(census.scene_read_spans, 'SPELL_MODULE_FIRST_LBA', 0x3016):
            def check(blob, end):
                return census.effect_sprite_spans(blob, code, [[end, len(blob)]])

            self.assertIn(census.EFFECT_PARTS, census.CHECKED_CLASSES)
            self.assertEqual(check(image, 32), [[20, 32]])
            self.assertEqual(check(image, 33), [])
            # Use another destination to preserve the high half for the byte access.
            struct.pack_into('<I', image, 8, 0x24434014)
            struct.pack_into('<I', image, 12, 0xae030008)
            self.assertEqual(check(image, 33), [[20, 33]])
            for off in (6, 8, 12, 16, 21, 30, 32):
                with self.subTest(off=off):
                    bad = image.copy()
                    bad[off] ^= 1
                    self.assertEqual(check(bad, 33), [])

    def test_spell_sprite_loops_must_return_to_their_own_first_row(self):
        address = 0x80025600
        parts = b''.join(census.SPRITE_PART.pack(0xc0, 0x2c, -8, -8, 3, 0x7d43,
                                                  32*(i%4), 32*(i//4), 16, 16) for i in range(8))
        rows = [census.SPRITE_FRAME.pack(2, 2, address+12*i) for i in range(8)]
        table = address+len(parts)
        one = b''.join(rows)+census.SPRITE_FRAME.pack(0, 1, table)
        two = b''.join(rows[1:5])+census.SPRITE_FRAME.pack(0, 1, table+len(one))
        refs = {9: {table, table+len(one)}}
        valid = census.effect_sprite_tail
        self.assertTrue(valid(parts+one+two, address, refs, b''))
        self.assertFalse(valid(parts+one+two, address, {9: {table}}, b''))
        self.assertFalse(valid(parts+one+two[:-8]+one[-8:], address, refs, b''))
        self.assertFalse(valid(parts+one+rows[2]+two[8:], address, refs, b''))

    def test_spell_frames_must_reverse_the_entire_resident_sequence(self):
        base = census.scene_read_spans.DUNGEON_ENGINE_DELTA+0x20000
        source = census.SPRITE_PART.pack(0xc0, 0x2c, -8, -8, 3, 0x7d43, 64, 128, 16, 16)
        frames = [census.SPRITE_FRAME.pack(2, 2, base+12*i) for i in range(16)]
        forward = b''.join(frames)+census.SPRITE_FRAME.pack(0, 0, base+16*12)
        retail = bytes(0x20000)+source*16+forward
        address = 0x80025500
        refs = {9: {address+12}, 'source': {address}}
        data = source+b''.join(frames[::-1])+census.SPRITE_FRAME.pack(0, 0, address+12)
        valid = census.effect_sprite_tail
        self.assertTrue(valid(data, address, refs, retail))
        self.assertFalse(valid(data, address, refs, retail[:-1]))
        self.assertFalse(valid(data[:12]+frames[0]+data[20:], address, refs, retail))

    def test_spell_particle_counter_requires_both_halfword_accesses(self):
        source = census.SPRITE_PART.pack(0xc0, 0x2c, -8, -8, 3, 0x7d43, 64, 128, 16, 16)
        address = 0x80025500
        slots = {address+12*i for i in range(4)}
        refs = {9: slots, 33: {address+60}, 41: {address+60}}
        valid = census.effect_sprite_tail
        self.assertTrue(valid(source*5+bytes(2), address, refs, b''))
        for op in (33, 41):
            self.assertFalse(valid(source*5+bytes(2), address, {**refs, op: set()}, b''))

    def test_rebuild_image_alignment_between_known_page_offsets(self):
        page = census.encode((bytes(range(20))*512)[:8192])
        pad = bytes(-len(page) % 4)
        step = len(page)+len(pad)
        pos = len(page)
        self.assertTrue(pad)
        blob = (page+pad)*3
        spans = census.image_page_padding
        self.assertIn(census.IMAGE_PADDING, census.CHECKED_CLASSES)
        self.assertEqual(spans(blob, 0, step, 8192), [[pos, step]])
        self.assertEqual(spans(blob, 0, step*2, 8192), [[pos, step], [step+pos, step*2]])
        self.assertEqual(spans(blob, 0, step+1, 8192), [])
        self.assertEqual(spans(blob, 0, step, 8191), [])
        for i in (pos, step, step+pos):
            bad = bytearray(blob)
            bad[i] ^= 1
            self.assertEqual(spans(bytes(bad), 0, step*2, 8192), [])

    def test_image_alignment_excludes_last_page_and_checks_duplicate(self):
        stream = census.encode((bytes(range(21))*512)[:8192])
        pad = bytes(-len(stream) % 4)
        unit = stream+pad
        header = bytearray(36)
        for i in range(2):
            census.IMAGE_COMMAND.pack_into(header, i*16, 1, 16, 36+i*len(unit), 64*i, 0, 32, 128)
        blob = bytes(header)+unit*2
        blob += bytes(2048-len(blob))+unit*3
        lists = census.image_lists(blob)
        parts = census.image_padding_spans(blob, lists)
        pos, n = len(stream), len(unit)
        self.assertEqual(parts, [[36+pos, 36+n], [2048+pos, 2048+n], [2048+n+pos, 2048+2*n]])
        self.assertEqual(census.image_padding_spans(blob[:-len(unit)], lists), parts[:1])
        changed = bytearray(blob)
        changed[2048] ^= 1
        self.assertEqual(census.image_padding_spans(bytes(changed), lists), parts[:1])

    def test_card_templates_from_signed_address_pairs(self):
        base, first = 0x80407f00, 16
        data = bytearray(first+1024)
        name = 'init_save_header_buffer'
        names = {name: f'func_{base:X}', 'card_dev_save_header_template': f'D_{base+512:X}',
                 'card_dev_save_title_template': f'D_{base+448:X}'}
        image = dict(container='main', foff=first, size=1024, vma=base)
        rows = [dict(container='main', foff=first, size=440, true_name=names[name])]
        for at, address in ((0x1c, base+512), (0xc0, base+448)):
            struct.pack_into('<II', data, first+at, 0x3c060000 | ((address+32768) >> 16),
                             0x24c60000 | (address & 65535))
        char = chr(0x3058).encode('shift_jis')
        data[first+448:first+486] = char*19
        data[first+487] = 99  # Outside both copies.
        start = first+512
        struct.pack_into('<I2s', data, start, 0x03134353, char)
        for i in range(3):
            struct.pack_into('<H', data, start+96+i*2, 31 << (5*i))
            data[start+128*(i+1):start+128*(i+2)] = bytes([17*i])*128
        card = census.CardProgram(data, image, rows, names)
        with patch.object(census.scene_read_spans, 'check_reader'):
            opaque = []
            self.assertEqual(census.card_header_spans(card, opaque=opaque),
                             [[first+448, first+487], [start, start+512]])
            self.assertEqual(opaque, [[first+448, first+486], [start+4, start+6]])
            for i in (0x1c, 0x20, 0xc0, 486, 512, 606, 610, 630, 642, 1023):
                with self.subTest(index=i), self.assertRaises(ValueError):
                    data[first+i] ^= 1
                    try:
                        census.card_header_spans(card)
                    finally:
                        data[first+i] ^= 1
        with self.assertRaises(ValueError):
            census.card_header_spans(card)  # Synthetic code fails authentication.

    def test_check_both_cursor_loops_and_centered_parts(self):
        base, layout, first, parts = 0x80400000, 320, 376, 480
        moving, still = base+first, base+first+72
        data = bytearray(608)
        card = census.CardProgram(data, dict(container='main', foff=0, size=len(data), vma=base), [],
                                  {'card_dev_choice_cursor_data': f'D_{still:X}'})
        struct.pack_into('<4B4I', data, layout, 0, 1, 1, 0, 0x404040, 0x808080, still, moving)
        struct.pack_into('<4I', data, layout+20, 0, 0, 1, 1)
        for i, count in enumerate((6, 4, 2, 4)*2):
            census.SPRITE_FRAME.pack_into(data, first+i*8, count, 2, base+parts+12*i)
            census.SPRITE_PART.pack_into(data, parts+i*12, 0xc0, 0x2c, 16, 24, 120, 0x7d80,
                                         (i % 4)*32, 128+64*(i//4), 32, 64)
        struct.pack_into('<HHIHHIHHI', data, first+64, 0, 1, moving, 2, 2, base+parts, 0, 0, still)
        targets = {'card_dev_slot_pair_row_mapping': layout, 'card_dev_paired_choice_data': layout+4,
                   'card_dev_initial_slot_enabled_flags': layout+20, 'card_dev_initial_slot_update_flags': layout+28}
        with patch.object(card, 'reader'), patch.object(card, 'source', side_effect=lambda *a: targets[a[-1]]):
            self.assertEqual(census.card_cursor_spans(card, control=True), [[first, first+88], [layout, layout+36]])
            for pos in (layout, layout+7, layout+12, layout+16, layout+20, layout+32, first+8, first+68, first+84, parts+14, parts+20):
                with self.subTest(index=pos), self.assertRaises(ValueError):
                    data[pos] ^= 1
                    try:
                        census.card_cursor_spans(card)
                    finally:
                        data[pos] ^= 1
            data[parts+20] = 0
            with self.assertRaisesRegex(ValueError, 'overlapping'):
                census.card_cursor_spans(card)

    def test_ramp_channels_and_order(self):
        def pack(row):
            return struct.pack('<16H', *row)

        colours = [0] + [(31-2*i)*0x421 for i in range(15)]
        data = pack(colours)
        self.assertEqual(census.colour_ramp_spans(bytes(32)+data, control=True), [[32, 64]])
        self.assertFalse(census.colour_ramp_spans(bytes(2)+data))
        self.assertFalse(census.colour_ramp_spans(data[:-1]))
        for pos, value in ((0, 1), (1, colours[2]), (4, colours[4] | 0x8000),
                           (6, colours[6]+3), (8, colours[8]-7), (15, 0)):
            with self.subTest(pos=pos):
                row = colours.copy()
                row[pos] = value
                self.assertFalse(census.colour_ramp_spans(pack(row)))
        with patch.object(census.random.Random, 'sample', lambda _, seq, n: seq), self.assertRaises(ValueError):
            census.colour_ramp_spans(data, control=True)

    def test_card_file_strings_require_order_and_argument_types(self):
        base = 0x80400000
        data = bytearray(256)
        bounds = {'card_first_flg_label': 8, 'dev_card_event_mode_format': 28,
                  'saved_checksum_label': 96, 'dev_card_slot_names': 152}
        names = {k: f'D_{base+offset:X}' for k, offset in bounds.items()}
        card = census.CardProgram(data, dict(container='main', foff=0, size=256, vma=base), [], names)
        fields = {0: b'%s%d\n', 20: b'#%d\n', 40: b'xy10:', 48: b'xy00:', 56: b'*',
                  60: b'xyz', 64: b'ABC', 88: b'%s%x\n', 136: b'ABCDEF-12345'}
        for i in range(5):
            fields[84-4*i] = f'{i:02}'.encode()
        for pos, s in fields.items():
            data[pos:pos+len(s)] = s
        struct.pack_into('<2I', data, 128, base+48, base+40)
        struct.pack_into('<6I', data, 152, *(base+84-4*i for i in range(6)))
        code = bytearray(124)
        struct.pack_into('<H', code, 0x38, 5)
        struct.pack_into('<III', code, 0x50, 0x3c018040, 0x220821, 0x8c250098)
        locations = {0x1c: 128, 0x3c: 136, 0x20: 128, 0x40: 56, 0x80: 60,
                     0x2c: 88, 0x78: 0, 0x28: 20}
        with patch.object(card, 'reader', return_value=code), patch.object(
                card, 'source', side_effect=lambda _, at, *args: locations[at]):
            opaque, structural = [], []
            spans = census.card_file_spans(card, opaque=opaque, structural=structural)
            strings = [[pos, pos+len(s)+1] for pos, s in fields.items()]
            self.assertEqual(spans, census.C.merge(strings + [[128, 136], [152, 176]]))
            self.assertEqual(sorted(opaque), [[0, 6], [20, 25], [40, 46], [48, 54], [60, 64],
                                              [64, 68], [88, 94], [136, 149]])
            full = [[0, 8], [20, 28], [40, 96], [128, 176]]
            self.assertEqual(sorted(structural), census.C.subtract(full, spans))
            for i in (20, 60, 65, 137):
                data[i] ^= 1
                self.assertEqual(census.card_file_spans(card), spans)
                data[i] ^= 1
            for i in (3, 23, 42, 46, 56, 63, 75, 84, 91, 128, 142, 172):
                with self.subTest(i=i), self.assertRaises(ValueError):
                    data[i] ^= 1
                    try:
                        census.card_file_spans(card)
                    finally:
                        data[i] ^= 1

    def test_card_layout_lengths_and_text_references(self):
        base = 0x80400000
        data = bytearray(200)
        names = {'card_dev_dialog_layouts': f'D_{base+80:X}'}
        card = census.CardProgram(data, dict(container='main', foff=0, size=200, vma=base), [], names)
        code = bytearray(256)
        init = bytearray(256)
        for at, off in ((0x40, 80), (0x68, 81), (0x20, 81), (0x2c, 82), (0x30, 83)):
            struct.pack_into('<III', init if at == 0x30 else code, at, 0x3c018040, 0x220821, 0x90220000 | off)
        char = chr(0x30b1).encode('shift_jis')
        data[0:6] = char*3
        data[8:14] = char+b'  '+char
        data[20:24] = bytes(range(4))
        struct.pack_into('<8B', data, 80, 3, 2, 2, 1, 3, 1, 0, 0)
        struct.pack_into('<8I', data, 88, *(base+i for i in (0, 8, 16, 16, 0, 16, 16, 16)))
        struct.pack_into('<6I', data, 120, 0x3800, 7, 0x05060000, 7, 7, 7)
        pos = {8: 20, 0xe0: 120, 0x18: 88, 0x50: 88}
        with patch.object(card, 'reader', side_effect=lambda name, *args: init if name.startswith('func_') else code), patch.object(
                card, 'source', side_effect=lambda _, at, *args: pos[at]):
            opaque, structural = [], []
            self.assertEqual(census.card_dialogue_spans(card, opaque=opaque, structural=structural),
                             [[0, 7], [8, 15], [16, 17], [20, 24], [80, 144]])
            self.assertEqual(structural, [[7, 8], [15, 16], [17, 20]])
            self.assertEqual(sorted(opaque), [[0, 7], [8, 15], [16, 17], [83, 84], [85, 86], [130, 132]])
            for i in (6, 7, 10, 23, 80, 81, 82, 88, 104, 124, 141):
                with self.subTest(pos=i), self.assertRaises(ValueError):
                    data[i] ^= 1
                    try:
                        census.card_dialogue_spans(card)
                    finally:
                        data[i] ^= 1
            with patch.object(census.random.Random, 'sample', lambda _, seq, n: seq), self.assertRaises(ValueError):
                census.card_dialogue_spans(card, control=True)
            code[0x2c] ^= 1
            with self.assertRaises(ValueError):
                census.card_dialogue_spans(card)

    def test_card_labels_and_adjacent_detail_copies(self):
        base = 0x80400000
        data = bytearray(512)
        glyph = chr(0x3047).encode('shift_jis')
        names = {}
        card = census.CardProgram(data, dict(container='main', foff=0, size=len(data), vma=base), [], names)
        locations = {0x18: 0, 0x68: 88, 0x20: 92, 0x34: 128, 0x78: 132, 0x13c: 24, 0x43c: 32,
                     0x17c: 184, 0x278: 188, 0x400: 192, 0x408: 194, 0x5c: 204, 0x64: 208,
                     0x44: 200, 0x9c: 212}
        for i, label in enumerate(('card_options_assert_format', 'card_window_slot_assert_format',
                                   'card_info_assert_format')):
            names[label] = f'D_{base+(80, 100, 216)[i]:X}'
        for i, pos in enumerate((76, 72, 68, 64, 84, 80, 180, 176)):
            struct.pack_into('<I', data, 4*i, base+pos)
        for i in (64, 68, 72, 76, 84, 88, 128, 176, 180, 184, 196, 200, 212):
            data[i:i+2] = glyph
        data[92:98] = glyph*3
        data[132:173] = bytes([9, 54, 10]) + glyph*19
        data[188] = 32
        data[192:194] = str(28).encode()
        data[204:208] = glyph*2

        def source(code, at, *args, **kwargs):
            if at == 0x34 and code == 'card_dev_build_remaining_saves_text':
                return 196
            return locations[at]

        with patch.object(card, 'reader', side_effect=lambda name, *a: name), \
                patch.object(card, 'source', side_effect=source), \
                patch.object(census, 'indexed_card_load', return_value=16):
            opaque, structural = [], []
            spans = census.card_label_spans(card, opaque=opaque, structural=structural)
            expected = [[i, i+3] for i in (64, 68, 72, 76, 84, 88, 128, 180, 184, 192, 196, 200, 212)]
            expected += [[92, 99], [132, 174], [204, 209]]
            self.assertEqual(sorted(opaque), sorted(expected))
            self.assertEqual(spans, census.C.merge(expected + [[16, 24], [80, 81], [188, 190]]))
            full = [[16, 24], [64, 100], [128, 216]]
            self.assertEqual(census.C.merge(structural), census.C.subtract(full, spans))
            for i in (133, 192):  # A control argument and a digit can both change.
                data[i] ^= 1
                self.assertEqual(census.card_label_spans(card), spans)
                data[i] ^= 1
            for i in (4, 20, 28, 66, 80, 133, 173, 177, 188, 194, 208):
                with self.subTest(i=i), self.assertRaises(ValueError):
                    data[i] ^= 64
                    try:
                        census.card_label_spans(card)
                    finally:
                        data[i] ^= 64
        for value in (bytes([9]), bytes([9, 10]), glyph[:1]):
            with self.assertRaises(ValueError):
                census.card_glyph_count(value)

    def test_coupled_panel_limits_and_permutations(self):
        base = 0x80400000
        data = bytearray(1024)
        rows = []
        spans = []
        for i in range(7):
            pos, target, end = i*40, 320+i*20, 4+i%6
            order = list(range(i%2, end+1))
            order[0], order[1] = order[1], order[0]
            rows.append(dict(container='main', foff=pos, size=40))
            struct.pack_into('<4I', data, pos+8, 0x3c058040, 0x24a50000+target,
                             3 << 26 | (0x80047358 >> 2 & 0x3ffffff), 0x24060000+end)
            data[target:target+len(order)] = bytes(order)
            spans.append([target, target+len(order)])
        card = census.CardProgram(data, dict(container='main', foff=0, size=len(data), vma=base), rows, {})
        self.assertEqual(census.card_order_spans(card, control=True), spans)
        for i in (10, 12, 16, 20, 321, 343):
            with self.subTest(i=i), self.assertRaises(ValueError):
                data[i] ^= 1
                try:
                    census.card_order_spans(card)
                finally:
                    data[i] ^= 1
        self.assertFalse(census.card_entry_order(bytes([2, 1, 4, 3]), 0, 4))

    def test_card_packet_loads_must_form_three_records(self):
        data = bytearray(128)
        names = {'card_background_border_packet_tag_bytes': 'D_80400030'}
        card = census.CardProgram(data, dict(container='main', foff=0, size=128, vma=0x80400000), [], names)
        struct.pack_into('<III', data, 4, 0x87879000, 0, 0x123456)
        for start in (16, 28):
            struct.pack_into('<III', data, start, 0x61610000, 0, 0x789abc)
        data[48:52] = bytes(range(4))

        def get_source(code, at, *args, **kwargs):
            start = {'card_background_init_prims': 4, 'card_background_init_overlay_prims': 16,
                     'card_background_init_selected_prims': 28}[code]
            return start+{8: 0, 0x18: 8, 0x20: 4, 0x24: 4}[at]

        with patch.object(card, 'reader', side_effect=lambda name, *a: name), \
                patch.object(card, 'source', side_effect=get_source), \
                patch.object(census, 'indexed_card_load', return_value=48):
            self.assertEqual(census.card_packet_spans(card), [[4, 40], [48, 52]])
            for i in (4, 6, 8, 15, 20, 24, 28, 36, 50):
                with self.subTest(i=i), self.assertRaises(ValueError):
                    data[i] ^= 1
                    try:
                        census.card_packet_spans(card)
                    finally:
                        data[i] ^= 1

    def test_derive_first_card_adapter_from_linked_code(self):
        data = bytearray(320)
        base = 0x80400000
        image = dict(container='main', foff=16, size=304, vma=base)
        names = {'card_dev_init': 'func_80400010', 'card_dev_create_or_reset_chooser': 'func_80400020'}
        rows = []
        for i, name in enumerate((
                'card_dev_open_normal_save_chooser', 'card_dev_open_dungeon_save_chooser', 'card_dev_open_file_management_chooser')):
            pos = 80+i*64
            symbol = f'func_{base+pos-16:X}'
            names[name] = symbol
            rows.append(dict(container='main', foff=pos, size=64, true_name=symbol))
            struct.pack_into('<I', data, pos+24, 0x0c100004)
            struct.pack_into('<II', data, pos+36, 0x0c100008, (0x24050001, 0x24050002, 0x2821)[i])
        struct.pack_into('<I', data, 16, base+64)
        card = census.CardProgram(data, image, rows, names)
        self.assertEqual(census.card_entry_spans(card), [[16, 20]])
        for pos in (16, 80, 104, 120, 184, 244, 248):
            with self.subTest(pos=pos), self.assertRaises(ValueError):
                data[pos] ^= 1
                try:
                    census.card_entry_spans(card)
                finally:
                    data[pos] ^= 1

    def test_empty_spawn_record_precedes_checked_floor_reads(self):
        block = 2048
        data = bytearray(40*block)
        pool = bytes(range(1, 9))*4
        data[:65] = bytes([0, 1])*16+pool+bytes([7])
        for i in range(1, 6):
            data[i*block:i*block+65] = bytes([i, i])*16+pool+bytes([7])
        ordinary = [[block, 40*block]]
        fill = [[65, block]]
        check = census.empty_floor_spawn_spans
        self.assertEqual(check(data, ordinary, fill, control=True), [[0, 65]])
        self.assertFalse(check(data, [[block, 39*block]], fill))
        self.assertFalse(check(data, ordinary, [[66, block]]))
        for index in (0, 1, 33, 64, block, block+64, 5*block+63):
            with self.subTest(index=index):
                data[index] ^= 32
                self.assertFalse(check(data, ordinary, fill))
                data[index] ^= 32

    def test_header_group_ends_follow_exactly_reproduced_pages(self):
        page = census.encode(bytes(range(168))*4)
        record = struct.pack('<4I', 0, 0, 1, 16)+page
        block = record+bytes(2048-len(record))
        data = bytearray(block*4)
        starts = list(range(0, len(data), 2048))
        check = census.single_page_headers
        self.assertEqual(check(data), [[at, at+16] for at in starts])
        self.assertFalse(check(data[2048:]))
        data[2048] = 17
        self.assertEqual(check(data), [[at+(8 if at == 2048 else 0), at+16] for at in starts])
        for i in (0, 8, 12, 16, 4096+len(record)-1):
            with self.subTest(i=i):
                data[i] ^= 1
                self.assertFalse(check(data))
                data[i] ^= 1
        self.assertFalse(check(data[:4096]+bytes(2048)+data[4096:]))

    def test_dispatch_requires_six_verified_copies_and_registered_entries(self):
        stride = 12*2048
        data = bytearray(7*stride)
        rows, text, assets = [], [], []
        for i in range(7):
            start, base = i*stride, 0x80170000-i*stride
            struct.pack_into('<I', data, start, base)
            text.append([start+64, start+704])
            pointers = []
            for j in range(10):
                rows.append(dict(container='dungeon', foff=start+64+64*j, true_name=f'func_{base+j*64:08X}'))
                pointers.append(base+j*64)
            pointers.insert(5, 0)
            struct.pack_into('<11I', data, start+800, *pointers)
            if i < 6:
                assets.append([start+800, start+844])
        check = census.linked_dispatch_spans
        self.assertEqual(check(data, text, assets, rows), [[6*stride+800, 6*stride+844]])
        self.assertFalse(check(data, text, assets[:-1], rows))
        self.assertFalse(check(data, text, assets, rows[:-1]))
        for pos in (stride, stride+804, 6*stride+820, 6*stride+824):
            with self.subTest(pos=pos):
                data[pos] ^= 1
                self.assertFalse(check(data, text, assets, rows))
                data[pos] ^= 1

    def test_paired_sequences_require_balanced_notes_and_aligned_end(self):
        header = struct.pack('>4sIH', b'pQES', 1, 480)+bytes((6, 5, 0, 4, 2))
        program = b''.join(bytes((0, 0xc0+i, 1)) for i in range(4))
        events = bytes([0, 0x92, 68, 20, 2, 68, 0])*64
        track = header+program+events
        end = bytes([0, 0xff, 47, 0])
        first = track+bytes([0x81, 0, 0xff, 47, 0])
        self.assertEqual(len(first) % 4, 0)
        start = 80
        data = bytearray(start)+first+track+end
        struct.pack_into('<II', data, 0, 64, 64+len(first))
        last = len(data)
        data.append(0)
        assets = [[start, last]]
        check = census.sequence_padding_spans
        self.assertEqual(check(data, assets), [[last, last+1]])
        self.assertFalse(check(data, [[start, last-1]]))
        for i in (4, start+15+12+5, last-1, last):
            with self.subTest(index=i):
                data[i] ^= 1
                self.assertFalse(check(data, assets))
                data[i] ^= 1
        self.assertIsNone(census.sequence_end(track+end[:-1], 0, len(track)+3))

    def test_status_label_terminators_reach_the_next_reference(self):
        pair = chr(0x30a6).encode('shift_jis')
        data = pair*2+bytes(4)+pair*3+bytes(2)
        check = census.ability_label_end
        self.assertEqual(check(data, [0, 8], 16), 14)
        for pos in (0, 4, 6, 14, 15):
            with self.subTest(pos=pos), self.assertRaises(ValueError):
                check(data[:pos]+bytes([1])+data[pos+1:], [0, 8], 16)
        with self.assertRaises(ValueError):
            check(data, [0, 4], 16)
        with self.assertRaises(ValueError):
            check(data, [0, 8], 15)

    def test_scenario_guards_must_match_every_continuation_exit(self):
        base = census.DRAFT_LINK_BASE
        pack = struct.pack
        data = bytearray()
        for _ in range(6):
            data += pack('<BIB', 0x4c, base+len(data), 0x16)
        data += pack('<BBIB', 0x34, 16, base+len(data)+7, 1)
        intro = len(data)
        data += bytes([0xf9, 2])
        for i in range(3):
            data += pack('<BI', 0x15, base+i*6)
        data.append(1)
        guards = len(data)
        table = guards+19
        for i in range(2):
            data += pack('<BHI', 0x2b, 42+i, base+table+13*i)
        data += pack('<BI', 0x17, base+table+26)
        bodies = len(data)+39
        for i in range(3):
            data += pack('<BBIBBIB', 0x34, 16, base+bodies+i*10, 0x34, 15, i, 1)
        for i in range(3):
            data += pack('<BBHBIB', 8, 0xc, 42+i, 0x15, base+6*(i+3), 0x23)
        parse = census.scenario_draft
        self.assertFalse(census.script_graph(data, base, [intro]))
        self.assertEqual(parse(data), (bodies, len(data)))
        self.assertEqual(census.scenario_draft_spans(data, [(0, len(data))], control=True), [[0, len(data)]])
        for pos in (1, 37, intro, guards+3, table-4, table+2, table+21, bodies+2, bodies+5, -1):
            with self.subTest(pos=pos):
                data[pos] ^= 1
                self.assertIsNone(parse(data))
                data[pos] ^= 1

    def test_draft_menus_reach_each_call_record_in_the_shared_pool(self):
        base = census.DRAFT_LINK_BASE
        data = bytearray()
        pool = 2*(5+15+3*6)+4
        pack = struct.pack
        for part in range(2):
            data += pack('<BI', 0x15, base+pool+part*6)
            arm = base+len(data)+15
            data += pack('<BBBIII', 0x19, 3, 0x1a, arm+12, arm, arm+6)
            for i in range(3):
                data += pack('<BI', 0x15, base+pool+6*(2+part*3+i))
                if part and i == 2:
                    data += pack('<BI', 0x17, arm-15)
                else:
                    data.append(1)
        for _ in range(8):
            data += pack('<BIB', 0x4c, base+len(data), 0x16)
        parse = census.draft_menu_pair
        self.assertEqual(parse(data), len(data))
        self.assertEqual(census.draft_menu_spans(data, [(0, len(data))], control=True), [[0, len(data)]])
        self.assertIsNone(parse(data[:-1]))
        for pos in (0, 1, 6, 8, 21, 39, pool-5, pool+2, -1):
            with self.subTest(pos=pos):
                data[pos] ^= 1
                self.assertIsNone(parse(data))
                data[pos] ^= 1
        struct.pack_into('<I', data, 21, base+pool)
        self.assertIsNone(parse(data))

    def test_flag_scenes_match_after_resolving_different_branch_addresses(self):
        def build(base):
            pack = struct.pack
            marker = 0xf9 if base else 5
            cases = 32 if base else 26
            data = bytearray(cases)
            data += pack('<BBBIBBBIB', 1, 0x34, 15, 1, 1, 0x34, 15, 2, 1)
            for i in range(4):
                data += bytes([marker, i])
                for _ in range(3):
                    next_ = base+len(data)+11
                    data += pack('<BBBII', 0x2c, 2, 0x1a, next_, next_)
                data.append(1)
            if not base:
                data += bytes([2, 3])
            data += bytes([8])
            if base:
                pool = base+len(data)+11
                data += pack('<BIBIB', 0x15, pool, 0x15, pool+6, 1)
                for _ in range(2):
                    data += pack('<BIB', 0x4c, base+len(data), 0x16)
                struct.pack_into('<BBI', data, 26, 0x34, 16, base+len(data))
                follow = base+26
                data += bytes([0x30])*4
            else:
                data.append(1)
                follow = len(data)
                data += bytes([1, 1])
            struct.pack_into('<BHIBHIBHIBI', data, 0, 0x2b, 10, follow, 0x2b, 15, base+cases,
                             0x2b, 16, base+cases+1, 0x17, base+cases+8)
            data += bytes([0x0f, 1, 5, 1])
            low = base+len(data)+34
            guards = pack('<BHIBHI', 0x18, 12, low+2, 0x18, 13, low)
            data += guards+pack('<BI', 0x17, low)+guards+bytes([1])
            data += bytes([8, 1])*4
            return data

        parse = census.flag_scene
        base = census.DRAFT_LINK_BASE
        left = build(base)
        right = build(0)
        shared, spans = parse(left, base, 0)
        self.assertEqual(spans, [[0, len(left)]])
        peer, parts = parse(right, 0, 0)
        self.assertEqual(peer, shared)
        self.assertEqual(parts, [[0, 185], [187, len(right)]])
        for pos in (0, 3, 11, 24, 30, 48, 53, -41, -12, -1):
            with self.subTest(pos=pos):
                left[pos] ^= 1
                changed = parse(left, base, 0)
                self.assertTrue(changed is None or changed[0] != peer)
                left[pos] ^= 1
        self.assertIsNone(parse(right[:-2]+bytes([0, 8]), 0, 0))

    def test_six_jumps_reconcile_a_new_flag_and_different_menu_endings(self):
        pack = struct.pack
        def build(base):
            data = bytearray(32)
            mark = 0xf9 if base else 5
            for i in range(3):
                data += bytes([mark, 9+i, 1, 0])
            init = len(data)
            for i in range(2 if base else 3):
                data += pack('<BH', 13, 22+i)
            word = len(data)+14
            data += pack('<BBIBBBIB', 0x34, 15, 0, 0x3a, 15, 0, base+word, 1)
            data += bytes(4+(-word % 4))
            third = len(data)
            for i in range(3):
                data += bytes([mark, 4+i, 1, 0])
            for _ in range(2 if base else 1):
                left = len(data)+11
                data += pack('<BBBII', 0x19, 2, 0x1a, base+left+1, base+left)
                data.append(1)
                if base:
                    data += pack('<BIB', 0x4c, base+len(data), 1)
                else:
                    data += pack('<BBIB', 0x2f, 0, len(data)+7, 1)
            for i, ptr in enumerate((init, 32, 36, third+4, third, third+8)):
                struct.pack_into('<BI', data, i*5, 0x17, base+ptr)
            return data

        base = census.DRAFT_LINK_BASE
        left, right = build(base), build(0)
        parse = census.six_jump_scene
        self.assertEqual(parse(left, base)[0], parse(right, 0)[0])
        block = 2048
        pair = left+bytes(block-len(left))+right+bytes(block-len(right))
        descriptors = [(0, block), (block, 2*block)]
        self.assertEqual(census.six_jump_spans(pair, descriptors, control=True),
                         [[0, len(left)], [block, block+len(right)]])
        for i in (1, 31, 40, 43, 44, 59, 64, -17, -5, -1):
            with self.subTest(i=i):
                left[i] ^= 1
                self.assertIsNone(parse(left, base))
                left[i] ^= 1
        right[41] += 1
        self.assertNotEqual(parse(left, base)[0], parse(right, 0)[0])

    def test_assembler_source_must_repeat_its_label_and_flag_operands(self):
        lines = [b'\tsection .data', b'\tinclude\tdefs1.equ', b'\tinclude\tdefs2.equ',
                 b'\txdef\tm_event', b'\txref\tfirst', b'\txref\tsecond', b'\txref\tlast',
                 b'm_event:', b'\tMODULE', b'\tDB\t24', b'\tDB\t(F_event)&$ff',
                 b'\tDB\t((F_event)>>$08)&$ff', b'\tDB']
        lines[6] += b'x'*(256-len(b'\r\n'.join(lines)))
        data = b'\r\n'.join(lines)+b''.join(struct.pack('<BI', 0x17, 296+i) for i in range(8))+bytes([1])*8
        parse = census.assembler_prefix
        self.assertEqual(parse(data), 256)
        self.assertEqual(census.assembler_prefix_spans(data, [(0, len(data))], control=True), [[0, 256]])
        for old, new in ((b'2.equ', b'1.equ'), (b'event:', b'other:'), (b'$08', b'$07'),
                         (b'F_event', b'F_other'), (b'\tDB\t24', b'\tDB\t23')):
            self.assertIsNone(parse(data.replace(old, new, 1)))
        self.assertIsNone(parse(data[:-1]))
        self.assertIsNone(parse(data[:261]+data[256:261]+data[266:]))

    def test_eight_jumps_require_both_variable_stores_and_exact_relocation(self):
        def image(base, start):
            pack = struct.pack
            data = bytearray(start+40)
            arms = []
            for i in range(3):
                arms.append(base+len(data))
                data += bytes([0xf9 if base else 5, i, 8, 1])
            if base:
                for _ in range(2):
                    addr = base+len(data)
                    data += pack('<BBBII', 25, 2, 26, addr+11, addr+14)
                    data += bytes([8, 11, 1])+pack('<BIB', 76, addr+14, 1)
            targets = list(range(len(data), len(data)+5))
            data += bytes([1])*5+bytes([0 if base else 13])*3
            data += bytes([49, 15, 22, 0])
            init = len(data)
            switch = init+15
            table = switch+16
            next_ = table+13
            word = next_+5
            second = (word+7) & ~3
            for pos in (word, second):
                data += pack('<BBBI', 58, 15, 0, base+pos)
            data.append(1)
            data += pack('<BBBIBBBIBB', 54, 1, 0, base+word, 71, 0, 1, base+table, 72, 0)
            data += pack('<IIIBBI', *arms, 1, 23, base+second+4)
            data += bytes(second+4-word)+bytes([22])
            for i, pos in enumerate([init, next_]+targets+[switch]):
                struct.pack_into('<BI', data, start+5*i, 23, base+pos)
            return data

        base = census.DRAFT_LINK_BASE
        left = image(base, 0)
        right = image(0, 64)
        pair = census.eight_jump_pair
        self.assertEqual(pair(left, right, 64)[:2], (len(left), [[64, 121], [124, 127], [128, len(right)]]))
        for i in (0, 16, 41, 52, 63, 74, 97, 107, 114, 127, 135, -2, -1):
            with self.subTest(i=i):
                left[i] ^= 1
                self.assertIsNone(pair(left, right, 64))
                left[i] ^= 1
        right[64+41] += 1
        self.assertIsNone(pair(left, right, 64))

    def test_scene_files_follow_numbered_paths_backwards_and_bound_every_index(self):
        base = census.DRAFT_LINK_BASE
        data = bytearray(4)
        for i in reversed(range(6)):
            data += b'\\a\\XX'+f'{i:02}.BIN'.encode()+bytes(1)
        table = len(data)
        for i in range(6):
            data += struct.pack('<II', 0x800000 | (base & 0x7fffff), base+4+(5-i)*12)
        indices = len(data)
        data += bytes([2, 3, 2, 5, 0, 0, 0, 0])
        files = census.scene_entry_files
        self.assertEqual(files(data, table, indices, 6), [[4, table], [table, len(data)]])
        for i in (4, 9, 15, table+2, table+12, -1):
            with self.subTest(i=i):
                data[i] ^= 1
                self.assertIsNone(files(data, table, indices, 6))
                data[i] ^= 1
        self.assertIsNone(files(data[:-1], table, indices, 6))
        data[indices] = 6
        self.assertIsNone(files(data, table, indices, 6))

    def test_relinked_scene_rows_preserve_fields_and_a_bijection_of_targets(self):
        base = census.DRAFT_LINK_BASE
        def rows(origin, refs):
            buf = bytearray()
            for i, ptr in enumerate(refs):
                buf += struct.pack('<HHIIIHH', 0x4000, 1, 1, origin+ptr, i+1, 64, 80)
                buf += bytes([0, 128])+bytes(18)
            return buf

        match = census.scene_row_correspondence
        left = rows(base, [12, 12, 17, 22])
        right = rows(0, [33, 33, 38, 43])
        self.assertEqual(match(left, right), {12: 33, 17: 38, 22: 43})
        self.assertIsNone(match(left, rows(0, [33, 38, 38, 43])))
        self.assertIsNone(match(left, rows(0, [33, 33, 38, 38])))
        for pos in (1, 4, 12, 19, 21, 36):
            right[pos] ^= 1
            self.assertIsNone(match(left, right))
            right[pos] ^= 1

    def test_scene_row_jumps_must_call_registered_functions(self):
        data = bytearray(512)
        pack = struct.pack
        base = census.DRAFT_LINK_BASE
        targets = list(range(12, 57, 5))+[62, 192, 480]
        struct.pack_into('<BI', data, 57, 0x17, base+62)
        data[62:64] = bytes([8, 1])
        data[72:80] = pack('<BBBIB', 0x2e, 22, 0x4c, base+256, 1)
        functions = {256, 480}
        for i in range(9):
            addr = 80+8*i
            functions.add(260+i*4)
            struct.pack_into('<BI', data, 12+5*i, 0x17, base+addr)
            data[addr:addr+8] = pack('<BIBBB', 0x4c, base+260+i*4, 0x48, 15, 1)
        data[192:204] = pack('<BIBBIB', 0x4c, base+480, 0x3e, 15, base+192, 1)
        read = census.scene_row_code
        self.assertEqual(read(data, 0, base, targets, functions)[3], 72)
        self.assertIsNone(read(data, 0, base, targets, functions-{276}))
        for pos in (12, 19, 58, 62, 73, 86, 143, 198, 200):
            with self.subTest(pos=pos):
                data[pos] ^= 1
                self.assertIsNone(read(data, 0, base, targets, functions))
                data[pos] ^= 1

    def test_numbered_sector_must_match_every_relocated_choice_and_marker(self):
        block = 2048
        base = census.DRAFT_LINK_BASE
        def body(mark, target):
            return struct.pack('<BBBBBII4B', mark, 9, 0x19, 2, 0x1a, target+13, target+15, 8, 1, 8, 1)

        buf = 24
        offset = 80
        header = bytearray(block)
        flags = bytes(range(8))
        header[32:40] = flags
        addresses = dict(devkit_runtime_scene_entries=8, devkit_runtime_scene_entry_indices=16,
                         row_flag_and_list_links=32, row_entry_step_bits=40)
        struct.pack_into('<I', header, 8, 1 << 23 | (base+buf & 0x7fffff))
        struct.pack_into('<I', header, buf, 1)
        struct.pack_into('<I', header, 60, base+buf+4)
        program = 0, header, addresses.__getitem__
        peer = bytearray(block)
        peer[:8] = flags
        struct.pack_into('<I', peer, 28, offset)
        peer[offset:offset+17] = body(5, offset)
        page = bytearray(block)
        struct.pack_into('<I', page, 0, 2)
        page[4:21] = body(0xf9, base+buf+4)
        data = header+page+peer
        read = census.numbered_script_spans
        self.assertEqual(census.C.merge(read(data, program, block*2, control=True).observed),
                         [[block, block+21], [block*2+offset, block*2+offset+17]])
        for i in (block, block+5, block+9, block*2+8, block*2+28, block*2+offset+13):
            with self.subTest(i=i):
                data[i] ^= 1
                with self.assertRaises(ValueError):
                    read(data, program, block*2)
                data[i] ^= 1
        self.assertIsNone(census.devkit_script_body(bytes([1, 1, 1]), 0, False))
        self.assertIsNotNone(census.devkit_script_body(bytes([8, 1, 8, 1]), 0, False))

    def test_local_scene_graph_relocates_the_final_variable_as_well_as_branches(self):
        base = census.DRAFT_LINK_BASE
        data = bytearray([0xf9, 7, 1, 0])
        data += struct.pack('<BBBI', 0x36, 0, 0, base+17)
        data += struct.pack('<BIB', 0x15, base, 0x16)
        data += bytes(7)
        parse = census.local_scene_code
        rebuilt, spans = parse(data, 0, len(data), 32)
        self.assertEqual(spans, [[0, 3], [4, 17], [17, 24]])
        self.assertEqual(rebuilt[0], 5)
        self.assertEqual(struct.unpack_from('<I', rebuilt, 7)[0], 49)
        self.assertEqual(struct.unpack_from('<I', rebuilt, 12)[0], 32)
        for pos in (0, 3, 4, 7, 11, 12, 16, 19, 23):
            with self.subTest(pos=pos):
                data[pos] ^= 1
                self.assertIsNone(parse(data, 0, len(data), 32))
                data[pos] ^= 1

    def test_fixed_scene_flags_link_to_the_matching_relative_programs(self):
        def make(origin):
            pack = struct.pack
            data = bytearray(64)
            callback = 12 if origin else 44
            struct.pack_into('<IHBIBBIBBB', data, callback-12, origin+248, 0x162e, 76, origin+252,
                             1, 76, origin+256, 72, 15, 1)
            first = 28 if origin else 0
            for i in range(3):
                data[first+i*4:first+i*4+4] = bytes([0xf9 if origin else 5, 2+i, 8, 1])
            data += bytes(8)+pack('<4HII', 10, 11, 12, 13, 0, origin+80)
            data += pack('<3I', 15, 16, 17)+bytes(8)
            for i in range(3):
                data += pack('<II', origin+first+4*i, 1)
                if i < 2:
                    data += bytes(8)
            header = len(data)
            data += pack('<4HI', 11, 14, 128, 256, 22)+bytes(4 if origin else 12)+pack('<I', 1)
            row = len(data)
            for target in (header, callback):
                data += pack('<HHIIIHH', 0x4000, 1, 1, origin+target, 15, 128, 192)
            data += bytes([0, 128])+bytes(18)
            return data, origin, 64, header, row, {248, 252, 256}

        parse = census.fixed_scene_signature
        left, right = make(census.DRAFT_LINK_BASE), make(0)
        linked, relative = parse(*left), parse(*right)
        self.assertEqual(linked[:2], relative[:2])
        self.assertEqual(linked[4:], relative[4:])
        for i in (3, 16, 64, 74, 84, 93, 109, 112, 124, -52, -32, -19):
            with self.subTest(i=i):
                left[0][i] ^= 1
                self.assertIsNone(parse(*left))
                left[0][i] ^= 1

    def test_scene_reporter_copy_needs_the_whole_source_and_all_format_arguments(self):
        block = bytearray()
        fields = []
        for value in (b'%s %d\n', b'aa', b'bb', b'cc', b'%s %d\n', b'x.c'):
            fields.append(len(block))
            block += value+bytes(4-len(value) % 4)
        size = len(block)
        data = block*2
        check = census.scene_reporter_copy
        args = fields, size, [size, size*2]
        valid = [[size, size*2]]
        self.assertEqual(check(data, *args, valid), [[0, size]])
        with self.assertRaises(ValueError):
            check(data, *args, [[size+1, size*2]])
        data[size+fields[2]] ^= 1
        with self.assertRaises(ValueError):
            check(data, *args, valid)
        block[1] = ord('x')
        with self.assertRaises(ValueError):
            check(block*2, *args, valid)

    def test_uninstalled_choice_requires_two_distinct_complete_arms(self):
        base = census.scene_read_spans.TOWN_SCENE_BASE
        page = bytearray(struct.pack('<IBBBII', 8, 25, 2, 26, base+15, base+20))
        page += bytes([8, 10, 11, 17, 1, 8, 10, 17, 1])
        parse = census.two_way_cache_program
        self.assertTrue(parse(page, base))
        self.assertFalse(parse(page, base+1))
        self.assertFalse(parse(page+bytes(1), base))
        for pos in (0, 4, 5, 6, 7, 11, 15, 19, 20, 23):
            with self.subTest(pos=pos):
                page[pos] ^= 1
                self.assertFalse(parse(page, base))
                page[pos] ^= 1

    def test_early_sector_choices_recover_a_unique_base_and_distinct_entries(self):
        block = 2048
        link = 0x80017000
        def body(mark, addr, count, key):
            prefix = bytes([mark, key])+bytes([8])*count
            loc = addr+len(prefix)+11
            return prefix+struct.pack('<BBBII4B', 0x19, 2, 0x1a, loc+(3 if key==2 else 2), loc, 8, 1, 8, 1)

        data = bytearray(5*block)
        peer = 4*block
        drafts = [(peer, len(data))]
        for i, off in enumerate((0, 100, 200, 300)):
            pos = i*block
            struct.pack_into('<I', data, pos, i+9)
            left = body(0xf9, link+4, i+10, i)
            data[pos+4:pos+4+len(left)] = left
            if i != 2:
                right = body(5, off, i+10, i)
                data[peer+off:peer+off+len(right)] = right
                struct.pack_into('<BBI', data, peer+off+50, 1, 0x17, off)
        read = census.early_scene_pages
        result, first, origin, base, _ = read(data, drafts, control=True)
        self.assertEqual((first, origin, base), (0, link, peer))
        self.assertEqual(census.C.merge(result.observed), [[0, 31], [block, block+32], [3*block, 3*block+34],
                                  [peer, peer+27], [peer+100, peer+128], [peer+300, peer+330]])
        for i in (2*block, 2*block+25, 3*block+5, peer+110, peer+152, peer+325):
            with self.subTest(i=i):
                data[i] ^= 1
                with self.assertRaises(ValueError):
                    read(data, drafts)
                data[i] ^= 1

    def test_early_helpers_have_separate_callers_after_relocation(self):
        block, origin = 2048, 0x80017000
        peer = bytearray(128)
        page = bytearray(4)
        last = bytes([5, 9])+bytes([8])*13+bytes([1])
        peer[24:40] = last
        def align(buf):
            buf.extend(bytes(-len(buf) % 4))

        roots = []
        for data, base, first in ((peer, 0, 40), (page, origin, 4)):
            helpers = []
            for i in range(2):
                helpers.append(first+7*i+base)
                data[first+7*i:first+7*i+7] = struct.pack('<BBIB', 0x34, 1, i, 0x16)
            if base:
                align(data)
                data.extend(bytes([0xf9, 9])+bytes([8])*14+bytes([1]))
            for i in range(7):
                if not base:
                    roots.append(len(data))
                data.extend([0xf9 if base else 5, 9])
                data.extend(bytes([8])*(14+(i == 0 and not base)))
                if i in (2, 3):
                    data.extend(struct.pack('<BI', 0x15, helpers[i-2]))
                data.append(1)
                if i != 6:
                    align(data)
        struct.pack_into('<7IBBI', peer, 90, *roots, 1, 0x17, 24)
        data = bytearray(4*block)
        pos, base = 2*block, len(data)
        data[pos:pos+len(page)] = page
        data[pos+block+4:pos+block+20] = bytes([0xf9])+last[1:]
        dispatch = [[base+90, base+119], [base+124, base+128]]
        early = ([], 0, origin, base, peer)
        read = census.early_handler_spans
        spans = read(data, early, dispatch, control=True)
        self.assertEqual(spans[0], [pos, pos+18])
        self.assertEqual(spans[-1], [base+119, base+128])
        for i in (40, 49, 90, 120, 126, roots[2]+17, roots[4]+1, roots[6]+3):
            with self.subTest(i=i):
                peer[i] ^= 1
                with self.assertRaises(ValueError):
                    read(data, early, dispatch)
                peer[i] ^= 1
        with self.assertRaises(ValueError):
            read(data, early, dispatch[1:])

    def test_bounded_messages_need_a_consistent_choice_and_exact_ends(self):
        start = 0x83
        prefix = bytes([0, 5, 9])+bytes([0x81, 0x40])*24
        first = start+len(prefix)+11
        data = bytearray(prefix+struct.pack('<BBBII4B', 0x19, 2, 0x1a, first, first+2, 8, 1, 8, 1))
        data += bytes(-(start+len(data)) % 4)
        read = census.bounded_messages
        self.assertTrue(read(data, start, {}))
        self.assertFalse(read(data, start+1, {}))
        self.assertFalse(read(data+bytes(4), start, {}))
        for i in (0, 1, 3, len(prefix)+1, len(prefix)+2, len(prefix)+3, len(prefix)+7):
            with self.subTest(i=i):
                saved = data[i]
                data[i] = 0xff
                self.assertFalse(read(data, start, {}))
                data[i] = saved
        data[3:5] = bytes([0x86, 0xa1])
        self.assertFalse(read(data, start, {}))
        self.assertTrue(read(data, start, {bytes(data[3:5]): 4}))

    def test_draft_fragments_require_both_option_markers_and_an_intact_sibling(self):
        read = census.partial_menu
        chars = bytes([0x81, 0x40])*24
        for pair in (True, False):
            prompt = bytes([5, 2])+chars+bytes([17, 8, 11, 10, 11])+bytes([10])*pair
            header = bytes([0x19, 2, 0x1a])
            def arms(at):
                return struct.pack('<II4B', at+10, at+8, 8, 1, 8, 1)

            data = bytearray(prompt)
            if pair:
                data += arms(len(prompt))
                data += bytes(-len(data) % 4)
                change = len(prompt)
            else:
                data += header+struct.pack('<IB', len(prompt)+7, 8)
                data += chars+bytes([5, 2, 1])
                change = len(prompt)+3
            end = len(data)
            data += prompt+header+arms(end+len(prompt)+3)
            self.assertTrue(read(data, 0, end, end, {}, pair=pair))
            self.assertFalse(census.script_graph(data, 0, [0]))
            for i in (len(prompt)-1, change, end+len(prompt)+3):
                with self.subTest(pair=pair, i=i):
                    data[i] ^= 1
                    self.assertFalse(read(data, 0, end, end, {}, pair=pair))
                    data[i] ^= 1

    def test_post_table_programs_end_exactly_at_variables_and_clear_stops(self):
        data = bytearray(352)
        for i in range(8):
            data[32*i:32*i+15] = bytes([5, i])+bytes([8])*12+bytes([1])
        sections = []
        for i in range(3):
            start = pos = 256+i*32
            for j in range(i*3, min(i*3+3, 8)):
                struct.pack_into('<BIB', data, pos, 0x17, 32*j, 1)
                pos += 6
            sections.append((start, pos))
        read = census.post_table_programs
        self.assertEqual(read(data, sections), [[32*i, 32*i+15] for i in range(8)]+
                         [[256, 274], [288, 306], [320, 332]])
        self.assertFalse(read(data, sections, 4))
        for i in (0, 256, 263, 274, 325):
            with self.subTest(i=i):
                data[i] ^= 1
                self.assertFalse(read(data, sections))
                data[i] ^= 1
        struct.pack_into('<I', data, 257, 32)
        self.assertFalse(read(data, sections))

    def test_draft_series_needs_contiguous_branches_and_separate_terminators(self):
        read = census.draft_series
        origin = 0x240
        chars = bytes([0x81, 0x40])*14
        marked = bytes([5, 9])+chars+bytes([10, 1])
        data = bytearray(marked*2)
        self.assertEqual(read(data, origin, [], {}), [[origin, origin+32], [origin+32, origin+64]])
        data[1] = 64
        self.assertFalse(read(data, origin, [], {}))
        prefix = bytes([5, 6])+chars*5
        pos = origin+len(prefix)+11
        prompt = bytearray(prefix+struct.pack('<BBBII4B', 0x19, 2, 0x1a, pos, pos+2, 8, 1, 8, 1))
        end = origin+len(prompt)
        prompt += bytes([0x79])*(-len(prompt) % 4)
        self.assertEqual(read(prompt, origin, [], {}), [[origin, end]])
        for i in (len(prefix)+1, len(prefix)+3, len(prefix)+7, len(prefix)+11, len(prefix)+14):
            with self.subTest(i=i):
                prompt[i] ^= 1
                self.assertFalse(read(prompt, origin, [], {}))
                prompt[i] ^= 1
        field = chars+chars[:4]+bytes([51, 49, 17, 1])
        self.assertFalse(read(marked+field+marked, origin, [], {}))
        self.assertEqual(read(marked+field+marked, origin, [[origin+32, origin+68]], {}),
                         [[origin, origin+32], [origin+68, origin+100]])

    def test_jump_directory_rows_need_distinct_handlers_and_all_initializers(self):
        page = bytearray(2048)
        data = bytearray(512)
        tables = []
        for i in range(8):
            start = 64*i
            page[32*i:32*i+15] = b''.join(struct.pack('<BI', 0x17, start+j) for j in (0, 20, 32))
            if i:
                page[32*i-3:32*i] = bytes([3, 2, 1])
            for j in (20, 32):
                tables.append((start+j, start+j+12, start+44, start, []))
        read = census.draft_jump_rows
        rows = read(page)
        self.assertEqual(len(rows), 8)
        bind = census.bind_jump_rows
        self.assertEqual(bind(data, rows, tables, [], []), [])
        self.assertIsNone(bind(data, rows, tables, [], [], 1))
        self.assertIsNone(bind(data, rows[:-1], tables, [], []))
        for i in (0, 1, 7, 28, 32):
            with self.subTest(i=i):
                page[i] ^= 1
                bad = read(page)
                self.assertTrue(not bad or bind(data, bad, tables, [], []) is None)
                page[i] ^= 1

    def test_directory_remainders_must_come_from_the_same_checked_sector(self):
        first, at = 2048, 4096
        rows = [(32*i, 32*i+10, []) for i in range(9)]
        data = bytearray(6144)
        directory = [], 0, at, rows
        for base in (first, at):
            for i, _, _ in rows[1:]:
                data[base+i-3:base+i] = bytes([1, i//2, 9])
        read = census.jump_directory_copies
        expected = [[at+i-3, at+i] for i, _, _ in rows[1:]]
        valid = [[first, at]]
        self.assertEqual(read(data, directory, valid, control=True), expected)
        observed = []
        self.assertEqual(read(data, directory, [[first+30, at]], structural=observed), expected[1:])
        self.assertEqual(observed, expected[:1])
        self.assertFalse(read(data, directory, []))
        data[at+31] ^= 1
        self.assertFalse(read(data, directory, valid))
        data[at+31] ^= 1
        data[:first] = data[first:at]
        self.assertFalse(read(data, directory, valid))

    def test_relative_dispatch_requires_initialized_words_and_handler_boundaries(self):
        sector = bytearray(2048)
        for i in range(4):
            start = 80*i
            slot = start+60
            struct.pack_into('<BHBHBBIBBBIB', sector, start, 0x0d, 10, 0x0d, 12,
                             0x34, 15, 0, 0x3a, 15, 0, slot, 1)
            pos = start+20
            struct.pack_into('<BB', sector, pos, 0x36, 1)
            pos += 2 + i%2
            table = pos+13
            struct.pack_into('<IBBBIBB', sector, pos, slot, 0x47, 0, 1, table, 0x48, 0)
            for j in range(3):
                target = 512 + 4*(i*3+j)
                struct.pack_into('<I', sector, table+4*j, target)
                struct.pack_into('<BBB', sector, target, 5, i, 1)
            sector[table+12] = 1
        drafts = [(0, len(sector))]
        spans = census.draft_dispatch_spans(sector, drafts)
        self.assertIn([0, 48], spans)
        self.assertIn([80, 129], spans)
        self.assertIn([512, 515], spans)
        self.assertIn(census.DRAFT_DISPATCH, census.STRUCTURE_ONLY)
        self.assertNotIn(census.DRAFT_DISPATCH, census.CHECKED_CLASSES)
        for offset in (12, 15, 22, 28, 29, 34, 35, 60, 512):
            with self.subTest(offset=offset):
                bad = sector.copy()
                bad[offset] ^= 1
                self.assertEqual(census.draft_dispatch_spans(bad, drafts), [])
        struct.pack_into('<I', sector, 35, 19)
        self.assertEqual(census.draft_dispatch_spans(sector, drafts), [])

    def test_moved_sections_relocate_internal_pointers_and_omit_edits(self):
        data = bytearray(6144)
        base = census.DRAFT_LINK_BASE
        shift = 32
        peer = 2048+shift
        drafts = [(0, 2048), (4096, 6144)]
        for i in range(14):
            pos, dest = 16+i*32, 8+i*23
            struct.pack_into('<I', data, pos, base+dest)
            struct.pack_into('<I', data, peer+pos, shift+dest)
        data[40], data[peer+40] = 0xf9, 5
        data[71] = 1
        self.assertEqual(census.C.merge(census.moved_script_spans(data, drafts, control=True).observed),
                         [[8, 71], [72, 436], [peer+8, peer+71], [peer+72, peer+436]])
        data[210:250] = data[peer+210:peer+250] = bytes(range(40))
        found = census.moved_script_spans(data, drafts)
        self.assertEqual(found.copies(data, []), [])
        self.assertEqual(found.copies(data, [[210, 250]]), [[peer+210, peer+250]])
        damaged = data.copy()
        damaged[peer+230] ^= 1
        found = census.moved_script_spans(damaged, drafts)
        self.assertEqual(found.copies(damaged, [[210, 250]]), [])
        data[210:250] = data[peer+210:peer+250] = bytes(40)
        for offset in (peer+80, peer+113, peer+178):
            with self.subTest(offset=offset):
                damaged = data.copy()
                damaged[offset] ^= 1
                self.assertEqual(census.C.merge(census.moved_script_spans(damaged, drafts).observed), [])
        ambiguous = data.copy()
        for i in range(14):
            pos, dest = 16+i*32, 8+i*32
            struct.pack_into('<I', ambiguous, pos, base+dest)
            struct.pack_into('<I', ambiguous, peer+pos, shift+dest)
        self.assertEqual(census.C.merge(census.moved_script_spans(ambiguous, drafts).observed), [])
        data[peer+250:peer+270] = bytes([1]*20)
        self.assertEqual(census.C.merge(census.moved_script_spans(data, drafts).observed), [])

    def test_moved_script_needs_four_links_across_the_sector_cut(self):
        data = bytearray(10240)
        peer = 4096 + 80
        drafts = [(0, 2048), (8192, 10240)]
        refs = [(24+28*i, 20+17*i) for i in range(15)]
        refs += [(600+4*i, 2080+8*i) for i in range(4)]
        refs.append((2496, 2208))
        for pos, target in refs:
            struct.pack_into('<I', data, pos, census.DRAFT_LINK_BASE + target)
            struct.pack_into('<I', data, peer+pos, 80 + target)
        self.assertEqual(census.C.merge(census.moved_script_spans(data, drafts).observed), [[20, 2500], [peer+20, peer+2500]])
        data[peer+608] ^= 1
        self.assertEqual(census.C.merge(census.moved_script_spans(data, drafts).observed), [[20, 420], [peer+20, peer+420]])

    def test_indexed_draft_agrees_on_table_width_and_stub_destinations(self):
        data = bytearray(2048)
        struct.pack_into('<BIBI', data, 0, 0x17, 16, 0x17, 80)
        struct.pack_into('<BIBIB', data, 16, 0x15, 32, 0x15, 176, 1)
        for i, pos in enumerate((32, 80, 128, 176)):
            table = pos + 9
            struct.pack_into('<BBBIBB', data, pos, 0x47, 1, 0, table, 0x48, 1)
            for case in range(4):
                if i in (0, 3):
                    target = table + 16 + 4*case
                    struct.pack_into('<4B', data, target, 0x33, 15, 0, 0x16)
                else:
                    target = 224 + i*32 + 4*case
                    struct.pack_into('<3B', data, target, 5, i, 1)
                struct.pack_into('<I', data, table + case*4, target)
        spans = census.indexed_draft(data)
        self.assertIn([32, 73], spans)
        self.assertIn([256, 259], spans)
        self.assertEqual(census.C.merge(census.indexed_draft_spans(data).observed), [])
        self.assertEqual(census.C.merge(census.indexed_draft_spans(data*2).observed),
                         spans + [[x+2048, y+2048] for x, y in spans])
        self.assertEqual(census.indexed_draft_spans(data*2).copies(data*2, []), [])
        alternate = data.copy()
        alternate[290] = 0  # Text return and end-message are both valid endpoints.
        self.assertEqual(census.indexed_draft(alternate), spans)
        for offset in (0, 17, 40, 45, 57, 89, 137, 179, 200, 261, 289):
            with self.subTest(offset=offset):
                damaged = data.copy()
                damaged[offset] ^= 1
                self.assertEqual(census.indexed_draft(damaged), [])

    def test_polygon_declarations_require_consecutive_tags_and_typed_members(self):
        types = [census.polygon_definition(12+i, kind) for i, kind in enumerate(('G3G', 'NF3', 'NG3'))]
        fields = types[1]
        self.assertEqual(struct.unpack_from('<IBHHI', fields[0]), (0, 0x94, 10, 8, 16))
        self.assertEqual([struct.unpack_from('<I', f)[0] for f in fields[1:-2]],
                         [*range(8), 8, 10, 12, 14])
        self.assertEqual(struct.unpack_from('<IBHHI', fields[-2]), (16, 0x96, 102, 0, 16))
        body = b''.join(f for records in types for f in records)
        tail = b''.join(census.polygon_definition(11, 'F3G')[-12:])
        head = b''.join(census.polygon_definition(15, 'NF4'))[:86]
        start = 2048 - len(head) - len(body) - len(tail)
        image = bytearray(start) + tail + body + head
        self.assertEqual(census.polygon_debug_spans(image, control=True), [[start, 2048]])
        self.assertIn(census.POLYGON_DEBUG, census.CHECKED_CLASSES)
        pos = start + len(tail) + sum(map(len, types[0]))
        for i in (0, 9, 15, 21, 28, sum(map(len, fields))-1):
            with self.subTest(i=i):
                bad = image.copy()
                bad[pos+i] ^= 1
                self.assertEqual(census.polygon_debug_spans(bad), [])
        fields[1], fields[2] = fields[2], fields[1]
        self.assertEqual(census.polygon_debug_spans(b''.join(f for records in types for f in records)), [])
        image[-1] ^= 1
        self.assertEqual(census.polygon_debug_spans(image), [[start, 2048-len(head)]])
        image[start+len(tail)-1] ^= 1
        self.assertEqual(census.polygon_debug_spans(image), [[start+len(tail), 2048-len(head)]])

    def test_exit_object_sets_match_the_one_based_transition_map(self):
        base = census.scene_read_spans.TOWN_SCENE_BASE
        image = bytearray(184)
        tables = [base+16+i*56 for i in range(3)]
        struct.pack_into('<3I', image, 4, *tables)
        for rank, table in enumerate(tables, 1):
            struct.pack_into('<I', image, table-base, rank << 24 | 0x800000)
            self.assertEqual(census.exit_object_set(image, base, rank), table)
        for rank in (0, 4):
            self.assertIsNone(census.exit_object_set(image, base, rank))
        for offset in (-4, 1, len(image)-12):
            self.assertIsNone(census.exit_object_set(image, base+offset, 1))
        for index in (0, 8, 9, 72, 74, 75, 100, 127):
            with self.subTest(index=index):
                damaged = image.copy()
                damaged[index] ^= 1
                self.assertIsNone(census.exit_object_set(damaged, base, 2))
        struct.pack_into('<I', image, 8, tables[0])
        self.assertIsNone(census.exit_object_set(image, base, 1))
        self.assertIn(census.EXIT_HOME, census.CHECKED_CLASSES)

    def test_home_side_doors_require_agreeing_rank_tables_and_direct_entries(self):
        scene = census.scene_read_spans
        base = scene.TOWN_SCENE_BASE
        image = bytearray(384)
        tables = [base, base+12]
        ranks = (1, 2)
        for i, rank in enumerate(ranks):
            entry, spawn, dest, header = 32+32*i, 112+48*i, 232+20*i, 300+8*i
            for table in tables:
                struct.pack_into('<I', image, table-base+i*4, base+entry)
            struct.pack_into('<5I', image, entry, rank << 24 | 0x800000, 0, 0, 0, base+spawn)
            struct.pack_into('<BBHBBBBIIHH', image, spawn, 0, 0x40, 1, 3, 0, 0, 0, base+dest,
                             scene.TOWN_DOOR_CALLBACK_ID, 64, 32)
            image[spawn+21] = 0x80
            struct.pack_into('<HH4xI', image, dest, 12, 60+i, base+header)
            struct.pack_into('<II', image, header, 0x816000, 42+i)
        self.assertEqual(census.home_side_rooms(image, tables, ranks), {60: (0x816000, 42), 61: (0x816000, 43)})
        for index in (12, 35, 40, 48, 113, 114, 119, 120, 124, 133, 232, 240, 254):
            with self.subTest(index=index):
                damaged = image.copy()
                damaged[index] ^= 1
                with self.assertRaises(ValueError):
                    census.home_side_rooms(damaged, tables, ranks)

    def test_script_graph_follows_all_choice_offsets_and_native_operands(self):
        origin = 0x2000
        data = bytearray(40)
        # Two inline targets. The first branch calls a subroutine,
        # the other branches conditionally to the same native call.
        struct.pack_into('<BBBII', data, 0, 0x19, 2, 0x1a, origin+11, origin+20)
        struct.pack_into('<BIB', data, 11, 0x15, origin+35, 1)
        struct.pack_into('<BBIB', data, 20, 0x3e, 14, origin+28, 1)
        struct.pack_into('<BIB', data, 28, 0x4c, 0x3000, 1)
        struct.pack_into('<BI', data, 35, 0x17, origin+28)
        self.assertEqual(census.script_graph(data, origin, [0]),
                         {0: 11, 11: 16, 16: 17, 20: 26, 26: 27, 28: 33, 33: 34, 35: 40})
        for index, value in ((1, 1), (1, 80), (7, 9), (7, 40), (11, 0x7f),
                             (21, 16), (22, 31), (36, 32)):
            with self.subTest(index=index):
                damaged = data.copy()
                damaged[index] = value
                self.assertFalse(census.script_graph(damaged, origin, [0]))
        self.assertFalse(census.script_graph(data[:-1], origin, [0]))
        self.assertFalse(census.script_graph(data, origin, [0, 30]))

    def test_script_graph_checks_variables_motion_and_glyph_boundaries(self):
        data = bytes([15, 0, 15, 2, 1, 0x81, 0x40, 0x33, 1, 15, 1])
        self.assertEqual(census.script_graph(data, 0, [0]), {0: 2, 2: 5, 5: 7, 7: 10, 10: 11})
        for invalid in ([15, 1], [0x81], [0x81, 1], [0x33, 0, 16, 1], [0x4c, 1, 1], [0x1a]):
            self.assertFalse(census.script_graph(bytes(invalid), 0, [0]))

    def test_room_position_id_must_select_a_result_inside_the_cache(self):
        base = census.scene_read_spans.TOWN_SCENE_BASE
        buffer = base+336
        module = bytearray(512)
        struct.pack_into('<5I', module, 28, 0x0a800000, 0, base+300, buffer+56, base+68)
        struct.pack_into('<I', module, 68+16+4, base+128)
        struct.pack_into('<HH', module, 128, base>>16, (base+180) & 0xffff)
        struct.pack_into('<HHIHHI', module, 180, 6, 0, buffer+8, 7, 0, buffer+20)
        digest = hashlib.sha256(module[128:132]).hexdigest()
        with patch.dict(census.ROOM_EVENT_TABLES, {10: (1, 1, 7, 4, 0, 2, digest)}):
            def locate(image):
                return census.script_map_source(image, 10, base, buffer)
            self.assertEqual(locate(module), (base+300, 64, 20))
            for index in (30, 36, 44, 88, 130, 185, 188, 193):
                with self.subTest(index=index):
                    damaged = module.copy()
                    damaged[index] ^= 1
                    with self.assertRaises(ValueError):
                        locate(damaged)

    def test_hut_door_requires_indexed_spawn_and_agreeing_rank_targets(self):
        scene = census.scene_read_spans
        base = scene.TOWN_SCENE_BASE
        ranks = list(range(37, 42))
        data = bytearray(272)
        struct.pack_into('<5I', data, 4, 0x01800000, 0, 0, 0, base+32)
        struct.pack_into('<BBHBBBBIIHH', data, 32, 0, 0x40, 1, 3, 0, 0, 1, base+80,
                         scene.TOWN_DOOR_CALLBACK_ID, 12, 30)
        data[53] = 0x80
        for i, rank in enumerate(ranks):
            struct.pack_into('<I', data, 80+4*i, base+112+20*i)
            struct.pack_into('<HH4xI', data, 112+20*i, 12, rank, base+228)
        struct.pack_into('<II', data, 228, 1 << 23, 95)
        self.assertEqual(census.hut_door_descriptor(data, base+4, ranks), (1 << 23, 95))
        for pos in (4, 12, 20, 33, 34, 37, 39, 40, 44, 53, 80, 112, 114, 200):
            with self.subTest(pos=pos):
                damaged = data.copy()
                damaged[pos] ^= 1
                with self.assertRaises(ValueError):
                    census.hut_door_descriptor(damaged, base+4, ranks)
        struct.pack_into('<I', data, 200, base+236)
        with self.assertRaisesRegex(ValueError, 'different modules'):
            census.hut_door_descriptor(data, base+4, ranks)

    def test_object_cache_uses_choice_spawn_end_and_cd_ordinal(self):
        base = census.scene_read_spans.TOWN_SCENE_BASE
        room, first = 24, 100
        script = bytearray(4096)
        struct.pack_into('<I', script, 2048, 8)
        script[2084] = 1
        module = bytearray(512)
        struct.pack_into('<5I', module, 32, (room << 24) | 0x800000, 0, base+128, base+352, base+96)
        struct.pack_into('<4I', module, 96, base+16, base+24, base+164, 4)
        struct.pack_into('<II', module, 128, 0, first+1)
        module[165], module[185] = 0x40, 0x80

        def check(m, r=room, active=()):
            return census.cache_object_payloads(script, first, m, base+32, base+312, r, active)

        self.assertEqual(check(module), [[2048, 2096]])
        blocked = module.copy()
        struct.pack_into('<I', blocked, 108, 1)
        self.assertEqual(check(blocked), [])
        self.assertEqual(check(module, room+1), [])
        self.assertEqual(check(module[:192]), [])
        for pos in (32+8, 32+12, 32+16, 96, 104, 128, 132, 184, 185):
            with self.subTest(pos=pos):
                broken = bytearray(module)
                broken[pos] ^= 1
                self.assertEqual(check(broken), [])
        module[165] = 0x80
        self.assertEqual(check(module), [])
        module[165] = 0x40
        module[34] = 0  # Square uses bank zero and a building group.
        self.assertEqual(check(module, 0, {room + 1}), [])
        self.assertEqual(check(module, 0, {room}), [[2048, 2096]])
        script[2048] = 9
        self.assertEqual(check(module, 0, {room}), [])
        script[2048], script[2095] = 8, 1
        self.assertEqual(check(module, 0, {room}), [])
        self.assertIsNone(census.cache_record_binding(module))
        self.assertIsNone(census.cache_record_binding(bytes(8)))

    def test_town_templates_follow_building_slots_and_inventory(self):
        records = bytearray(67 * 32)
        slots = bytearray(34 * 8)
        slots[6::8] = bytes(range(34))
        slots[2:4] = bytes((16, 14))
        slots[6] = 46
        records[40*32+3:40*32+6] = bytes((1, 16, 14))
        for parent, upgrade, kind in ((3, 36, 4), (33, 39, 16), (4, 41, 16)):
            records[parent*32+7] = upgrade
            records[upgrade*32+3] = kind
            records[upgrade*32+6] = parent
        options = census.template_building_slots(records, slots)
        self.assertIn((46, 40), options[0])
        self.assertIn((40, 0), options[0])
        self.assertIn((3, 36), options[3])
        self.assertIn((39, 0), options[33])
        self.assertNotIn((41, 0), options[4])
        with self.assertRaises(ValueError):
            census.template_building_slots(records[:-1], slots)
        slots[2] = 15
        self.assertNotIn((40, 0), census.template_building_slots(records, slots)[0])
        records[36*32+6] = 0
        self.assertNotIn((3, 36), census.template_building_slots(records, slots)[3])
        data = bytearray(census.STATE_SIZE)
        for pos in (0x20c, 0x238):
            data[pos:pos+2] = chr(0x30a2).encode('shift_jis')
        data[0x248:0x24a] = bytes((2, 18))
        struct.pack_into('<I', data, 0x29c, 0x80010248)
        data[0x2d60] = data[0x2d0c] = 7
        data[0x33a4:0x33e8:2] = slots[6::8]
        data[0x33a4] = 40
        data[0x33ab] = 36
        struct.pack_into('<6HI', data, 0x3630, 0xd5, 0x38, 0x6b, 0x70, 0x100, 0x78, 0x5000)
        self.assertTrue(census.town_state_template(data, options))
        self.assertEqual(census.town_state_template_spans(data, options), [])
        observed = []
        spans = census.town_state_template_spans(data * 2, options, control=True, structural=observed)
        self.assertTrue(any(a <= 0x33a6 < b for a, b in spans))
        for pos in (0x20e, 0x21b, 0x220, 0x22f, 0x23a, 0x24c, 0x2a0, 0x980, 0x21dc, 0x2d07):
            with self.subTest(padding=pos):
                self.assertTrue(any(a <= pos < b for a, b in observed))
                self.assertFalse(any(a <= pos < b for a, b in spans))
        for pos in (0x29c, 0x33a6, 0x3630, 0x363d):
            with self.subTest(credited=pos):
                self.assertTrue(any(a <= pos < b for a, b in spans))
                changed = data.copy()
                changed[pos] ^= 1
                self.assertFalse(any(a <= pos < b for a, b in
                                     census.town_state_template_spans(changed + data, options)))
        self.assertTrue(any(a <= 0x33a4 < b for a, b in observed))
        self.assertFalse(any(a <= 0x33a4 < b for a, b in spans))
        for pos in (0x20c, 0x248, 0x21c, 0x2f16, 0x3188, 0x370f):
            self.assertFalse(any(a <= pos < b for a, b in spans))
            self.assertTrue(any(a <= pos < b for a, b in observed))
        # These bytes can change without disturbing any of the layout anchors.
        # The second member must lose its match with the first, even if the
        # third member is identical to the edited second one.
        for pos in (0x21c, 0x298, 0x2d08, 0x2d18, 0x2d70, 0x2f16, 0x3188, 0x360a, 0x370f):
            with self.subTest(pos=pos):
                changed = data.copy()
                changed[pos] ^= 0xff
                self.assertTrue(census.town_state_template(changed, options))
                observed = []
                spans = census.town_state_template_spans(data + changed * 2, options, structural=observed)
                self.assertFalse(any(a <= pos+census.STATE_SIZE < b for a, b in spans+observed))
                self.assertFalse(any(a <= pos+2*census.STATE_SIZE < b for a, b in spans))
                self.assertTrue(any(a <= pos+2*census.STATE_SIZE < b for a, b in observed))
        marked = data.copy()
        marked[0x22c] = 1
        marked[0x21dc:0x21de] = marked[0x2cfe:0x2d00] = bytes((255, 255))
        self.assertTrue(census.town_state_template(marked, options))
        for pos in (0x22c, 0x21dc, 0x21dd, 0x2cfe, 0x2cff):
            with self.subTest(pos=pos):
                changed = marked.copy()
                changed[pos] = 0
                self.assertEqual(census.town_state_template_spans(data + changed, options), [])
        for pos in (0, 0x20c, 0x238, 0x249, 0x29c, 0x2a0, 0x980, 0x2d07, 0x2d60, 0x33a4, 0x33ab, 0x363d, 0x3710):
            with self.subTest(pos=pos):
                data[pos] ^= 0x80
                self.assertFalse(census.town_state_template(data, options))
                data[pos] ^= 0x80

    def test_equal_fields_inside_one_image_are_only_observations(self):
        data = bytearray(census.STATE_SIZE)
        data[0x2d08:0x2d5c] = data[0x2d5c:0x2db0] = bytes(range(84))
        data[0x2d0c:0x2d10] = data[0x2d60:0x2d64] = bytes(4)
        data[0x35c6:0x35c8] = bytes((3, 3))
        data[0x3608:0x360c] = bytes((4, 5, 4, 5))
        for first, second in ((0x2d08, 0x2d5c), (0x2d10, 0x2d64), (0x2d5b, 0x2daf),
                              (0x35c6, 0x35c7), (0x3609, 0x360b)):
            for fields in (census.template_fields, census.town_image_fields):
                changed = data.copy()
                for edit in (None, first, second):
                    if edit is not None:
                        changed[edit] ^= 1
                    observed = []
                    checked = list(fields(changed, structural=observed))
                    with self.subTest(first=first, fields=fields.__name__, edit=edit):
                        for pos in (first, second):
                            self.assertFalse(any(a <= pos < b for a, b in checked))
                            self.assertEqual(any(a <= pos < b for a, b in observed), edit != first)

    def test_pending_building_prevents_fallback_to_cleared_palette(self):
        data = bytearray(census.STATE_SIZE)
        data[0x33a5] = 5
        for value in range(256):
            data[0x360a] = value
            seen = any(a <= 0x360a < b for a, b in census.town_repeated_fields(data))
            self.assertEqual(seen, value == 5, value)
            self.assertFalse(any(a <= 0x360a < b for a, b in census.template_fields(data)))
        data[0x360a] = 5
        data[0x33a7] = 6
        self.assertFalse(any(a <= 0x360a < b for a, b in census.town_repeated_fields(data)))

    def test_town_state_pairs_reject_sparse_and_periodic_coincidences(self):
        check = census.matching_state_fields
        sparse = bytes(range(1, 42)) + bytes(12000)
        self.assertEqual(check(sparse, sparse[1:] + sparse[:1], 0, len(sparse)), [])
        self.assertEqual(check(bytes(4096), bytes(4096), 0, 4096), [])
        periodic = bytes(range(64)) * 32
        with self.assertRaisesRegex(ValueError, 'shifted Town state'):
            check(periodic, periodic, 0, len(periodic), control=True)

    def test_symbol_table_checks_identifiers_values_and_terminator(self):
        record = struct.Struct('<32sI')
        values = list(range(200, 264)) + list(range(5)) + [0xffffffff]
        rows = [record.pack(f'key_{i}'.encode(), n) for i, n in enumerate(values)]
        terminal = record.pack(b'', 0xffffffff)
        table = b''.join(rows) + terminal
        check = census.symbol_table_spans
        observed = []
        parts = check(table, control=True, structural=observed)
        self.assertEqual(observed, [[0, len(table)-36]])
        self.assertEqual(check(bytes(2048) + table), [[2048+a, 2048+b] for a, b in parts])
        for pos in (5, 31, 68, 71, len(table)-36, len(table)-1):
            self.assertTrue(any(a <= pos < b for a, b in parts))
        for pos in (0, 4, 32, 36, 63*36+32):
            self.assertFalse(any(a <= pos < b for a, b in parts))
        for invalid in (table[1:], table[:-1], table[:-36] + bytes(36), bytes(1) + table,
                        b''.join(rows[:63]) + terminal, b''.join(rows[::-1]) + terminal):
            self.assertEqual(check(invalid), [])
        for name, value in ((b'key_4', 203), (b'key_3', 204), (b'key_3', 0x10000),
                            (b'z' * 32, 203), (b'key\0junk', 203), (b'-', 203), (b'', 203)):
            self.assertEqual(check(table[:108] + record.pack(name, value) + table[144:]), [])
        self.assertFalse(census.symbol_value_order(list(range(64)) + [0] * 50))

    def test_relinked_scripts_require_complete_relocation_and_common_content(self):
        linked = bytearray(2048)
        relative = bytearray(2048)
        for pos, target in zip([0, 5, 31, 51, 60, 84, 101, 145], range(12, 20)):
            struct.pack_into('<BI', linked, pos, 0x17, census.DRAFT_LINK_BASE + target)
            struct.pack_into('<BI', relative, pos, 0x17, target)
        linked[22:24] = bytes((0xf9, 12))
        relative[22:24] = bytes((5, 12))
        relative[90] = 127
        common = [[0, 90], [91, 150]]
        check = census.relinked_script_pair
        self.assertEqual(check(linked, relative), common)
        self.assertEqual(check(linked, relative[:-1]), [])
        for pos in (0, 1, 5, 7, 32, 53, 85, 104, 149):
            broken = bytearray(relative)
            broken[pos] ^= 1
            self.assertEqual(check(linked, broken), [])
        bad = bytearray(relative)
        bad[15:20] = b'x' * 5
        self.assertEqual(check(linked, bad), [])
        self.assertEqual(check(linked, relative[:10] + relative[11:] + relative[10:11]), [])
        self.assertEqual(check(linked[:140], relative[:140]), [])
        self.assertEqual(census.C.merge(census.relinked_script_spans(linked + relative, [(0, 2048)], control=True).observed),
                         common + [[2048, 2138], [2139, 2198]])
        self.assertFalse(census.relinked_script_spans(linked + relative * 2, [(0, 2048)]).observed)
        linked[108:140] = relative[108:140] = bytes(range(32))
        found = census.relinked_script_spans(linked+relative, [(0, 2048)])
        self.assertEqual(found.copies(linked+relative, []), [])
        self.assertEqual(found.copies(linked+relative, [[108, 140]]), [[2156, 2188]])
        relative[120] ^= 1
        changed = census.relinked_script_spans(linked+relative, [(0, 2048)])
        self.assertEqual(changed.copies(linked+relative, [[108, 140]]), [])
        relative[120] ^= 1
        for buf, base in ((linked, census.DRAFT_LINK_BASE), (relative, 0)):
            struct.pack_into('<I', buf, 146, base + 2048)
        self.assertEqual(check(linked, relative), [])

    def test_draft_table_stays_within_its_container(self):
        pos = 0x800d3c00 - census.scene_read_spans.TOWN_ENGINE_DELTA
        data = bytearray(2048 * 256)
        for i in range(25):
            struct.pack_into('<II', data, pos + 8 * i, 2 << 23 | 0x16000, 500 + 2 * i)
        self.assertEqual(list(census.draft_images(data, 500)), [(4096*i, 4096*i+4096) for i in range(25)])
        with self.assertRaises(ValueError):
            list(census.draft_images(data, 501))
        data[pos+8] = 4
        with self.assertRaises(ValueError):
            list(census.draft_images(data, 500))

    def test_reproduced_stream_needs_anchor_and_exact_greedy_input(self):
        plain = bytes(range(128)) * 20
        packed = encode(plain)
        size = len(packed)
        check = census.reproduced_stream_spans
        self.assertEqual(check(packed, [], [[1, size]]), [[0, size]])
        changed = bytearray(packed)
        changed[1] ^= 1
        self.assertEqual(check(changed, [], [[1, size]]), [[0, size]])
        self.assertIn(census.REPRODUCED_STREAM, census.STRUCTURE_ONLY)
        row = dict(foff=0, size=size, decoded_size=len(plain), decoded_sha256=hashlib.sha256(plain).hexdigest())
        self.assertEqual(census.compressed_stream_spans([row], 'town', packed), [[0, size]])
        with self.assertRaisesRegex(ValueError, 'SHA-256 differs'):
            census.compressed_stream_spans([row], 'town', changed)
        self.assertEqual(check(packed[:-1], [], [[0, size - 1]]), [])
        self.assertEqual(check(packed, [], [[5, size]]), [])
        # An unused bit in the final flag byte preserves the decoded data but breaks identity.
        for pos in range(size - 3, 0, -1):
            altered = bytearray(packed)
            altered[pos] ^= 128
            try:
                if census.decode(altered, len(plain)) == (plain, size):
                    break
            except ValueError:
                pass
        else:
            self.fail('fixture needs a spare flag bit')
        self.assertEqual(check(altered, [], [[0, size]]), [])
        end = 40 + size
        next_start = (end + 3) & ~3
        retail = bytes(40) + packed + bytes(next_start - end + 40)
        known = [[0, 38], [next_start, next_start + 40]]
        self.assertEqual(check(retail, known, [[38, next_start]]), [[40, end]])
        self.assertEqual(check(retail, known[:1], [[38, next_start]]), [])
        self.assertEqual(check(retail, known[1:], [[38, next_start]]), [])
        self.assertEqual(check(retail[:39] + b'x' + retail[40:], known, [[38, next_start]]), [])

    def test_game_state_requires_adjacent_records_and_inventory_links(self):
        image = bytearray(census.STATE_SIZE)
        struct.pack_into('<I', image, 0, 0x03134353)
        image[4:8] = image[0x20c:0x210] = b'abcd'
        image[0x238] = 1
        for at in (98, 128, 256, 384, 512):
            image[at] = 1
        struct.pack_into('<4B', image, 0x250, 7, 19, 1, 0)
        struct.pack_into('<I', image, 0x29c, 0x80010250)
        image[0x303] = 7
        struct.pack_into('<6H', image, 0x3630, 0xd5, 0x38, 0x6b, 0x70, 0x100, 0x78)
        struct.pack_into('<I', image, 0x371c, 0x80013720)
        self.assertTrue(census.state_image(image))
        self.assertEqual(census.state_image_spans(image), [])
        spans = [[0, 0x5c84], [0x6000, 0xbc84]]
        self.assertEqual(census.state_image_spans(image * 2, dungeon_lba=0x399d), spans)
        self.assertEqual(census.state_image_spans(image * 2, dungeon_lba=0x399e), [])
        observed = []
        town = census.state_image_spans(image * 2, structural=observed)
        for pos in (0x80, 0x250, 0x303, 0x3716, 0x371c, 0x5c83):
            self.assertTrue(any(a <= pos < b for a, b in observed))
            self.assertFalse(any(a <= pos < b for a, b in town))
        for pos in (0, 0x200, 0x29c, 0x3630):
            self.assertTrue(any(a <= pos < b for a, b in town))
            changed = image.copy()
            changed[pos] ^= 1
            self.assertFalse(any(a <= pos < b for a, b in census.state_image_spans(changed+image)))
        trailing = image.copy()
        struct.pack_into('<I', trailing, 0x2bc, 0x80010250)
        self.assertTrue(census.state_image(trailing))
        self.assertFalse(any(a <= 0x2bc < b for a, b in census.town_image_fields(trailing)))
        for pos in (0x204, 0x21c, 0x252, 0x302, 0x2194, 0x2f16, 0x3720, 0x5c84):
            self.assertFalse(any(a <= pos < b for a, b in town))
        for at in (0, 5, 98, 128, 384, 0x208, 0x20c, 0x238, 0x250, 0x29c, 0x2a0, 0x303, 0x3630, 0x371c, 0x5c81):
            with self.subTest(at=at):
                image[at] ^= 1
                self.assertFalse(census.state_image(image))
                image[at] ^= 1
        # The second layout places snapshots at their inventory positions.
        image[0x303] = 0
        image[0x303 + 2 * 84] = 7
        self.assertTrue(census.state_image(image))
        # Empty header and inventory require an indexed roster.
        image[:0x20c] = bytes(0x20c)
        image[0x248:0x980] = bytes(0x980 - 0x248)
        self.assertFalse(census.state_image(image))
        for i in range(4):
            struct.pack_into('<4B', image, 0x980 + 4*i, i + 1, 19, 0, i)
            image[0xa93 + 84*i] = i + 1
        observed = []
        town = census.state_image_spans(image * 2, control=True, structural=observed)
        self.assertTrue(any(a <= 0xa93 < b for a, b in observed))
        self.assertFalse(any(a <= 0xa93 < b for a, b in town))
        self.assertFalse(any(a <= 0xa94 < b for a, b in town))
        image[0xa94:0xb94] = bytes(range(256))
        # Preserve the species fields inside this synthetic snapshot data.
        for i in range(4):
            image[0xa93 + 84*i] = i + 1
        for pos in (0x21c, 0x304, 0xa94, 0x1f8c, 0x2154, 0x225c, 0x2e6a, 0x3721, 0x57c0):
            with self.subTest(pos=pos):
                changed = image.copy()
                changed[pos] ^= 0xff
                self.assertTrue(census.state_image(changed))
                observed = []
                town = census.state_image_spans(image + changed, structural=observed)
                self.assertFalse(any(a <= pos+census.STATE_SIZE < b for a, b in town+observed))
                self.assertTrue(any(a <= pos+1+census.STATE_SIZE < b for a, b in observed))
        image[0xa93] = 2
        self.assertFalse(census.state_image(image))

    def test_town_carry_uses_earlier_stride_and_index_permutation(self):
        data = bytearray(census.STATE_SIZE)
        data[0x20c] = data[0x21c8] = 65
        struct.pack_into('<4B', data, 0x21e4, 7, 19, 2, 1)
        struct.pack_into('<4B', data, 0x21ec, 3, 19, 5, 0)
        data[0x2234:0x2248] = bytes([2, 0] + [255]*18)
        data[0x2248:0x225c] = bytes(range(20))
        data[0x225c+19] = 3
        data[0x225c+136+19] = 7
        for pos in (0x2234, 0x2247, 0x225b):
            with self.subTest(pos=pos):
                self.assertIn((0x2234, 0x225c), list(census.town_carry_fields(data)))
                changed = data.copy()
                changed[pos] ^= 1
                self.assertFalse(any(a <= pos < b for a, b in census.town_carry_fields(changed)))
        for pos in (0x20c, 0x21c8, 0x21e4, 0x21e6, 0x225c, 0x225c+19, 0x225c+136+19, 0x225c+140+19):
            self.assertFalse(any(a <= pos < b for a, b in census.town_carry_fields(data)))
        data[0x248:0x298] = data[0x21e4:0x2234]
        for pos in (0x24b, 0x21e7):
            self.assertFalse(any(a <= pos < b for a, b in census.town_image_fields(data)))
            damaged = data.copy()
            damaged[pos] ^= 32
            for flag in (0x24b, 0x21e7):
                self.assertFalse(any(a <= flag < b for a, b in census.town_image_fields(damaged)))
        data[0x2f0:0x338] = data[0x225c:0x22a4]
        for pos in (0x24a, 0x21e6, 0x2f0, 0x337, 0x225c, 0x22a3):
            with self.subTest(pos=pos):
                observed = []
                checked = list(census.town_carry_fields(data, structural=observed))
                self.assertTrue(any(a <= pos < b for a, b in observed))
                self.assertFalse(any(a <= pos < b for a, b in checked))
                changed = data.copy()
                changed[pos] ^= 1
                self.assertFalse(any(a <= pos < b for a, b in census.town_carry_fields(changed)))

    def test_town_snapshot_tails_repeat_next_word_including_table_boundary(self):
        data = bytearray(census.STATE_SIZE)
        for i in range(0xa80, 0x1f80+1, 84):
            struct.pack_into('<II', data, i-4, i, i)
        for pos in (0xa80+80, 0xa80+84, 0x1f7f, 0x1f80):
            with self.subTest(pos=pos):
                observed = []
                checked = list(census.town_image_fields(data, structural=observed))
                self.assertTrue(any(a <= pos < b for a, b in observed))
                self.assertFalse(any(a <= pos < b for a, b in checked))
                changed = data.copy()
                changed[pos] ^= 1
                self.assertFalse(any(a <= pos < b for a, b in census.town_image_fields(changed)))

    def test_town_storage_requires_ordered_continuation_and_empty_suffixes(self):
        left = bytearray(census.STATE_SIZE)
        right = left.copy()
        for i in range(48):
            target = left if i < 24 else right
            struct.pack_into('BB', target, 0x1f80 + 4*(i % 24), 1 + i % 16, 1 + i // 16)
        self.assertTrue(census.town_storage_sequence(left, right))
        self.assertFalse(census.town_storage_sequence(right, left))
        for pos in (0x1f80, 0x1f81, 0x1f82, 0x1f83, 0x1fa0, 0x1fa1, 0x207f):
            with self.subTest(pos=pos):
                changed = right.copy()
                changed[pos] ^= 1
                self.assertFalse(census.town_storage_sequence(left, changed))

    def test_town_action_pairs_require_alignment_and_saturated_repeats(self):
        data = bytearray(census.STATE_SIZE)
        actions = bytes([127, 8, 1, 8, 1, 0x10, 1, 0x18] * 4)
        data[0x3730:0x3750] = actions
        self.assertEqual(list(census.town_action_fields(data)), [(0x3730, 0x3750)])
        for pos, value in ((0x3730, 126), (0x3733, 0), (0x3734, 128), (0x3735, 0x20)):
            with self.subTest(pos=pos):
                changed = data.copy()
                changed[pos] = value
                self.assertEqual(list(census.town_action_fields(changed)), [])
        data[0x3730:0x3751] = b'\0' + actions
        self.assertEqual(list(census.town_action_fields(data)), [])

    def test_status_portraits_use_slot_templates_and_stop_after_the_third_palette(self):
        sector = 2048
        boundary = sector * 14
        data = bytearray([1]) * boundary
        codes = list(reversed(range(12)))
        textures = [census.SPRITE_PART.pack(0xc0, 0x2c, 0, 0, 15, 0x7000 + i, 128, i * 32, 32, 32)
                    for i in range(4)]
        for index in (12, 13):
            for offset in range(512, 608, 32):
                struct.pack_into('<H', data, index * sector + offset, 0)

        def spans(blob=data, end=boundary, keys=codes, slots=textures):
            return census.status_portrait_spans(blob, 0x42db, end, keys, slots)

        expected = [[i * sector, i * sector + (512 if i < 12 else 608)] for i in range(14)]
        self.assertEqual(spans(), expected)
        self.assertEqual(spans(end=boundary - sector), expected[:-1])
        self.assertIn(census.STATUS_PORTRAITS, census.CHECKED_CLASSES)
        self.assertNotIn(census.STATUS_PORTRAITS, census.CONTENT_CLASSES)
        for end in (boundary + sector, boundary - 1, sector * 11):
            with self.assertRaisesRegex(ValueError, 'bounds'):
                spans(end=end)
        with self.assertRaisesRegex(ValueError, 'codes'):
            spans(keys=[0] * 12)
        with self.assertRaisesRegex(ValueError, 'slots'):
            spans(slots=textures[:3])
        with self.assertRaisesRegex(ValueError, 'texture'):
            spans(slots=[textures[0][:-1] + bytes(1), *textures[1:]])
        with self.assertRaisesRegex(ValueError, 'empty player'):
            spans(bytes(512) + data[512:])
        for offset in range(512, 608, 32):
            damaged = data.copy()
            damaged[12 * sector + offset] = 1
            with self.assertRaisesRegex(ValueError, 'palette'):
                spans(damaged)

    def test_overlap_in_copy_views_counts_once(self):
        owned, unclassed = census.partition(24, {
            'c_text': [[4, 16], [8, 16]], 'c_data': [[16, 20]],
            'proven_c_copy': [[12, 16]], 'verified_asset': [[16, 24]],
            'imported_retail_text': [[0, 4]],
        })
        self.assertEqual(owned['c_text'], [[4, 16]])
        self.assertEqual(owned['c_data'], [[16, 20]])
        self.assertEqual(owned['verified_asset'], [[20, 24]])
        self.assertEqual(owned['proven_c_copy'], [])
        self.assertEqual(unclassed, [])

    def test_untyped_hole_checks_map_bounds_and_enclosing_window(self):
        retail = bytes(range(24))
        window = dict(offset=4, length=16, sha256=hashlib.sha256(retail[4:20]).hexdigest())
        row = dict(foff=16, size=4, retail_window=window)
        entries = [dict(kind='unresolved', foff=16, size=4)]
        check = census.untyped_hole_spans
        self.assertEqual(check('town', [row], entries, retail), [[16, 20]])
        with self.assertRaisesRegex(ValueError, 'distinct unresolved map extent'):
            check('town', [row, row], entries, retail)
        with self.assertRaisesRegex(ValueError, 'distinct unresolved map extent'):
            check('town', [dict(row, foff=15, size=5)], entries, retail)
        with self.assertRaisesRegex(ValueError, 'invalid untyped hole window'):
            check('town', [dict(row, retail_window=dict(window, length=4))], entries, retail)
        with self.assertRaisesRegex(ValueError, 'window SHA-256 differs'):
            check('town', [row], entries, retail[:4] + bytes(1) + retail[5:])

    def test_untyped_hole_cannot_claim_any_part_of_an_owned_extent(self):
        owned, unclassed = census.partition(24, {census.UNTYPED_HOLE: [[16, 20]]})
        self.assertEqual(owned[census.UNTYPED_HOLE], [[16, 20]])
        self.assertEqual(owned['c_text'], [])
        self.assertEqual(unclassed, [[0, 16], [20, 24]])
        for label in ('c_text', 'c_data', 'verified_asset'):
            with self.assertRaisesRegex(ValueError, 'overlaps another owner'):
                census.partition(24, {label: [[12, 18]], census.UNTYPED_HOLE: [[16, 20]]})

    def test_callback_transfer_keeps_compiled_data_and_untyped_hole_ownership(self):
        transfer = census.scene_read_spans.CALLBACK_MODULE_READ
        owned, unclassed = census.partition(32, {
            'c_data': [[4, 8]],
            census.UNTYPED_HOLE: [[12, 16]],
            transfer: [[0, 24]],
        })
        self.assertEqual(owned['c_data'], [[4, 8]])
        self.assertEqual(owned[census.UNTYPED_HOLE], [[12, 16]])
        self.assertEqual(owned[transfer], [[0, 4], [8, 12], [16, 24]])
        self.assertEqual(unclassed, [[24, 32]])

    def test_compressed_classes_preserve_c_and_take_precedence_over_asset_slices(self):
        owned, unclassed = census.partition(64, {
            'c_text': [[0, 8]],
            census.COMPRESSED_CODE: [[8, 24]],
            census.OLDER_MENU: [[24, 48]],
            'verified_asset': [[32, 64]],
        })
        self.assertEqual(owned[census.COMPRESSED_CODE], [[8, 24]])
        self.assertEqual(owned[census.OLDER_MENU], [[24, 48]])
        self.assertEqual(owned['verified_asset'], [[48, 64]])
        self.assertEqual(owned['c_text'], [[0, 8]])
        self.assertEqual(unclassed, [])
        for label in (census.COMPRESSED_CODE, census.OLDER_MENU):
            with self.assertRaisesRegex(ValueError, 'overlaps another owner'):
                census.partition(64, {'c_text': [[0, 16]], label: [[8, 32]]})
            with self.assertRaisesRegex(ValueError, 'overlaps another owner'):
                census.partition(64, {label: [[8, 32], [8, 32]]})

    def test_older_stream_requires_exact_consumed_input_and_decoded_digest(self):
        decoded = bytes(range(32))
        compressed = encode(decoded)
        retail = b'abcd' + compressed + b'e'
        row = dict(foff=4, size=len(compressed), decoded_size=len(decoded),
                   retail_sha256=hashlib.sha256(compressed).hexdigest(),
                   decoded_sha256=hashlib.sha256(decoded).hexdigest())
        check = census.older_menu_spans
        self.assertEqual(check([row], retail), [[4, 4 + len(compressed)]])
        with self.assertRaisesRegex(ValueError, 'invalid older menu stream bounds'):
            check([dict(row, foff=-1)], retail)
        with self.assertRaisesRegex(ValueError, 'compressed input SHA-256 differs'):
            check([row], retail[:6] + bytes([retail[6] ^ 1]) + retail[7:])
        with self.assertRaisesRegex(ValueError, 'decoded size, consumed size or SHA-256 differs'):
            check([dict(row, decoded_sha256='0' * 64)], retail)
        with self.assertRaisesRegex(ValueError, 'decoded size, consumed size or SHA-256 differs'):
            check([dict(row, size=len(compressed) + 1,
                        retail_sha256=hashlib.sha256(retail[4:]).hexdigest())], retail)

    def test_verified_copies_coalesce_nested_extents_without_assigning_ownership(self):
        pattern = bytes(range(32))
        data = {'dungeon': pattern * 2, 'ovmovie': pattern[16:]}
        groups = [
            dict(id='full', size=32, copies=[dict(container='dungeon', foff=0),
                                          dict(container='dungeon', foff=32)]),
            dict(id='partial', size=16, copies=[dict(container='dungeon', foff=16),
                                             dict(container='ovmovie', foff=0)]),
        ]
        spans = census.verified_copy_spans(groups, {key: len(blob) for key, blob in data.items()},
                                          lambda key, start, size: data[key][start:start + size])
        self.assertEqual(spans, {'dungeon': [[0, 64]], 'ovmovie': [[0, 16]]})
        owned, unknown = census.partition(64, {'c_text': [[16, 32]]})
        self.assertEqual(owned['c_text'], [[16, 32]])
        self.assertEqual(census.C.size(census.C.intersection(unknown, spans['dungeon'])), 48)

    def test_verified_copies_refuse_content_and_boundary_mismatches(self):
        group = dict(id='shared', size=16, copies=[dict(container='main', foff=0),
                                                dict(container='main', foff=16)])
        sizes = {'main': 32}

        def read(_, start, size):
            return (bytes(31) + b'!')[start:start + size]

        check = census.verified_copy_spans
        with self.assertRaisesRegex(ValueError, 'bytes differ'):
            check([group], sizes, read)
        with self.assertRaisesRegex(ValueError, 'short copy'):
            check([group], sizes, lambda *args: bytes(15))
        with self.assertRaisesRegex(ValueError, 'copies overlap'):
            check([dict(group, copies=[group['copies'][0], dict(container='main', foff=15)])],
                  sizes, read)
        with self.assertRaisesRegex(ValueError, 'exceeds its physical container'):
            check([dict(group, size=17)], sizes, read)

    def test_live_stream_coverage_refuses_a_ledger_extent_that_differs_from_manifest(self):
        stream = dict(container='work/disc/containers/FIXTURE.BIN', offset='0x20',
                      used=24, source_sha256='a' * 64)
        manifest = dict(image='dungeon/fixture', proof_mode='recompress', streams=[stream],
                        coverage=dict(functions=1, text_bytes=24, data_bytes=0,
                                      imported_bytes=0, stream_bytes=24),
                        import_classes=dict(code=0, text=0, alignment=0, data=0))
        row = dict(category=census.COMPRESSED_CODE, container='dungeon', foff=32, size=24,
                   decoded_manifest='config/decoded/fixture.json', retail_sha256='a' * 64)
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            path = root / row['decoded_manifest']
            path.parent.mkdir(parents=True)
            path.write_text(json.dumps(manifest))
            containers = {'dungeon': {'file': 'FIXTURE.BIN'}}
            check = census.compressed_code_spans
            with self.assertRaisesRegex(ValueError, 'coverage differs from decoded manifest'):
                check(root, root, [dict(row, foff=36)], containers)
            with patch.object(census.decoded_images, 'manifests', return_value=[manifest]), \
                    patch.object(census.decoded_images, 'reproduce', return_value=(b'fixture', [])), \
                    patch.object(census.decoded_images, 'audit_import_ranges') as audit:
                self.assertEqual(check(root, root, [row], containers), {'dungeon': [[32, 56]]})
                audit.assert_called_once_with(root, manifest, b'fixture')

    def test_town_runtime_transfer_preserves_specific_ownership_inside_its_sectors(self):
        label = census.scene_read_spans.TOWN_RUNTIME_RESOURCES
        owned, unclassed = census.partition(24, {
            'verified_zero_padding': [[4, 12]],
            census.UNTYPED_HOLE: [[16, 20]],
            label: [[0, 24]],
        })
        self.assertEqual(owned['verified_zero_padding'], [[4, 12]])
        self.assertEqual(owned[census.UNTYPED_HOLE], [[16, 20]])
        self.assertEqual(owned[label], [[0, 4], [12, 16], [20, 24]])
        self.assertIn(label, census.CHECKED_CLASSES)
        self.assertEqual(unclassed, [])

    def test_splits_module_data_and_alignment_out_of_c_text(self):
        rows = [dict(container='dungeon', func='func_example', foff=0, size=24)]
        records = [
            dict(kind='typed_function_pointer', foff=0, size=4),
            dict(kind='alignment', foff=4, size=4),
        ]
        self.assertEqual(census.C.overlay_c_ranges(rows, 'dungeon', {'dungeon': records}),
                         ([[8, 24]], [[0, 4]], [[4, 8]]))

    def test_row_that_is_alignment_is_no_c_data(self):
        rows = [dict(container='dungeon', func='D_%d' % foff, row_kind='data', data_kind=kind, foff=foff, size=4)
                for foff, kind in ((0, 'jump_table'), (4, 'alignment'))]
        self.assertEqual(census.C.overlay_c_ranges(rows, 'dungeon', {}), ([], [[0, 4]], [[4, 8]]))

    def test_data_that_a_routine_brings_along_counts_without_a_row(self):
        """Constants of a module, of its placed copy, and registered switch tables."""
        constants = lambda foff: [dict(section='.rodata', foff=foff, size=8), dict(section='.text.*', foff=foff + 8, size=16)]
        with tempfile.TemporaryDirectory() as folder:
            overlays = Path(folder) / 'config/overlays'
            overlays.mkdir(parents=True)
            self.assertEqual(census.C.module_data_ranges(folder), {})
            (overlays / 'modules.json').write_text(json.dumps(dict(modules=[
                dict(key='m', container='dungeon', allocations=constants(0)), dict(key='n', container='town')])))
            self.assertEqual(census.C.overlay_c_ranges([], 'dungeon', census.C.module_data_ranges(folder))[1], [[0, 8]])
            (overlays / 'module_placements.json').write_text(json.dumps(dict(placements=[
                dict(key='m_copy', module='m', allocations=constants(0x40)), dict(key='n_copy', module='n')])))
            (overlays / 'town.switch_tables.jsonl').write_text(json.dumps(dict(foff='0x100', size=20)) + '\n')
            native = census.C.module_data_ranges(folder)
        self.assertEqual(census.C.overlay_c_ranges([], 'dungeon', native), ([], [[0, 8], [0x40, 0x48]], []))
        rows = [dict(container='town', func='func_example', foff=0xF0, size=0x40)]
        self.assertEqual(census.C.overlay_c_ranges(rows, 'town', native),
                         ([[0xF0, 0x100], [0x114, 0x130]], [[0x100, 0x114]], []))

    def test_link_map_binds_load_bounds_and_wrapped_input_sections(self):
        executable = bytearray(0x820)
        executable[:8] = b'PS-X EXE'
        struct.pack_into('<II', executable, 0x18, 0x8002d000, 0x20)
        linker_map = '''
 .text 0x0 0x100 build/src/discarded.o
Linker script and memory map
._800 0x8002d000 0x20 load address 0x800
 .text.sample_identifier
               0x8002d000 0x08 build/src/a.o
 .data         0x8002d008 0x08 build/src/b.o
 .rodata       0x8002d010 0x10 build/module_assets/z.o
'''
        spans, assets = census.slus_spans(linker_map, executable)
        self.assertEqual(spans['c_text'], [[0x800, 0x808]])
        self.assertEqual(spans['c_data'], [[0x808, 0x810]])
        self.assertEqual(spans['linked_asset'], [[0x810, 0x820]])
        self.assertEqual(assets, [[0x810, 0x820]])
        self.assertNotIn(census.SLUS_TRAILER, spans)
        with self.assertRaisesRegex(ValueError, 'bounds'):
            census.slus_spans(linker_map.replace('address 0x800', 'address 0x804'), executable)
        with self.assertRaisesRegex(ValueError, 'overlap'):
            census.slus_spans(linker_map.replace('0x8002d008', '0x8002d004'), executable)


    def test_slus_trailer_requires_an_asset_outside_the_declared_load(self):
        executable = bytearray(0x840)
        executable[:8] = b'PS-X EXE'
        struct.pack_into('<II', executable, 0x18, 0x80010000, 0x20)
        linker_map = '''Linker script and memory map
._800 0x80010000 0x40 load address 0x800
 .text 0x80010000 0x10 build/src/a.o
 .data 0x80010010 0x20 build/module_assets/b.o
'''
        padding = [[0x818, 0x820], [0x824, 0x828]]
        classes, assets = census.slus_spans(linker_map, executable, padding)
        self.assertEqual(classes[census.SLUS_TRAILER], [[0x820, 0x830]])
        self.assertEqual(assets, [[0x810, 0x830]])
        classes['verified_zero_padding'] = padding
        owned, unclassed = census.partition(len(executable), classes)
        self.assertEqual(owned['linked_asset'], [[0x810, 0x818]])
        self.assertEqual(owned['verified_zero_padding'], padding)
        self.assertEqual(owned[census.SLUS_TRAILER], [[0x820, 0x824], [0x828, 0x830]])
        self.assertEqual(unclassed, [[0, 0x800], [0x830, 0x840]])
        self.assertIn(census.SLUS_TRAILER, census.CHECKED_CLASSES)
        with self.assertRaisesRegex(ValueError, 'non-asset linker input'):
            census.slus_spans(linker_map.replace('build/module_assets/', 'build/src/'), executable)
        with self.assertRaisesRegex(ValueError, 'overlap'):
            census.slus_spans(linker_map + ' .data 0x80010028 0x10 build/assets/c.o\n', executable)
        struct.pack_into('<I', executable, 0x24, 0x10)
        with self.assertRaisesRegex(ValueError, 'separate data load'):
            census.slus_spans(linker_map, executable)

    def test_monster_bank_class_checks_loader_geometry_and_payload(self):
        lba = 0x4340
        start = (lba - 0x3016) * 0x800
        end = start + monster_bank_loads.BANK_BYTES
        data = bytearray(end)
        data[start:start+4] = (0x80170804).to_bytes(4, 'little')
        loader = dict(foff=0, size=16, sha256=monster_bank_loads.digest(data[:16]))
        slot = dict(resource_id=1, slot=0, sectors=12, lba=lba, destination=0x80170800,
                    file_start=start, file_end=end, delta=0x80170800-start, disc_container_equal=True,
                    bank_sha256=monster_bank_loads.digest(data[start:end]))
        record = dict(schema='r121m.slot-loader-authentication.v1', loader=loader,
                      iso_extent=dict(path='DUNGEON/DUNGEON.BIN', size=len(data), lba=0x3016),
                      iso_record_verified=True, slot_load=slot)
        check = monster_bank_loads.transfer_interval
        self.assertEqual(check(record, data, loader), (start, end))
        with self.assertRaisesRegex(ValueError, 'loader formula'):
            check(dict(record, slot_load=dict(slot, file_end=end-1)), data, loader)
        data[start+8] ^= 1
        with self.assertRaisesRegex(ValueError, 'disc bytes'):
            check(record, data, loader)
        for entry in (0, 0x80176800):
            data[start:start+4] = entry.to_bytes(4, 'little')
            forged = dict(slot, bank_sha256=monster_bank_loads.digest(data[start:end]))
            with self.assertRaisesRegex(ValueError, 'outside its load window'):
                check(dict(record, slot_load=forged), data, loader)

    def test_monster_bank_entry_word_must_be_an_aligned_window_address(self):
        lba = 0x4340
        start = (lba - 0x3016) * 0x800
        end = start + monster_bank_loads.BANK_BYTES
        loader = dict(foff=0, size=16, sha256=monster_bank_loads.digest(bytes(16)))
        for word in (17, 0x80170800 + 2, 0x80170800 + monster_bank_loads.BANK_BYTES, 0):
            with self.subTest(word=word):
                data = bytearray(end)
                data[start:start+4] = word.to_bytes(4, 'little')
                data[:16] = bytes(16)
                slot = dict(resource_id=1, slot=0, sectors=12, lba=lba, destination=0x80170800,
                            file_start=start, file_end=end, delta=0x80170800-start,
                            disc_container_equal=True,
                            bank_sha256=monster_bank_loads.digest(data[start:end]))
                record = dict(schema='r121m.slot-loader-authentication.v1', loader=loader,
                              iso_extent=dict(path='DUNGEON/DUNGEON.BIN', size=len(data), lba=0x3016),
                              iso_record_verified=True, slot_load=slot)
                with self.assertRaisesRegex(ValueError, 'entry points outside'):
                    monster_bank_loads.transfer_interval(record, data, loader)

    def test_missing_manifest_is_an_error(self):
        with tempfile.TemporaryDirectory() as folder:
            with self.assertRaisesRegex(ValueError, 'manifest is missing'):
                monster_bank_loads.intervals(folder, bytes(4), bytes(4))

    def test_placement_receipt_checks_transfer_identity(self):
        lba, start = 0x4340, (0x4340 - 0x3016) * 0x800
        end = start + monster_bank_loads.BANK_BYTES
        retail = bytes(start) + (0x80170804).to_bytes(4, 'little') + bytes(end-start-4)
        historical_hash = 'a' * 64
        placement = dict(resource_id=1, slot=0, lba=lba, sectors=12, destination=0x80170800,
                         file_start=start, file_end=end, delta=0x80170800-start,
                         disc_container_equal=True, all_sector_payloads_equal=True,
                         loaded_bank_sha256=monster_bank_loads.digest(retail[start:end]),
                         loader_receipt=monster_bank_loads.LOADER_RECEIPT,
                         loader_receipt_sha256=historical_hash, runtime_observed=False,
                         status='PROVEN_STATIC_TRANSFER')
        check = monster_bank_loads.placement_interval
        self.assertEqual(check(placement, retail, (1, 0), historical_hash), (start, end))
        with self.assertRaisesRegex(ValueError, 'different transfer'):
            check(placement, retail, (1, 1), historical_hash)
        with self.assertRaisesRegex(ValueError, 'loader provenance'):
            check(placement, retail, (1, 0), 'b' * 64)

    def test_registered_bank_needs_the_named_entry_at_the_disc_pointer(self):
        _, base, start = monster_bank_loads.normal_geometry(1, 0)
        end = start + monster_bank_loads.BANK_BYTES
        data = bytearray(end)
        struct.pack_into('<I', data, start, base + 12)
        row = dict(row='dungeon/func_fixture', vma=base + 8, foff=start + 8, body_offset=4)
        view = dict(foff=start, vma=base, entries=[row])
        views = {f'dungeon/bank_{start:x}': view}
        record = dict(resource_id=1, slot=0, entry=row['row'])
        check = monster_bank_loads.registered_interval
        self.assertEqual(check(record, data, views), (start, end))
        with self.assertRaisesRegex(ValueError, 'missing from its production view'):
            check(dict(record, entry='dungeon/func_different'), data, views)
        with self.assertRaisesRegex(ValueError, 'lacks its expected production view'):
            check(dict(record, slot=1), data, views)
        struct.pack_into('<I', data, start, base + 16)
        with self.assertRaisesRegex(ValueError, 'pointer differs from its production entry'):
            check(record, data, views)

    def test_overlay_local_bank_needs_the_owned_entry_word_and_gated_body(self):
        _, base, start = monster_bank_loads.normal_geometry(1, 0)
        end = start + monster_bank_loads.BANK_BYTES
        data = bytearray(end)
        struct.pack_into('<I', data, start, base + 16)
        view = dict(foff=start, vma=base, size=64)
        views = {f'dungeon/bank_{start:x}': view}
        common = dict(kind='overlay', container='dungeon', exists=True,
                      c_path='fixture.c', gate_config='fixture.yaml')
        entry = dict(common, true_name=f'func_{base + 16:08X}', foff=start + 16, size=16)
        word = dict(common, true_name=f'D_{base:08X}', foff=start, size=4,
                    row_kind='data', data_kind='entry', owner='dungeon/func_fixture')
        record = dict(resource_id=1, slot=0, entry=word['owner'], entry_word='dungeon/D_fixture')
        registry = {record['entry']: entry, record['entry_word']: word}
        check = monster_bank_loads.overlay_local_interval
        self.assertEqual(check(record, data, views, registry), (start, end))
        for test_word, test_entry, message in (
            (dict(word, owner=None), entry, 'lacks its registered entry word'),
            (word, dict(entry, foff=start + 12), 'differs from its registered C entry'),
            (word, dict(entry, size=52), 'differs from its registered C entry'),
            (word, dict(entry, gate_config='other.yaml'), 'differs from its registered C entry'),
        ):
            with self.subTest(message=message, word=test_word, entry=test_entry):
                with self.assertRaisesRegex(ValueError, message):
                    check(record, data, views, {record['entry']: test_entry, record['entry_word']: test_word})

    def test_placement_loader_checks_both_input_files(self):
        files = {monster_bank_loads.DISC_FILE: bytes(16), 'SLUS_006.14': bytes([2, 3, 5, 7]) + bytes(12)}
        words = [dict(foff='0x0', word={'$retail': dict(file=file, offset=0, length=4,
                                                       sha256=monster_bank_loads.digest(data))})
                 for file, data in files.items()]
        receipt = dict(schema='azure-clean.resource-loader-static.v1', source=monster_bank_loads.LOADER,
                       iso=dict(path=monster_bank_loads.DISC_FILE, lba=0x3016, size=16),
                       iso_directory_record_verified=True, words=words)
        check = monster_bank_loads.check_placement_loader
        check(receipt, *files.values(), dict(foff=0, size=4))
        with self.assertRaisesRegex(ValueError, 'sha256 mismatch'):
            check(receipt, files[monster_bank_loads.DISC_FILE], bytes(16), dict(foff=0, size=4))

    def test_fixed_monster_bank_binds_its_pointer_to_a_registered_body(self):
        lba, base, sectors = monster_bank_loads.EXCEPTIONAL_BANKS[49]
        start = (lba - monster_bank_loads.DISC_LBA) * 2048
        end = start + sectors * 2048
        data = bytearray(end)
        struct.pack_into('<I', data, start, base + 16)
        entry = dict(kind='overlay', container='dungeon', exists=True, c_path='fixture.c',
                     foff=start + 16, size=12, true_name=f'func_{base + 16:08X}')
        registry = {'dungeon/func_fixture': entry}
        record = dict(resource_id=49, entry='dungeon/func_fixture')
        check = monster_bank_loads.exceptional_interval
        self.assertEqual(check(record, data, registry), (start, end))
        with self.assertRaisesRegex(ValueError, 'does not select a fixed monster bank'):
            check(dict(record, resource_id=48), data, registry)
        with self.assertRaisesRegex(ValueError, 'pointer differs from its registered C entry'):
            check(dict(record, entry='dungeon/func_other'), data, registry)
        entry['foff'] += 4
        with self.assertRaisesRegex(ValueError, 'pointer differs from its registered C entry'):
            check(record, data, registry)


if __name__ == '__main__':
    unittest.main()
