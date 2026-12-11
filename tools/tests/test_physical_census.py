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

    def test_check_prints_scan_limit_rows(self):
        report = {'town': dict(file_bytes=24, classes={'c_text': 8, 'unclassed': 16},
                               c_placement_bytes=0, unclassed_bytes_in_verified_copies=16)}
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            summary = root / census.SUMMARY
            summary.parent.mkdir(parents=True)
            summary.write_text(census.table(report))
            (root / census.README).write_text('# Fixture\n\n' + census.readme_row(report) + '\n')
            args = ['physical_census.py', '--root', temporary, '--slus-map', 'fixture.map',
                    '--slus-image', 'fixture.bin', '--check']
            stdout = io.StringIO()
            with patch('sys.argv', args), patch.object(census, 'census', return_value=report):
                with contextlib.redirect_stdout(stdout):
                    census.main()
            headline, *notes, repeats, first, floor, id_control = stdout.getvalue().splitlines()
            self.assertEqual(headline, census.headline(report))
            self.assertEqual([line.split('\t', 2)[:2] for line in notes],
                             [['NOTE', key] for key, _ in census.SCAN_NOTES])
            self.assertIn('computed targets', next(line for line in notes if '\tcall_scan\t' in line))
            self.assertEqual(repeats, 'NOTE\tverified_copies\t16 unclassed physical bytes lie in verified copy ranges.')
            self.assertEqual(first, 'NOTE\tfirst_instances\t0 unclassed physical bytes are first instances of repeated blocks.')
            self.assertTrue(floor.startswith('NOTE\tstream_floor\tThe stream scan accepts 0 parses'))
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

        encoded = encode(bytes(len(image)))
        encoded_command = pack(1, 16, image_start, 0, 0, 8, 4)
        alignment = bytes(len(encoded) % 2)
        palette_start = image_start + len(encoded) + len(alignment)
        # The encoded image still anchors the list when the palette command skips its upload.
        for flags, expected in ((0, [[palette_start, palette_start + len(palette)]]), (1, [])):
            command = pack(6, 16, palette_start, 0x7000, 3, flags, 0)
            retail = encoded_command + command + bytes(4) + encoded + alignment + palette
            self.assertEqual(census.image_list_source_spans(retail), expected)
            self.assertEqual(census.listed_streams(retail), {image_start: len(image)})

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
