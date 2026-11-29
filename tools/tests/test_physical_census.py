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
            args = ['physical_census.py', '--root', temporary, '--slus-map', 'fixture.map',
                    '--slus-image', 'fixture.bin', '--check']
            stdout = io.StringIO()
            with patch('sys.argv', args), patch.object(census, 'census', return_value=report):
                with contextlib.redirect_stdout(stdout):
                    census.main()
            headline, *notes, repeats = stdout.getvalue().splitlines()
            self.assertEqual(headline, census.headline(report))
            self.assertEqual([line.split('\t', 2)[:2] for line in notes],
                             [['NOTE', key] for key, _ in census.SCAN_NOTES])
            self.assertIn('computed targets', next(line for line in notes if '\tcall_scan\t' in line))
            self.assertEqual(repeats, 'NOTE\tverified_copies\t16 unclassed physical bytes lie in verified copy ranges.')
        self.assertIn('sixteen leading zero bytes', next(line for line in notes if '\tcompressed_streams\t' in line))
        self.assertIn('GPU drawing', next(line for line in notes if '\tvideo_readback\t' in line))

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
