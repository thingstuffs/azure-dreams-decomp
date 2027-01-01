"""Exercise the resource table readers on invented executable and disc geometry."""

from hashlib import sha256
import struct
import unittest
from unittest.mock import patch

from tools import scene_read_spans as reads
from tools.decoded.lz import encode


class SceneReadSpansTests(unittest.TestCase):
    def setUp(self):
        self.base = 0x8006c000
        self.program = bytearray(0x16800)
        self.program[:8] = b'PS-X EXE'
        struct.pack_into('<II', self.program, 0x18, self.base, 0x16000)
        self.volumes = {'town': (20, 100 * 2048), 'main': (200, 60 * 2048),
                        'dungeon': (400, 50 * 2048), 'ovmovie': (600, 80 * 2048)}
        self.records = []
        for group, (family, lba, shift, size) in enumerate([
                ('town', 20, 4, 8), ('dungeon', 400, 8, 4), ('main', 200, 2, 13)], 1):
            address = self.base + group * 8
            self.write(0x8006ce44 + 8 * group + 4, address)
            self.write(0x8006ce6c + 4 * group, 0)
            self.write(address, size << 23)
            self.write(address + 4, lba + shift)
            self.records.append(dict(category=reads.SCENE, group=group, container=family,
                                     foff=shift * 2048, size=size * 2048))
        self.write(0x80080c50, 36 << 23)
        self.write(0x80080c54, 604)
        self.records.append(dict(category=reads.MOVIE, group=0, container='ovmovie',
                                 foff=8192, size=36 * 2048))

    def write(self, address, value):
        struct.pack_into('<I', self.program, address - self.base + 0x800, value)

    def check(self):
        return reads.verify_records(self.records, self.program, self.volumes)

    def test_scene_table_refuses_a_shifted_extent_and_a_made_up_group(self):
        self.assertEqual(self.check()[reads.SCENE, 1], ('town', 8192, 16384))
        original = self.records[0]
        for mutation in ({'foff': 10240}, {'group': 4}):
            with self.subTest(mutation=mutation):
                self.records[0] = dict(original, **mutation)
                with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                    self.check()

    def test_movie_table_refuses_a_shorter_read_and_a_wrong_container(self):
        self.assertEqual(self.check()[reads.MOVIE, 0], ('ovmovie', 8192, 73728))
        original = self.records[-1]
        for mutation in ({'size': 35 * 2048}, {'container': 'town'}):
            with self.subTest(mutation=mutation):
                self.records[-1] = dict(original, **mutation)
                with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                    self.check()

    def test_mutated_descriptor_cannot_read_across_containers(self):
        self.write(self.base + 12, 119)
        with self.assertRaisesRegex(ValueError, 'outside a single disc container'):
            self.check()

    def test_scene_bulk_reads_in_pairs_then_uses_the_descriptor_tail(self):
        self.assertEqual(reads.scene_sector_count(0x200, 17), 17)
        self.assertEqual(reads.scene_sector_count(0x201, 17), 0x200 + 17)
        self.assertEqual(reads.scene_sector_count(0x401, 17), 0x400 + 17)

    def test_transition_reads_check_both_descriptors_and_the_continuation(self):
        for group, address in enumerate(reads.TRANSITION_DESCRIPTORS):
            sectors = 4 + group
            self.write(address, (sectors << 23) | 0x20000)
            self.write(address + 4, 200 + 8 * group)
            self.records.append(dict(category=reads.TRANSITION, group=group, container='main',
                                     foff=8 * group * 2048, size=sectors * 2048))

        transition = reads.TRANSITION_READERS
        fixture_readers = []
        for i, (name, _, size, _) in enumerate((*transition, *reads.CD_TRANSFER_READERS)):
            address = self.base + 0x1000 + i * 0x300
            data = bytes([i + 1]) * size
            offset = address - self.base + 0x800
            self.program[offset:offset + size] = data
            fixture_readers.append((name, address, size, sha256(data).hexdigest()))

        with patch.object(reads, 'TRANSITION_READERS', fixture_readers[:len(transition)]), \
                patch.object(reads, 'CD_TRANSFER_READERS', fixture_readers[len(transition):]):
            self.assertEqual(self.check()[reads.TRANSITION, 1], ('main', 16384, 10240))
            data_descriptor = reads.TRANSITION_DESCRIPTORS[1]
            self.write(data_descriptor, (5 << 23) | 0x21000)
            with self.assertRaisesRegex(ValueError, 'differs from its load window'):
                self.check()
            self.write(data_descriptor, (5 << 23) | 0x20000)
            self.write(data_descriptor + 4, 400)
            with self.assertRaisesRegex(ValueError, 'differs from its load window'):
                self.check()
            self.write(data_descriptor + 4, 208)
            self.records.pop()
            with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                self.check()
            name, address, _, _ = fixture_readers[2]
            self.write(address, 0)
            with self.assertRaisesRegex(ValueError, f'Reader {name} differs'):
                self.check()

    def test_indexed_sprite_table_requires_real_extents_and_destination(self):
        for index, (family, lba) in enumerate([('dungeon', 403), ('town', 25), ('town', 35)]):
            entry = 0x80071210 + index * 8
            descriptor = self.base + 0x40 + index * 8
            self.write(entry, descriptor)
            self.write(entry + 4, 0x80176000)
            self.write(descriptor, (7 << 23) | 0x176000)
            self.write(descriptor + 4, lba)
            first, _ = self.volumes[family]
            self.records.append(dict(category=reads.INDEXED_SPRITES, group=index, container=family,
                                     foff=(lba - first) * 2048, size=7 * 2048))
        self.assertEqual(self.check()[reads.INDEXED_SPRITES, 2], ('town', 15 * 2048, 7 * 2048))
        original = self.records[-1]
        for change in ({'foff': original['foff'] + 2048}, {'group': 3}):
            with self.subTest(change=change):
                self.records[-1] = dict(original, **change)
                with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                    self.check()
        self.records[-1] = original
        self.write(0x80071214, 0x80178000)
        with self.assertRaisesRegex(ValueError, 'differs from its consumer'):
            self.check()

    def test_indexed_sprite_row_must_fit_the_read(self):
        payload = bytearray(1024)
        struct.pack_into('<ii', payload, 0x1c, 512, 16)
        reads.check_sprite_bundle_payload(payload)
        struct.pack_into('<ii', payload, 0x1c, 514, 16)
        with self.assertRaisesRegex(ValueError, 'upload row lies outside'):
            reads.check_sprite_bundle_payload(payload)

    def test_town_door_records_match_the_selected_room_sector_extent(self):
        category = reads.TOWN_DOOR_SCENE
        packed = (6 << 23) | (reads.TOWN_SCENE_BASE & 0x7fffff)
        descriptors = {21: (packed, 25)}
        records = [dict(category=category, group=21, container='town', foff=5 * 2048, size=6 * 2048)]

        def check(rows=records, doors=descriptors):
            return reads.verify_records(rows, self.program, self.volumes, town_module_descriptors={category: doors})

        self.assertEqual(check()[category, 21], ('town', 5 * 2048, 6 * 2048))
        for change in ({'group': 31}, {'size': 5 * 2048}):
            with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                check([dict(records[0], **change)])
        with self.assertRaisesRegex(ValueError, 'differs from its load window'):
            check(doors={21: (packed + 4, 25)})
        with self.assertRaisesRegex(ValueError, 'repeat a sector extent'):
            check(doors={21: (packed, 25), 22: (packed, 25)})

    def test_town_door_selection_requires_a_direct_eligible_spawn(self):
        square = bytearray(reads.TOWN_SQUARE_SECTORS * 2048)
        base = reads.TOWN_SCENE_BASE
        entries = base + 64
        target = reads.TOWN_SQUARE_MAPS[0]
        descriptor = base + 128
        group_offset = reads.TOWN_SQUARE_GROUPS - base
        struct.pack_into('<7I', square, group_offset, 1, 0, 0, 0, entries, 0, 0)
        struct.pack_into('<BBHBBBBIIHH', square, entries - base,
                         0, 0x40, 1, 0, 3, 0, 0, target, reads.TOWN_DOOR_CALLBACK_ID, 0, 0)
        square[entries - base + 21] = 0x80
        struct.pack_into('<4HI', square, target - base, 12, 21, 0, 0, descriptor)
        struct.pack_into('<II', square, descriptor - base, 123, 456)
        with patch.object(reads, 'TOWN_SQUARE_ROOMS', {21}):
            self.assertEqual(reads.town_square_door_descriptors(square), {21: (123, 456)})
            for offset, value in ((group_offset + 8, 1), (entries - base + 2, 2),
                                  (entries - base + 6, 1), (entries - base + 7, 1),
                                  (entries - base + 12, 0), (target - base, 11)):
                with self.subTest(offset=offset):
                    changed = bytearray(square)
                    changed[offset] = value
                    with self.assertRaisesRegex(ValueError, 'missing a qualifying door record'):
                        reads.town_square_door_descriptors(changed)
            struct.pack_into('<I', square, target - base + 8, base + len(square))
            with self.assertRaisesRegex(ValueError, 'outside the loaded module'):
                reads.town_square_door_descriptors(square)

    def test_town_square_inverted_gate_can_have_multiple_spawns_for_one_map(self):
        square = bytearray(reads.TOWN_SQUARE_SECTORS * 2048)
        base = reads.TOWN_SCENE_BASE
        entries = base + 64
        target = reads.TOWN_SQUARE_MAPS[0]
        descriptor = base + 128
        group_offset = reads.TOWN_SQUARE_GROUPS - base
        struct.pack_into('<7I', square, group_offset, 1, 0, 0, 0, entries, 0, 0)
        for offset in (64, 84):
            struct.pack_into('<BBHBBBBIIHH', square, offset,
                             0, 0x41, 3512, 0, 3, 0, 0, target, reads.TOWN_DOOR_CALLBACK_ID, 0, 0)
        square[105] = 0x80
        struct.pack_into('<4HI', square, target - base, 12, 11, 0, 0, descriptor)
        struct.pack_into('<II', square, descriptor - base, 123, 456)
        with patch.object(reads, 'TOWN_SQUARE_ROOMS', {11}):
            self.assertEqual(reads.town_square_door_descriptors(square), {11: (123, 456)})
            conflicting = target + 20
            struct.pack_into('<I', square, 84 + 8, conflicting)
            struct.pack_into('<4HI', square, conflicting - base, 12, 11, 0, 0, descriptor)
            with self.assertRaisesRegex(ValueError, 'conflicting door destinations'):
                reads.town_square_door_descriptors(square)
            square[65] = 0x40
            square[85] = 0x40
            with self.assertRaisesRegex(ValueError, 'missing a qualifying door record'):
                reads.town_square_door_descriptors(square)

    def test_town_interior_door_requires_the_observed_map_record(self):
        base = reads.TOWN_SCENE_BASE
        spawn, target, descriptor = base + 16, base + 40, base + 64
        module = bytearray(128)
        struct.pack_into('<BBHBBBBIIHH', module, spawn - base,
                         0, 0x40, 1, 0, 0, 0, 0, target, reads.TOWN_DOOR_CALLBACK_ID, 0, 0)
        struct.pack_into('<HH4xI', module, target - base, 12, 42, descriptor)
        struct.pack_into('<II', module, descriptor - base, 123, 456)
        self.assertEqual(reads.town_interior_door_descriptor(module, spawn, 42), (123, 456))

        for field, value, message in (
                (spawn + 12, 0, 'spawn differs'),
                (spawn + 8, base + len(module), 'outside the loaded module'),
                (target, 11, 'map differs'),
                (target + 8, descriptor + 1, 'outside the loaded module')):
            with self.subTest(field=field):
                changed = module.copy()
                struct.pack_into('<I', changed, field - base, value)
                with self.assertRaisesRegex(ValueError, message):
                    reads.town_interior_door_descriptor(changed, spawn, 42)

    def test_town_home_rank_maps_share_the_alternate_descriptor(self):
        startup, alternate = 400, 408
        maps = {reads.TOWN_TRANSITION_MAP: struct.pack('<HH4xI', 12, 52, startup),
                reads.TOWN_HOME_MAPS: struct.pack('<3I', 100, 120, 140)}
        for rank, address in enumerate((100, 120, 140)):
            maps[address] = struct.pack('<HH4xI', 12, rank + 1, alternate)
        town = {reads.TOWN_HOME_VALUES: bytes([5, 6, 7, 0]), 0x800B2834: b'',
                startup: struct.pack('<II', 1000, 50), alternate: struct.pack('<II', 2000, 80)}

        def check():
            return reads.town_transition_descriptors(lambda address, size: maps[address],
                                                     lambda address, size: town[address])

        with patch.object(reads, 'check_reader'):
            self.assertEqual(check(), {0: (1000, 50), 1: (2000, 80)})
            maps[140] = struct.pack('<HH4xI', 12, 3, startup)
            with self.assertRaisesRegex(ValueError, 'ranks do not share a CD descriptor'):
                check()

    def test_town_minigame_slots_and_destination_match_the_starters(self):
        town = {0x800C22A4: b''}
        for slot, address in reads.TOWN_MINIGAME_SERVICES.items():
            town[reads.TOWN_SERVICES + slot * 4] = struct.pack('<I', address)
        packed = (3 << 23) | (reads.TOWN_MINIGAME_BASE & 0x7fffff)
        for group, address in enumerate(reads.TOWN_MINIGAME_DESCRIPTORS):
            town[address] = struct.pack('<II', packed, 25 + 5 * group)
        category = reads.TOWN_MINIGAME_MODULE

        def read_town(address, size):
            return town[address]

        with patch.object(reads, 'check_reader'):
            descriptors = reads.town_minigame_descriptors(read_town)
            table = reads.transfer_table(self.program, self.volumes, {category},
                                         town_module_descriptors={category: descriptors})
            self.assertEqual(table[category, 2], ('town', 15 * 2048, 3 * 2048))
            town[reads.TOWN_SERVICES + 124 * 4] = struct.pack('<I', 0)
            with self.assertRaisesRegex(ValueError, 'service slot 124 differs'):
                reads.town_minigame_descriptors(read_town)

    def test_town_script_map_reads_follow_all_selectors_and_require_agreement(self):
        slot, function = reads.TOWN_MAP_CHANGE_SERVICE
        slot_address = reads.TOWN_SERVICES + 4 * slot
        addresses = (100, 120, 140, 160, 180)
        script_maps = {
            slot_address: struct.pack('<I', function),
            reads.TOWN_SCRIPT_MAPS: struct.pack('<5I', *addresses),
            400: struct.pack('<II', 1000, 50),
            408: struct.pack('<II', 2000, 80),
        }
        for address, room in zip(addresses, (53, 54, 53, 53, 53), strict=True):
            script_maps[address] = struct.pack('<HH4xI', 12, room, 400 if room == 53 else 408)

        def check():
            return reads.town_script_scene_descriptors(lambda address, size: script_maps[address])

        self.assertEqual(check(), {53: (1000, 50), 54: (2000, 80)})
        for address, replacement, error in (
            (slot_address, struct.pack('<I', function + 4), 'service slot differs'),
            (120, struct.pack('<HH4xI', 12, 53, 408), 'differs from its selector'),
            (160, struct.pack('<HH4xI', 12, 53, 408), 'disagree on its descriptor'),
        ):
            with self.subTest(address=address), patch.dict(script_maps, {address: replacement}):
                with self.assertRaisesRegex(ValueError, error):
                    check()

    def test_town_script_cache_checks_derived_size_and_payload(self):
        base = reads.TOWN_SCENE_BASE
        module = bytearray(2048)
        buffer = base + 512
        script = bytes(range(256)) * 12
        struct.pack_into('<II', module, 24, base + 128, buffer + len(script) - 8)
        struct.pack_into('<II', module, 128, 2 << 23, 25)
        witnesses = {53: (base + 16, buffer, sha256(module).hexdigest(), sha256(script).hexdigest())}

        def checked_slice(family, offset, length):
            self.assertEqual((family, offset, length), ('town', 5 * 2048, len(script)))
            return script

        with patch.object(reads, 'TOWN_SCRIPT_CACHE_WITNESSES', witnesses):
            self.assertEqual(reads.town_script_cache_descriptor(module, 53, self.volumes, checked_slice),
                             (2 << 23, 25))
            with self.assertRaisesRegex(ValueError, 'cached script differs'):
                reads.town_script_cache_descriptor(module, 53, self.volumes,
                                                   lambda *args: b'\0' * len(script))
            struct.pack_into('<I', module, 128, 1 << 23)
            with self.assertRaisesRegex(ValueError, 'scene module differs'):
                reads.town_script_cache_descriptor(module, 53, self.volumes, checked_slice)
            record, start, _, digest = witnesses[53]
            witnesses[53] = (record, start, sha256(module).hexdigest(), digest)
            with self.assertRaisesRegex(ValueError, 'cache size differs'):
                reads.town_script_cache_descriptor(module, 53, self.volumes, checked_slice)

    def test_town_catalog_records_use_module_destination_and_fixed_texture_count(self):
        module = reads.TOWN_CATALOG_MODULE
        texture = reads.TOWN_CATALOG_TEXTURE
        packed = (49 << 23) | (reads.TOWN_CATALOG_BASE & 0x7fffff)
        self.write(reads.TOWN_CATALOG_DESCRIPTOR, packed)
        self.write(reads.TOWN_CATALOG_DESCRIPTOR + 4, 20)
        self.volumes['town'] = (20, 120 * 2048)
        lbas = list(range(69, 69 + reads.TOWN_CATALOG_COUNT))
        records = [dict(category=module, group=0, container='town', foff=0, size=49 * 2048)]
        records.extend(dict(category=texture, group=group, container='town', foff=(lba - 20) * 2048,
                            size=8 * 2048) for group, lba in enumerate(lbas))

        def check(rows):
            return reads.verify_records(rows, self.program, self.volumes, catalog_lbas=lbas)

        self.assertEqual(check(records)[texture, 49], ('town', (lbas[-1] - 20) * 2048, 8 * 2048))
        with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
            check(records[:-1])
        lbas[-1] = 200
        with self.assertRaisesRegex(ValueError, 'must read Town sectors'):
            check(records)
        self.write(reads.TOWN_CATALOG_DESCRIPTOR, packed + 4)
        with self.assertRaisesRegex(ValueError, 'differs from its load window'):
            check(records)

    def test_town_catalog_selectors_follow_phases_and_bounded_resource_pointers(self):
        base = reads.TOWN_CATALOG_BASE
        module = bytearray(reads.TOWN_CATALOG_SECTORS * reads.SECTOR_BYTES)
        phases = reads.TOWN_CATALOG_PHASES
        witnesses = {name: (base + 16 * i, 16, sha256(bytes(16)).hexdigest())
                     for i, name in enumerate(phases.values())}

        def put(address, value):
            struct.pack_into('<I', module, address - base, value)

        for phase, name in phases.items():
            put(reads.TOWN_CATALOG_HANDLERS + 4 * phase, witnesses[name][0])
        for group in range(reads.TOWN_CATALOG_COUNT):
            record = reads.TOWN_CATALOG_RESOURCES + 8 * group
            put(reads.TOWN_CATALOG_POINTERS + 4 * group, record)
            put(record + 4, 100 + group)
        with patch.object(reads, 'TOWN_CATALOG_MODULE_READERS', witnesses):
            self.assertEqual(reads.read_town_catalog_lbas(module), list(range(100, 150)))
            put(reads.TOWN_CATALOG_POINTERS, reads.TOWN_CATALOG_RESOURCES + 4)
            with self.assertRaisesRegex(ValueError, 'outside its resource records'):
                reads.read_town_catalog_lbas(module)
            put(reads.TOWN_CATALOG_HANDLERS + 4 * 12, base)
            with self.assertRaisesRegex(ValueError, 'differs from its dispatch table'):
                reads.read_town_catalog_lbas(module)
            module[0] = 1
            with self.assertRaisesRegex(ValueError, 'differs from the disc witness'):
                reads.read_town_catalog_lbas(module)

    def test_town_catalog_texture_requires_palette_and_complete_pixel_stream(self):
        palette = bytes(512)
        stream = encode(bytes(16384))
        transfer_size = 8 * reads.SECTOR_BYTES
        payload = (palette + stream).ljust(transfer_size, b'\0')
        self.assertEqual(reads.check_town_catalog_texture_payload(payload), len(palette + stream))
        with self.assertRaisesRegex(ValueError, 'wrong transfer size'):
            reads.check_town_catalog_texture_payload(payload[:-1])
        with self.assertRaisesRegex(ValueError, 'wrong decoded size'):
            short = (palette + encode(bytes(16382))).ljust(transfer_size, b'\0')
            reads.check_town_catalog_texture_payload(short)
        with self.assertRaisesRegex(ValueError, 'invalid backward reference'):
            invalid = (palette + b'\1\0\x10').ljust(transfer_size, b'\0')
            reads.check_town_catalog_texture_payload(invalid)

    def test_dungeon_startup_needs_all_six_scratch_reads(self):
        for group, address in enumerate(reads.DUNGEON_STARTUP_DESCRIPTORS):
            self.write(address, 2 << 23)
            self.write(address + 4, 400 + 2 * group)
            self.records.append(dict(category=reads.DUNGEON_STARTUP_READ, group=group, container='dungeon',
                                     foff=2 * group * reads.SECTOR_BYTES, size=2 * reads.SECTOR_BYTES))
        self.assertEqual(self.check()[reads.DUNGEON_STARTUP_READ, 5], ('dungeon', 20480, 4096))
        with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
            reads.verify_records(self.records[:-1], self.program, self.volumes)
        address = reads.DUNGEON_STARTUP_DESCRIPTORS[-1]
        self.write(address, 2 << 23 | 4)
        with self.assertRaisesRegex(ValueError, 'must read Dungeon sectors to scratch'):
            self.check()
        self.write(address, 2 << 23)
        self.write(address + 4, 200)
        with self.assertRaisesRegex(ValueError, 'must read Dungeon sectors to scratch'):
            self.check()

    def test_dungeon_startup_checks_both_reset_copies(self):
        module = bytes(range(16))
        extents = {(reads.FLOOR_MODULE_READ, group): ('dungeon', start, len(module))
                   for group, start in enumerate((8192, 16384))}
        program_span = reads.executable_reader(self.program)(self.base, 16)
        resident = {'file_load_com': (self.base, 16, sha256(program_span).hexdigest())}
        with (patch.object(reads, 'DUNGEON_GRAPHICS_READERS', resident),
              patch.object(reads, 'DUNGEON_STARTUP_RESET', (0, len(module), sha256(module).hexdigest()))):
            reads.check_dungeon_graphics_readers(self.program)
            reads.check_dungeon_startup_readers(extents, lambda *_: module)
            with self.assertRaisesRegex(ValueError, 'floor module 1 differs'):
                reads.check_dungeon_startup_readers(extents,
                                                    lambda _, start, size: module if start == 8192 else bytes(size))
            self.write(self.base, 1)
            with self.assertRaisesRegex(ValueError, 'file_load_com differs'):
                reads.check_dungeon_graphics_readers(self.program)

    def test_dungeon_startup_menu_bounds_allow_the_known_scratch_tail(self):
        menu = (struct.pack('<HHIhhhhHH', 5, 16, 20, 320, 256, 64, 128, 0, 0)
                + bytes(64 * 128 * 2 - 20))
        reads.check_dungeon_startup_payload(0, menu)
        for group, payload in ((1, menu), (0, menu[:-1]), (0, menu[:4] + struct.pack('<I', 24) + menu[8:])):
            with self.assertRaisesRegex(ValueError, 'menu upload differs'):
                reads.check_dungeon_startup_payload(group, payload)

    def test_dungeon_startup_graphics_bound_images_and_palette_aliases(self):
        stream = encode(bytes(8))
        palette = struct.pack('<HHIhhhh', 8, 16, 36, 0x7f00, 1, 0, 0)
        image = struct.pack('<HHIhhhh', 1, 16, 40, 768, 256, 2, 2)
        payload = bytearray(palette + image + bytes(8) + stream + bytes(64))
        reads.check_dungeon_startup_payload(2, payload)
        for offset, fmt, value, reason in (
            (2, '<H', 12, 'invalid Dungeon graphics command'),
            (4, '<I', 20, 'invalid Dungeon graphics command'),
            (4, '<I', 128, 'graphics source lies outside its payload'),
            (8, '<h', 0x6fff, 'palette lies outside'),
            (10, '<h', 8, 'palette lies outside'),
            (24, '<h', 1023, 'image lies outside VRAM'),
            (28, '<h', 4, 'wrong decoded size'),
        ):
            with self.subTest(offset=offset, value=value):
                invalid = payload[:]
                struct.pack_into(fmt, invalid, offset, value)
                with self.assertRaisesRegex(ValueError, reason):
                    reads.check_dungeon_startup_payload(2, invalid)

    def test_floor_package_readers_use_track_field_from_each_copy(self):
        digest = sha256(bytes(16)).hexdigest()
        starts = (8192, 65536)
        extents = {(reads.FLOOR_MODULE_READ, i): ('dungeon', start, reads.FLOOR_MODULE[1])
                   for i, start in enumerate(starts)}
        tables = {start + reads.FLOOR_TRACKS: bytes((0x29, 0, i, 0, 0)) * 10
                  for i, start in enumerate(starts, 1)}

        def read(family, start, size):
            self.assertEqual(family, 'dungeon')
            return tables.get(start, bytes(size))

        with patch.multiple(reads, FLOOR_BUILD_READER=(0, 16, digest),
                            FLOOR_PACKAGE_LOOKUP=(self.base + 0x100, 16, digest),
                            FLOOR_PACKAGE_CREATOR=(0, 16, digest)):
            selectors = reads.read_floor_package_selectors(self.program, extents, read)
            self.assertEqual(selectors, set(range(1, 27)))
            tables[starts[1] + reads.FLOOR_TRACKS] = bytes((0x29, 0, 27, 0, 0)) * 10
            with self.assertRaisesRegex(ValueError, 'track lies outside'):
                reads.read_floor_package_selectors(self.program, extents, read)

    def test_floor_package_records_use_resident_descriptors_and_deduplicate(self):
        self.write(reads.FLOOR_PACKAGE_TABLE + 4, self.base)
        self.write(reads.FLOOR_PACKAGE_TABLE + 8, self.base)
        self.write(self.base, 2 << 23)
        self.write(self.base + 4, 403)
        record = dict(category=reads.FLOOR_PACKAGE_READ, group=1, container='dungeon', foff=6144, size=4096)
        args = (self.program, self.volumes)
        self.assertEqual(reads.verify_records([record], *args, package_selectors={1, 2}),
                         {(reads.FLOOR_PACKAGE_READ, 1): ('dungeon', 6144, 4096)})
        with self.assertRaisesRegex(ValueError, 'missing Dungeon floor package selectors'):
            reads.verify_records([record], *args)
        self.write(self.base + 4, 20)
        with self.assertRaisesRegex(ValueError, 'must read Dungeon sectors to scratch'):
            reads.verify_records([record], *args, package_selectors={1, 2})

    def test_floor_package_checks_half_height_decodes_and_exact_destinations(self):
        stream = encode(bytes(8192))
        image_one = struct.pack('<HHIhhhh', 1, 16, 52, 768, 0, 64, 128)
        image_two = struct.pack('<HHIhhhh', 1, 16, 52 + len(stream), 768, 64, 64, 128)
        palette = struct.pack('<HHIhhhh', 7, 16, 52 + 2 * len(stream), 0x7bc0, 16, 0, 0)
        payload = image_one + image_two + palette + bytes(4) + stream * 2 + bytes(512)
        reads.check_dungeon_graphics_payload(payload, floor_package=True)
        with self.assertRaisesRegex(ValueError, 'wrong decoded size'):
            reads.check_dungeon_graphics_payload(payload)
        with self.assertRaisesRegex(ValueError, 'different image or palette commands'):
            changed = payload[:24] + struct.pack('<h', 704) + payload[26:]
            reads.check_dungeon_graphics_payload(changed, floor_package=True)

    def test_sound_tables_refuse_invented_ids_and_coordinates(self):
        tables = {
            reads.EFFECT_BANK: [i + part for i in range(0x8006e61c, 0x8006e6f4, 12) for part in (4, 8)],
            reads.SOUND_SET: list(range(0x8006e6f4, 0x8006e704, 4)),
            reads.SOUND_STREAM: list(range(0x8006e704, 0x8006e7b4, 4)),
        }
        for address in range(0x8006e61c, 0x8006e6f4, 12):
            self.write(address, 1)
        for category, entries in tables.items():
            with self.subTest(category=category):
                records = []
                for group, address in enumerate(entries):
                    descriptor = self.base + 0x200 + group * 8
                    destination = 0 if group % 2 == 0 else 0x30000
                    self.write(address, descriptor)
                    self.write(descriptor, (1 << 23) | destination)
                    self.write(descriptor + 4, 20 + group)
                    records.append(dict(category=category, group=group, container='town',
                                        foff=group * 2048, size=2048))
                self.records = records
                self.assertEqual(len(self.check()), len(entries))
                original = records[-1]
                for change in ({'group': len(entries)}, {'foff': len(entries) * 2048}):
                    records[-1] = dict(original, **change)
                    with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                        self.check()

    def test_town_texture_descriptors_bind_extent_and_upload_destination(self):
        self.records = []
        for group, descriptor in enumerate(range(0x80080bac, 0x80080c1c, 8)):
            self.write(descriptor, (1 << 23) | 0x20000)
            self.write(descriptor + 4, 20 + group)
            self.records.append(dict(category=reads.TOWN_TEXTURES, group=group, container='town',
                                     foff=group * 2048, size=2048))
        self.assertEqual(len(self.check()), 14)
        original = self.records[0]
        for change in ({'group': 14}, {'size': 4096}):
            self.records[0] = dict(original, **change)
            with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                self.check()
        self.records[0] = original
        self.write(0x80080bac, (1 << 23) | 0x26000)
        with self.assertRaisesRegex(ValueError, 'differs from its consumer'):
            self.check()

    def test_town_character_catalog_aliases_share_one_read(self):
        town = bytearray(0x60000)
        catalog = reads.TOWN_RESOURCE_CATALOG - reads.TOWN_ENGINE_DELTA
        descriptor = self.base + 0x800
        for slot in range(1, 14):
            struct.pack_into('<I', town, catalog + slot * 4, descriptor)
        self.write(descriptor, 4 << 23)
        self.write(descriptor + 4, 23)
        record = dict(category=reads.TOWN_CHARACTERS, group=1, container='town',
                      foff=3 * 2048, size=4 * 2048)
        verify = lambda rows: reads.verify_records(rows, self.program, self.volumes, town)
        self.assertEqual(verify([record]), {(reads.TOWN_CHARACTERS, 1): ('town', 6144, 8192)})
        for mutation in ({'group': 4}, {'size': 4096}):
            with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                verify([dict(record, **mutation)])
        self.write(descriptor, (4 << 23) | 0x20000)
        with self.assertRaisesRegex(ValueError, 'differs from its consumer'):
            verify([record])

    def test_town_runtime_catalog_requires_every_scratch_read(self):
        self.records = []
        for group in range(reads.TOWN_RUNTIME_COUNT):
            address = reads.TOWN_RUNTIME_TABLE + 8 * group
            self.write(address, 2 << 23)
            self.write(address + 4, 20 + 2 * group)
            self.records.append(dict(category=reads.TOWN_RUNTIME_RESOURCES, group=group, container='town',
                                     foff=2 * group * reads.SECTOR_BYTES, size=2 * reads.SECTOR_BYTES))
        expected = ('town', 4 * reads.SECTOR_BYTES, 2 * reads.SECTOR_BYTES)
        self.assertEqual(self.check()[reads.TOWN_RUNTIME_RESOURCES, 2], expected)
        last = self.records.pop()
        with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
            self.check()
        self.records.append(dict(last, size=reads.SECTOR_BYTES))
        with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
            self.check()
        self.records[-1] = last
        self.write(reads.TOWN_RUNTIME_TABLE, 2 << 23 | 4)
        with self.assertRaisesRegex(ValueError, 'must read Town sectors to scratch'):
            self.check()
        self.write(reads.TOWN_RUNTIME_TABLE, 2 << 23)
        self.write(reads.TOWN_RUNTIME_TABLE + 4, 200)
        with self.assertRaisesRegex(ValueError, 'must read Town sectors to scratch'):
            self.check()

    def test_town_runtime_payload_checks_command_and_decoded_block_boundaries(self):
        size = reads.TOWN_RUNTIME_BLOCK_BYTES
        stream = encode(b'\x01' * size)
        first, second = 28, 28 + len(stream)
        header = struct.pack('<HHiiHHiiHH', 3, 12, first, 0, 3, 12, second, size, 0, 0)
        payload = header + stream + stream
        reads.check_town_runtime_payload(payload)
        reads.check_town_runtime_payload(struct.pack('<HHiiHH', 3, 12, 16, 0, 0, 0) + stream)
        invalid = [
            (2, '<H', 16, 'invalid Town runtime resource command'),
            (24, '<H', 3, 'invalid Town runtime resource command'),
            (20, '<i', size + 1, 'outside its expected pixel block'),
            (4, '<i', first - 1, 'outside its payload'),
            (16, '<i', first, 'outside its payload'),
            (16, '<i', second - 1, 'truncated compressed stream'),
        ]
        for offset, fmt, replacement, reason in invalid:
            with self.subTest(offset=offset, replacement=replacement):
                changed = bytearray(payload)
                struct.pack_into(fmt, changed, offset, replacement)
                with self.assertRaisesRegex(ValueError, reason):
                    reads.check_town_runtime_payload(changed)
        with self.assertRaisesRegex(ValueError, 'truncated Town runtime resource command list'):
            reads.check_town_runtime_payload(payload[:24])
        with self.assertRaisesRegex(ValueError, 'wrong pixel block size'):
            reads.check_town_runtime_payload(payload[:second] + encode(b'\x01' * (size - 1)))
        with self.assertRaisesRegex(ValueError, 'decoded size exceeds limit'):
            reads.check_town_runtime_payload(payload[:second] + encode(b'\x01' * (size + 1)))

    def test_floor_tracks_and_variants_resolve_only_consumed_descriptors(self):
        module = bytearray(reads.FLOOR_MODULE[1])
        module[reads.FLOOR_TRACKS:reads.FLOOR_TRACKS + 50] = bytes((0x29, 2, 1, 1, 0)) * 10
        descriptor = self.base + 0x100
        self.write(descriptor, 2 << 23)
        self.write(descriptor + 4, 407)
        for address in [0x8001f58c, *range(0x8001f594, 0x8001f5f4, 4), 0x8001f608]:
            struct.pack_into('<I', module, address - reads.FLOOR_MODULE_BASE, descriptor)
        layout = self.base + 0x200
        self.write(0x8006e7f0 + 0x29 * 4, layout)
        self.write(layout, descriptor)
        self.write(layout + 4, 2)
        records = [
            dict(category=category, group=group, container='dungeon', foff=offset * 2048, size=size * 2048)
            for category, group, offset, size in (
                (reads.FLOOR_IMAGES, 1, 7, 2),
                (reads.FLOOR_LAYOUTS, 1, 7, 2),
                (reads.FLOOR_CHUNKS, 0x52, 7, 2),
                (reads.FLOOR_CHUNKS, 0x53, 23, 16),
            )
        ]

        def verify(rows):
            return reads.verify_records(rows, self.program, self.volumes, floor_module=module)

        self.assertEqual(len(verify(records)), 4)
        for index, original in enumerate(records):
            for mutation in ({'group': 123}, {'foff': 0}):
                with self.subTest(record=original, mutation=mutation):
                    changed = records.copy()
                    changed[index] = dict(original, **mutation)
                    with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                        verify(changed)
        module[reads.FLOOR_TRACKS + 3] = 3
        with self.assertRaisesRegex(ValueError, 'floor track image index'):
            verify(records)

    def test_chunk_decoding_restarts_at_each_transfer_and_respects_the_total_limit(self):
        first = encode(b'sample floor')
        second = encode(b'another floor')
        data = first.ljust(reads.CHUNK_BYTES, b'\0') + second
        self.assertEqual(reads.check_chunk_payload(data, 30), 5)
        with self.assertRaisesRegex(ValueError, 'decoded size exceeds limit'):
            reads.check_chunk_payload(data, 23)
        with self.assertRaisesRegex(ValueError, 'truncated compressed stream'):
            reads.check_chunk_payload(data[:-1], 30)

    def test_town_map_reads_follow_the_variant_table_and_skip_special_kind(self):
        town = bytearray(0x60000)
        variants = reads.TOWN_MAP_VARIANTS[0] - reads.TOWN_ENGINE_DELTA
        town[variants:variants + 3 * 32:32] = bytes((0, 2, 0x29))
        catalog = reads.TOWN_CHUNK_TABLES[0]
        descriptor, layout = catalog, catalog + 8
        for kind in (0, 2):
            self.write(0x8006e7f0 + kind * 4, layout)
        struct.pack_into('<IIIH', town, catalog - reads.TOWN_ENGINE_DELTA, 16 << 23, 28, descriptor, 2)
        records = [dict(category=reads.TOWN_CHUNKS, group=group, container='town',
                        foff=(8 + group * 16) * 2048, size=16 * 2048) for group in (0, 1)]
        self.assertEqual(len(reads.verify_records(records, self.program, self.volumes, town)), 2)
        for mutation in ({'group': 4}, {'size': 8 * 2048}):
            with self.subTest(mutation=mutation):
                with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                    reads.verify_records([dict(records[0], **mutation), records[1]],
                                         self.program, self.volumes, town)
        self.write(0x8006e7f0 + 2 * 4, catalog - 4)
        with self.assertRaisesRegex(ValueError, 'outside its catalog'):
            reads.verify_records(records, self.program, self.volumes, town)

    def test_town_setup_binds_scratch_reads_from_both_loaded_images(self):
        town = bytearray(0x60000)
        records = []
        for group, (owner, address, family) in enumerate(reads.TOWN_SETUP_DESCRIPTORS):
            first, _ = self.volumes[family]
            if owner == 'town':
                struct.pack_into('<II', town, address - reads.TOWN_ENGINE_DELTA, 2 << 23, first + group)
            else:
                self.write(address, 2 << 23)
                self.write(address + 4, first + group)
            records.append(dict(category=reads.TOWN_SETUP, group=group, container=family,
                                foff=group * 2048, size=4096))
        self.assertEqual(len(reads.verify_records(records, self.program, self.volumes, town)), 6)
        for change in ({'group': 6}, {'size': 2048}):
            with self.subTest(change=change):
                with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                    reads.verify_records([dict(records[0], **change), *records[1:]],
                                         self.program, self.volumes, town)

    def test_town_building_reads_require_their_fixed_destinations(self):
        town = bytearray(0x60000)
        records = []
        first, _ = self.volumes['town']
        for group, (address, destination) in enumerate(reads.TOWN_BUILDING_DESCRIPTORS):
            lba = first + 2 * group
            packed = (2 << 23) | (destination & 0x7fffff)
            struct.pack_into('<II', town, address - reads.TOWN_ENGINE_DELTA, packed, lba)
            records.append(dict(category=reads.TOWN_BUILDINGS, group=group, container='town',
                                foff=group * 4096, size=4096))
        self.assertEqual(len(reads.verify_records(records, self.program, self.volumes, town)), 2)
        with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
            reads.verify_records(records[:1], self.program, self.volumes, town)
        for address, destination in reads.TOWN_BUILDING_DESCRIPTORS:
            offset = address - reads.TOWN_ENGINE_DELTA
            struct.pack_into('<I', town, offset, 2 << 23)
            with self.assertRaisesRegex(ValueError, 'descriptor differs from its consumer'):
                reads.verify_records(records, self.program, self.volumes, town)
            struct.pack_into('<I', town, offset, (2 << 23) | (destination & 0x7fffff))

    def test_town_building_readers_require_both_issuers(self):
        resource = b'test resource reader'
        building = b'test building reader'
        witnesses = (
            ('building resources', 0x800B9890, len(resource), sha256(resource).hexdigest()),
            ('building tiles', 0x800B98B4, len(building), sha256(building).hexdigest()),
        )
        blocks = {address - reads.TOWN_ENGINE_DELTA: body
                  for (_, address, _, _), body in zip(witnesses, (resource, building))}

        def checked_slice(family, offset, size):
            self.assertEqual(family, 'town')
            return blocks[offset][:size]

        digest = sha256(reads.executable_reader(self.program)(self.base, 32)).hexdigest()
        with patch.object(reads, 'TOWN_BUILDING_READERS', witnesses), \
                patch.object(reads, 'CD_TRANSFER_READERS', ()), \
                patch.object(reads, 'TOWN_TRANSITION_READER', ('transition', self.base, 32, digest)), \
                patch.object(reads, 'FILE_LOAD_COM_WITNESS', (self.base, 32, digest)):
            reads.check_town_building_readers(self.program, checked_slice)
            for name, address, _, _ in witnesses:
                offset = address - reads.TOWN_ENGINE_DELTA
                original = blocks[offset]
                blocks[offset] = original[:-1] + b'X'
                with self.subTest(reader=name), self.assertRaisesRegex(ValueError, name):
                    reads.check_town_building_readers(self.program, checked_slice)
                blocks[offset] = original

    def test_town_map_file_list_requires_the_installed_builder_and_consumer(self):
        setup, loader, callbacks = (self.base + n for n in (0x100, 0x110, 0x120))
        builder = reads.TOWN_MAP_FILE_BUILDER[1]
        setup_slot = reads.TOWN_DISPATCH_RECORDS + 12 * reads.TOWN_MAP_FILE_BUILDER_ENTRY + 4
        load_slot = reads.TOWN_DISPATCH_RECORDS + 12 * reads.TOWN_MAP_FILE_LOADER_ENTRY + 4
        self.write(setup_slot, setup)
        self.write(load_slot, loader)
        self.write(setup, callbacks)
        self.write(callbacks, builder)
        self.write(loader + 12, reads.TOWN_MAP_FILE_LIST)
        variant, kind = reads.TOWN_MAP_FILE_VARIANT
        variant_address = reads.TOWN_MAP_VARIANTS[0] + 32 * variant
        town = {builder: bytes(32), variant_address: bytes((kind, 0, 0, 0))}
        for room, (room_kind, expected_pair) in reads.TOWN_MAP_FILE_ROOM_PAIRS.items():
            town[reads.TOWN_MAP_VARIANTS[0] + 32 * room] = bytes((room_kind, 0, 0, 0))
            town[reads.TOWN_MAP_FILE_PAIRS + 8 * room_kind] = struct.pack('<II', *expected_pair)
        descriptors = {}
        for group, address in enumerate(reads.TOWN_MAP_FILE_DESCRIPTORS):
            descriptors[group] = (2 << 23, self.volumes['town'][0] + 2 * group)
            town[address] = struct.pack('<II', *descriptors[group])
        read = reads.executable_reader(self.program)

        def read_town(address, size):
            return town[address][:size]

        witness = ('builder', builder, 32, sha256(town[builder]).hexdigest())
        with patch.object(reads, 'TOWN_MAP_FILE_BUILDER', witness):
            self.assertEqual(reads.town_map_file_descriptors(read, read_town), descriptors)
            self.write(callbacks, builder + 4)
            with self.assertRaisesRegex(ValueError, 'callback differs'):
                reads.town_map_file_descriptors(read, read_town)
            self.write(callbacks, builder)
            self.write(loader + 12, reads.TOWN_MAP_FILE_LIST + 4)
            with self.assertRaisesRegex(ValueError, 'names a different list'):
                reads.town_map_file_descriptors(read, read_town)
            self.write(loader + 12, reads.TOWN_MAP_FILE_LIST)
            town[variant_address] = bytes((kind + 1, 0, 0, 0))
            with self.assertRaisesRegex(ValueError, 'variant differs'):
                reads.town_map_file_descriptors(read, read_town)
            town[variant_address] = bytes((kind, 0, 0, 0))
            for room, (room_kind, expected_pair) in reads.TOWN_MAP_FILE_ROOM_PAIRS.items():
                file_pair = reads.TOWN_MAP_FILE_PAIRS + 8 * room_kind
                town[file_pair] = struct.pack('<II', expected_pair[0], expected_pair[0])
                with self.subTest(room=room), self.assertRaisesRegex(ValueError, f'room {room} map file pair differs'):
                    reads.town_map_file_descriptors(read, read_town)
                town[file_pair] = struct.pack('<II', *expected_pair)

        category = reads.TOWN_MAP_FILES
        records = [dict(category=category, group=group, container='town', foff=group * 4096, size=4096)
                   for group in descriptors]
        by_category = {category: descriptors}
        self.assertEqual(len(reads.verify_records(records, self.program, self.volumes,
                                                  town_module_descriptors=by_category)), len(records))
        sectors, lba = descriptors[0]
        descriptors[0] = (sectors | 0x10000, lba)
        with self.assertRaisesRegex(ValueError, 'differs from its load window'):
            reads.verify_records(records, self.program, self.volumes, town_module_descriptors=by_category)

    def test_default_scene_uses_the_resident_descriptor(self):
        self.write(0x800812f8, 4 << 23 | 0x16000)
        self.write(0x800812fc, 25)
        record = dict(category=reads.TOWN_DEFAULT_SCENE, group=0, container='town',
                      foff=5 * 2048, size=4 * 2048)
        self.records = [record]
        self.assertEqual(len(self.check()), 1)
        for change in ({'group': 1}, {'foff': 6 * 2048}):
            with self.subTest(change=change):
                self.records = [dict(record, **change)]
                with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                    self.check()

    def test_town_home_cache_uses_the_initialized_length_and_preload_key(self):
        base = reads.TOWN_SCENE_BASE
        records = (base + 16, base + 32, base + 48)
        descriptor = base + 64
        buffer = base + 128
        payload = bytes(2200)
        first, _ = self.volumes['town']
        lba = first + 2
        module = bytearray(256)
        key = (3 << 24) | (1 << 23)
        for address in records:
            struct.pack_into('<I4xII', module, address - base,
                             key, descriptor, buffer + len(payload) - 8)
        struct.pack_into('<II', module, descriptor - base, 0, lba)

        def checked_slice(family, offset, size):
            self.assertEqual((family, offset, size), ('town', 4096, len(payload)))
            return payload

        def check(data):
            witness = (len(data), sha256(data).hexdigest())
            with patch.object(reads, 'TOWN_HOME_CACHE_SOURCE_RECORDS', records), \
                    patch.object(reads, 'TOWN_HOME_CACHE_BUFFER', buffer), \
                    patch.object(reads, 'TOWN_HOME_CACHE_MODULE_WITNESS', witness), \
                    patch.object(reads, 'TOWN_HOME_CACHE_PAYLOAD_SHA256', sha256(payload).hexdigest()):
                return reads.town_home_cache_source(data, self.volumes, checked_slice)

        self.assertEqual(check(module), (2 << 23, lba))
        changed = module.copy()
        struct.pack_into('<I', changed, records[0] - base, key ^ (1 << 23))
        with self.assertRaisesRegex(ValueError, 'changed its preload key'):
            check(changed)
        changed = module.copy()
        struct.pack_into('<I', changed, records[0] - base + 12, buffer + len(payload))
        with self.assertRaisesRegex(ValueError, 'sources disagree'):
            check(changed)
        struct.pack_into('<I', module, descriptor - base, 1)
        with self.assertRaisesRegex(ValueError, 'installed size or read window'):
            check(module)

    def test_town_staged_cache_checks_the_source_and_payload(self):
        base = reads.TOWN_SCENE_BASE
        room, record, descriptor, buffer = 7, base + 16, base + 64, base + 128
        length = 4120
        first, _ = self.volumes['town']
        lba = first + 2
        module = bytearray(256)
        payload = bytes(length)
        key = (room << 24) | (1 << 23)
        struct.pack_into('<I4xII', module, record - base, key, descriptor, buffer + length - 8)
        struct.pack_into('<II', module, descriptor - base, 0, lba)

        def checked_slice(family, offset, size):
            self.assertEqual((family, offset, size), ('town', 4096, length))
            return payload

        def check(data, source=record, read=checked_slice, module_digest=None):
            witness = (source, buffer, module_digest or sha256(data).hexdigest(), sha256(payload).hexdigest())
            with patch.dict(reads.TOWN_STAGED_CACHE_WITNESSES, {room: witness}, clear=True):
                return reads.town_staged_cache_descriptor(data, room, self.volumes, read)

        self.assertEqual(check(module), (3 << 23, lba))
        for field, value, message in (
                (record, key + (1 << 16), 'changed its preload key'),
                (record + 8, base + len(module), 'descriptor lies outside'),
                (record + 12, buffer, 'installed size or read window'),
                (descriptor, 1, 'installed size or read window'),
                (descriptor + 4, first + 99, 'installed size or read window')):
            with self.subTest(field=field):
                changed = module.copy()
                struct.pack_into('<I', changed, field - base, value)
                with self.assertRaisesRegex(ValueError, message):
                    check(changed)
        with self.assertRaisesRegex(ValueError, 'source record lies outside'):
            check(module, source=base + len(module))
        with self.assertRaisesRegex(ValueError, 'staged cache module'):
            check(module, module_digest=sha256(bytes(len(module))).hexdigest())
        with self.assertRaisesRegex(ValueError, 'staged cache payload'):
            check(module, read=lambda *_: bytes([1]) * length)

    def test_town_square_cache_keeps_preload_keys_separate_from_room_ids(self):
        base = reads.TOWN_SCENE_BASE
        source, descriptor, buffer = base + 16, base + 32, base + 64
        key = 31
        payload = bytes(1800)
        first, _ = self.volumes['town']
        module = bytearray(256)
        struct.pack_into('<I4xII', module, source - base, key << 24, descriptor, buffer + len(payload) - 8)
        struct.pack_into('<II', module, descriptor - base, 0, first)
        with patch.dict(reads.TOWN_SQUARE_CACHE_WITNESSES, {key: (source, sha256(payload).hexdigest())}, clear=True), \
                patch.object(reads, 'TOWN_SQUARE_CACHE_BUFFER', buffer):
            descriptors = reads.town_square_cache_descriptors(module, self.volumes, lambda *_: payload)
        group = reads.TOWN_SQUARE_CACHE_GROUP_BASE + key
        self.assertEqual(descriptors, {group: (1 << 23, first)})
        category = reads.TOWN_STAGED_CACHE
        added = dict(category=category, group=group, container='town', foff=0, size=2048)
        transfers = {category: descriptors}
        self.assertEqual(reads.verify_records([added], self.program, self.volumes, town_module_descriptors=transfers),
                         {(category, group): ('town', 0, 2048)})
        with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
            reads.verify_records([dict(added, group=key)], self.program, self.volumes,
                                 town_module_descriptors=transfers)

    def test_spawn_tables_stop_before_the_final_floor(self):
        self.volumes['dungeon'] = (0x3f5e, 60 * 2048)
        self.records = [dict(category=reads.FLOOR_SPAWNS, group=floor, container='dungeon',
                             foff=floor * 2048, size=2048) for floor in range(1, 40)]
        self.assertEqual(len(self.check()), 39)
        original = self.records[-1]
        for change in ({'group': 40, 'foff': 40 * 2048}, {'size': 4096}):
            with self.subTest(change=change):
                self.records[-1] = dict(original, **change)
                with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                    self.check()

    def test_spawn_tables_authenticate_packer_and_both_loaded_readers(self):
        executable = bytearray(32)
        module = bytearray(range(64))
        packer = (0, 32, sha256(executable).hexdigest())
        readers = {
            'choose_floor_layout_and_load_encounters': (0, 32, sha256(module[:32]).hexdigest()),
            'load_floor_spawn_tables': (32, 32, sha256(module[32:]).hexdigest()),
        }
        copies = {0: module, 64: module.copy()}
        transfers = {(reads.FLOOR_MODULE_READ, group): ('dungeon', start, 64)
                     for group, start in enumerate(copies)}

        def read(_family, start, size):
            return copies[start][:size]

        with patch.object(reads, 'RESOURCE_DESCRIPTOR_PACKER', packer), \
             patch.object(reads, 'FLOOR_SPAWN_MODULE_READERS', readers):
            reads.check_floor_spawn_readers(executable, transfers, read)
            for data, offset, name in (
                (executable, 0, 'pack_tagged_resource_descriptor'),
                (copies[0], 0, 'choose_floor_layout_and_load_encounters in floor module 0'),
                (copies[64], 32, 'load_floor_spawn_tables in floor module 1'),
            ):
                with self.subTest(reader=name):
                    data[offset] ^= 1
                    try:
                        with self.assertRaisesRegex(ValueError, name):
                            reads.check_floor_spawn_readers(executable, transfers, read)
                    finally:
                        data[offset] ^= 1
            del transfers[reads.FLOOR_MODULE_READ, 1]
            with self.assertRaisesRegex(ValueError, 'missing floor module 1'):
                reads.check_floor_spawn_readers(executable, transfers, read)

    def test_floor_module_reads_keep_their_loaded_destination_and_extent(self):
        desc = struct.pack('<IIII', 5 << 23 | 0x16000, 402, 7 << 23 | 0x16000, 420)
        records = [
            dict(category=reads.FLOOR_MODULE_READ, group=group, container='dungeon',
                 foff=offset * 2048, size=size * 2048)
            for group, offset, size in [(0, 2, 5), (1, 20, 7)]
        ]
        self.assertEqual(len(reads.verify_records(
            records, self.program, self.volumes, floor_descriptors=desc)), 2)
        for change in ({'group': 2}, {'size': 4 * 2048}):
            with self.subTest(change=change):
                with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                    reads.verify_records([dict(records[0], **change), records[1]], self.program, self.volumes,
                                         floor_descriptors=desc)

    def test_callback_modules_require_both_floor_readers_and_selected_descriptors(self):
        destination = reads.CALLBACK_MODULE_BASE & 0x7fffff
        payload = {
            (0, 32): b'c' * 32,
            (64, 32): b'l' * 32,
            (96, 3): bytes([1, 0, 0]),
            (128, 16): struct.pack('<IIII', 3 << 23 | destination, 403, 2 << 23 | destination, 412),
            (256, 32): b'b' * 32,
            (512, 32): b'b' * 32,
            (288, 50): bytes([0, 0, 0, 0, 1]) * 10,
            (544, 50): bytes([0, 0, 0, 0, 3]) * 10,
        }
        resident = {name: (start, 32, sha256(payload[start, 32]).hexdigest())
                    for name, start in [('callback dispatch', 0), ('indexed loader', 64)]}
        floor = (0, 32, sha256(payload[256, 32]).hexdigest())
        transfers = {(reads.FLOOR_MODULE_READ, group): ('dungeon', start, reads.FLOOR_MODULE[1])
                     for group, start in enumerate((256, 512))}
        self.records = [
            dict(category=reads.CALLBACK_MODULE_READ, group=group, container='dungeon',
                 foff=offset * 2048, size=size * 2048)
            for group, offset, size in [(0, 3, 3), (1, 12, 2)]
        ]

        def read(family, offset, length):
            self.assertEqual(family, 'dungeon')
            return payload[offset, length]

        with patch.multiple(reads, CALLBACK_MODULE_READERS=resident, FLOOR_BUILD_READER=floor,
                            CALLBACK_MODULE_INDICES=(96, 3), CALLBACK_MODULE_DESCRIPTORS=(128, 16),
                            FLOOR_TRACKS=32):
            descriptors = reads.read_callback_module_descriptors(transfers, read)
            self.assertEqual(len(reads.verify_records(
                self.records, self.program, self.volumes, callback_descriptors=descriptors)), 2)
            with self.assertRaisesRegex(ValueError, 'disagree with the executable'):
                reads.verify_records(self.records[:1], self.program, self.volumes,
                                     callback_descriptors=descriptors)
            packed, lba = descriptors[0]
            descriptors[0] = packed + 4, lba
            with self.assertRaisesRegex(ValueError, 'differs from its load window'):
                reads.verify_records(self.records, self.program, self.volumes, callback_descriptors=descriptors)
            for start, name in [(0, 'callback dispatch'), (64, 'indexed loader'),
                                (256, 'floor module 0'), (512, 'floor module 1')]:
                with self.subTest(reader=name):
                    before = payload[start, 32]
                    payload[start, 32] = b'\x00' + before[1:]
                    with self.assertRaisesRegex(ValueError, name):
                        reads.read_callback_module_descriptors(transfers, read)
                    payload[start, 32] = before
            payload[544, 50] = bytes([0, 0, 0, 0, 4]) * 10
            with self.assertRaisesRegex(ValueError, 'selector lies outside'):
                reads.read_callback_module_descriptors(transfers, read)

    def test_magic_ball_spell_entries_follow_action_and_item_records(self):
        category = self.base + 0x100
        items = self.base + 0x180
        action_slot, action_table = 120, 128
        engine_delta = 0x80020000
        dispatcher, handler = 256, 320
        callback = (engine_delta + handler) & 0xffffff
        self.program[category - self.base + 0x802] = 4
        self.write(category + 12, items)
        for item, flags in enumerate((1, 2, 4), 1):
            self.write(items + 20 * item, flags)
            self.write(items + 20 * item + 4, self.base)
        spans = {
            (action_slot, 4): bytearray(struct.pack('<I', engine_delta + action_table)),
            (action_table, 12): bytearray(struct.pack('<III', callback, callback, callback)),
            (dispatcher, 32): bytearray(b'd' * 32),
            (handler, 32): bytearray(b'h' * 32),
        }

        def read(family, start, length):
            self.assertEqual(family, 'dungeon')
            return spans[start, length]

        def witness(start):
            return (start, 32, sha256(spans[start, 32]).hexdigest())

        with patch.multiple(reads, MAGIC_BALL_CATEGORY=category, MAGIC_BALL_ACTION_SLOT=action_slot,
                            MAGIC_BALL_DISPATCHER=witness(dispatcher), MAGIC_BALL_HANDLER=witness(handler),
                            DUNGEON_ENGINE_DELTA=engine_delta,
                            MAGIC_BALL_SPELL_ENTRIES={1: 'fire', 2: 'water', 3: 'wind'},
                            TRAINED_BALL_ENTRIES={}):
            def check():
                return reads.magic_ball_spell_entries(self.program, read)

            self.assertEqual(check(), {0: 'fire', 4: 'water', 8: 'wind'})
            self.write(items + 40, 6)
            self.assertEqual(check()[4], 'water')
            self.write(items + 40, 0x10)
            with self.assertRaisesRegex(ValueError, 'item 2 differs'):
                check()
            self.write(items + 40, 2)
            self.write(items + 44, 0)
            with self.assertRaisesRegex(ValueError, 'item 2 differs'):
                check()
            self.write(items + 44, self.base)
            spans[action_table, 12][4] ^= 1
            with self.assertRaisesRegex(ValueError, 'item 2 differs'):
                check()
            spans[action_table, 12][4] ^= 1
            spans[dispatcher, 32][0] ^= 1
            with self.assertRaisesRegex(ValueError, 'dispatch_dungeon_category_action differs'):
                check()
            spans[dispatcher, 32][0] ^= 1
            spans[handler, 32][0] ^= 1
            with self.assertRaisesRegex(ValueError, 'use_magic_ball differs'):
                check()
            spans[handler, 32][0] ^= 1
            self.write(category + 12, self.base + 0x16000)
            with self.assertRaisesRegex(ValueError, 'pointer lies outside the executable'):
                check()
            self.write(category + 12, items)

            with patch.object(reads, 'check_ball_training_route') as route, patch.dict(
                    reads.TRAINED_BALL_ENTRIES, {(1, 2): 'trained_water', (2, 4): 'trained_wind'}):
                self.assertEqual(check(), {
                    0: 'fire', 1: 'trained_water', 4: 'water', 5: 'trained_wind', 8: 'wind',
                })
                route.assert_called_once()
                self.write(items + 20, 0x10)
                with self.assertRaisesRegex(ValueError, 'item 1 differs'):
                    check()
                self.write(items + 20, 1)
                with patch.dict(reads.TRAINED_BALL_ENTRIES, {(1, 1): 'duplicate'}):
                    with self.assertRaisesRegex(ValueError, 'duplicates a primary selector'):
                        check()
                with patch.dict(reads.TRAINED_BALL_ENTRIES, {(1, 3): 'multiple elements'}):
                    with self.assertRaisesRegex(ValueError, 'outside the handler branches'):
                        check()
                route.side_effect = ValueError('familiar route differs')
                with self.assertRaisesRegex(ValueError, 'familiar route differs'):
                    check()

            with patch.object(reads, 'check_ball_training_route') as training, patch.object(
                    reads, 'check_equipped_familiar_route') as equipped, patch.multiple(
                        reads, EQUIPPED_FAMILIAR_SPELL_ENTRIES={1: 'support_fire', 2: 'support_water'},
                        EQUIPPED_SPELL_SUBSTITUTIONS={10: 11}):
                ids = bytes((0, 10, 12))
                self.assertEqual(reads.magic_ball_spell_entries(self.program, read, alternate_ids=ids),
                                 {0: 'fire', 4: 'water', 8: 'wind', 11: 'support_fire', 12: 'support_water'})
                training.assert_called_once()
                equipped.assert_called_once()
                with self.assertRaisesRegex(ValueError, 'outside the training range'):
                    reads.magic_ball_spell_entries(self.program, read, alternate_ids=ids[:2])
                with self.assertRaisesRegex(ValueError, 'duplicates a spell bank'):
                    reads.magic_ball_spell_entries(self.program, read, alternate_ids=bytes((0, 10, 8)))

    def test_equipped_familiar_route_requires_the_menu_attack_and_sword(self):
        category = self.base + 0x100
        items = self.base + 0x180
        self.program[category - self.base + 0x802] = 2
        self.write(category + 12, items)
        self.write(items + 24, self.base)
        reader = bytearray(b'x' * 32)
        witness = (64, len(reader), sha256(reader).hexdigest())

        def read(family, offset, size):
            self.assertEqual((family, offset, size), ('dungeon', 64, 32))
            return reader

        with patch.multiple(reads, MAGIC_BALL_CATEGORY=category - (15 - 4) * 20,
                            EQUIPPED_FAMILIAR_READERS={'front tile attack': witness}):
            read_span = reads.executable_reader(self.program)
            reads.check_equipped_familiar_route(read_span, read)
            reader[0] ^= 1
            with self.assertRaisesRegex(ValueError, 'front tile attack differs'):
                reads.check_equipped_familiar_route(read_span, read)
            reader[0] ^= 1
            self.write(items + 24, 0)
            with self.assertRaisesRegex(ValueError, 'sword catalog lacks'):
                reads.check_equipped_familiar_route(read_span, read)

    def test_ball_training_route_checks_readers_and_seed_selection(self):
        engine_delta = 0x80020000
        handlers = {
            'apply_genus_change_item': (0x160, b'seed'.ljust(32, b's')),
            'use_item_to_increase_ball_charges': (0x180, b'charge'.ljust(32, b'c')),
        }

        def witness(start, payload):
            return start, len(payload), sha256(payload).hexdigest()

        bank, stream, selector = 0x1a0, 0x1c0, 0x1e0
        bank_data = bytearray(b'b' * 32)
        stream_data = bytearray(b'm' * 32)
        reads_by_span = {(offset, len(data)): bytearray(data) for offset, data in handlers.values()}
        reads_by_span.update({(bank, 32): bank_data, (stream, 32): stream_data,
                              (selector, 2): bytearray(struct.pack('<H', 1 << 6))})
        seed_actions = bytearray(28)
        charger_actions = bytearray(12)
        for item in (5, 6, 7):
            struct.pack_into('<I', seed_actions, (item - 1) * 4, (engine_delta + 0x160) & 0xffffff)
        struct.pack_into('<I', charger_actions, 8, (engine_delta + 0x180) & 0xffffff)
        seed_items, charger_items = bytearray(160), bytearray(80)
        for item in (5, 6, 7):
            struct.pack_into('<I', seed_items, item * 20 + 4, self.base)
        struct.pack_into('<I', charger_items, 3 * 20 + 4, self.base)
        tables = {
            reads.MAGIC_BALL_CATEGORY - 20: (seed_items, seed_actions),
            reads.MAGIC_BALL_CATEGORY + 6 * 20: (charger_items, charger_actions),
        }

        def read(family, start, size):
            self.assertEqual(family, 'dungeon')
            return reads_by_span[start, size]

        with patch.multiple(reads, TRAINED_BALL_READERS={name: witness(*value) for name, value in handlers.items()},
                            KEWNE_FAMILIAR_BANK=witness(bank, bank_data), KEWNE_SEED_SELECTOR=selector,
                            FAMILIAR_COMMAND_STREAMS=(witness(stream, stream_data),),
                            DUNGEON_ENGINE_DELTA=engine_delta), patch.object(
                                reads, 'dungeon_item_tables', side_effect=lambda _, __, category, ___: tables[category]):
            def check():
                reads.check_ball_training_route(None, read)

            check()
            for data, error in [
                    (reads_by_span[0x160, 32], 'apply_genus_change_item differs'),
                    (bank_data, 'Kewne fixed familiar bank differs'),
                    (stream_data, 'familiar command menu stream differs'),
                    (reads_by_span[selector, 2], 'selector does not accept')]:
                with self.subTest(error=error):
                    data[0] ^= 0x40
                    with self.assertRaisesRegex(ValueError, error):
                        check()
                    data[0] ^= 0x40
            seed_actions[16] ^= 1
            with self.assertRaisesRegex(ValueError, 'item 5 differs'):
                check()
            seed_actions[16] ^= 1
            charger_actions[8] ^= 1
            with self.assertRaisesRegex(ValueError, 'item 3 differs'):
                check()

    def test_spell_module_reads_require_selectors_and_registered_targets(self):
        first_lba = 100
        first_sector = 6
        primary_bank = 1
        alternate_bank = 4
        ball_bank = 3
        sectors = reads.SPELL_MODULE_SECTORS
        size = sectors * 2048
        base = reads.SPELL_MODULE_BASE
        spans = {
            (0, 32): bytearray(b'r' * 32),
            (64, 8): bytearray([0, 2, 0, alternate_bank, 0, 0, 0, 0]),
        }
        packer = (0, 32, sha256(self.program[:32]).hexdigest())
        witness = (0, 32, sha256(spans[0, 32]).hexdigest())
        records, registry, expected = [], {}, []
        kind = dict(kind='overlay', container='dungeon', exists=True, c_path='src/example.c')
        for bank, word, word_size in ((primary_bank, 'primary_word', 8), (ball_bank, None, 0),
                                       (alternate_bank, reads.SPELL_MODULE_ENTRY_WORD, 4)):
            start = (first_sector + bank * sectors) * 2048
            payload = bytearray(size)
            address = base + 32
            struct.pack_into('<I', payload, 0, address)
            spans[start, size] = payload
            records.append(dict(category=reads.SPELL_MODULE_READ, group=bank, container='dungeon',
                                foff=start, size=size))
            expected.append([start, start + size])
            if word is not None:
                registry[word] = dict(kind, row_kind='data', data_kind='entry', foff=start, size=word_size,
                                      owner=f'entry{bank}', true_name=f'D_{base:08X}', ownership_status='evidenced')
            registry[f'entry{bank}'] = dict(kind, row_kind='function', foff=start + 32, size=48,
                                           true_name=f'func_{address:08X}')

        def read(family, offset, length):
            self.assertEqual(family, 'dungeon')
            return spans[offset, length]

        ball_word = 'ball_word'
        ball_owner = f'entry{ball_bank}'
        ball_gate = 'config/overlays/example.yaml'
        registry[ball_owner]['gate_config'] = ball_gate
        registry[ball_word] = dict(kind, row_kind='data', data_kind='entry', foff=records[1]['foff'], size=4,
                                   owner=ball_owner, true_name=f'D_{base:08X}', ownership_status='evidenced',
                                   gate_config=ball_gate)

        with patch.multiple(reads, SPELL_MODULE_FIRST_LBA=first_lba + first_sector,
                            MAGIC_BALL_SPELL_ENTRY_WORDS={ball_owner: ball_word},
                            PRIMARY_SPELL_MODULE_ENTRIES={primary_bank + 1: 'primary_word'},
                            SPELL_RESOURCE_IDS=(64, 8), SPELL_MODULE_READERS={'spell loader': witness},
                            RESOURCE_DESCRIPTOR_PACKER=packer), patch.object(
                                reads, 'magic_ball_spell_entries', return_value={ball_bank: f'entry{ball_bank}'}):
            def check(rows=records, volume_size=80 * 2048):
                return reads.check_spell_module_reads(rows, self.program, (first_lba, volume_size), registry, read)

            self.assertEqual(check(), expected)
            self.assertEqual(check(records[::-1]), expected)
            for bad_records in (records[1:], [*records, records[0]],
                                [{**records[0], 'foff': records[0]['foff'] + 2048}, *records[1:]]):
                with self.subTest(records=bad_records), self.assertRaisesRegex(
                        ValueError, 'differs from the resource selector'):
                    check(bad_records)
            with self.assertRaisesRegex(ValueError, 'differs from the resource selector'):
                check(volume_size=60 * 2048)
            for changed_bank in (alternate_bank + 1, primary_bank, ball_bank):
                spans[64, 8][reads.SPELL_MODULE_SELECTOR] = changed_bank
                with self.assertRaisesRegex(ValueError, 'differs from the resource selector'):
                    check()
            spans[64, 8][reads.SPELL_MODULE_SELECTOR] = alternate_bank
            spans[0, 32][0] ^= 1
            with self.assertRaisesRegex(ValueError, 'spell loader differs from the disc witness'):
                check()
            spans[0, 32][0] ^= 1
            primary_payload = spans[records[0]['foff'], size]
            struct.pack_into('<I', primary_payload, 0, base + 36)
            with self.assertRaisesRegex(ValueError, 'differs from its registered body'):
                check()
            struct.pack_into('<I', primary_payload, 0, base + 32)
            for field, value in [('owner', 'unresolved'), ('ownership_status', 'owner-unresolved'), ('size', 36)]:
                with self.subTest(field=field), patch.dict(registry['primary_word'], {field: value}):
                    with self.assertRaisesRegex(ValueError, 'differs from its registered body'):
                        check()
            for field, value in [
                    ('owner', f'entry{primary_bank}'), ('ownership_status', 'owner-unresolved'),
                    ('row_kind', 'function'), ('data_kind', 'entry_pointer'),
                    ('size', 8), ('foff', records[1]['foff'] + 4), ('true_name', 'other_entry_word'),
                    ('gate_config', None), ('gate_config', 'config/overlays/other.yaml')]:
                with self.subTest(field=field), patch.dict(registry[ball_word], {field: value}):
                    with self.assertRaisesRegex(ValueError, f'entry word in bank {ball_bank} differs'):
                        check()
            with patch.dict(registry, {ball_word: {}}):
                with self.assertRaisesRegex(ValueError, f'entry word in bank {ball_bank} differs'):
                    check()
            with patch.dict(registry[ball_owner], {'gate_config': None}):
                with self.assertRaisesRegex(ValueError, f'entry word in bank {ball_bank} differs'):
                    check()
            with patch.dict(registry[f'entry{ball_bank}'], {'size': size}):
                with self.assertRaisesRegex(ValueError, f'entry in bank {ball_bank} differs'):
                    check()

            # A spell of one file has no row for its word: the entry routine is named instead.
            owner = f'entry{primary_bank}'
            start = records[0]['foff']
            differs = f'entry in bank {primary_bank} differs from its registered body'
            with patch.dict(reads.PRIMARY_SPELL_MODULE_ENTRIES, {primary_bank + 1: owner}):
                self.assertEqual(check(), expected)
                for field, value in [('foff', start), ('true_name', 'other'), ('size', size), ('exists', False)]:
                    with self.subTest(joined=field), patch.dict(registry[owner], {field: value}):
                        with self.assertRaisesRegex(ValueError, differs):
                            check()
                # A row that starts at the bank is accepted only for a routine right after the word.
                whole = dict(foff=start, true_name=f'func_{base:08X}', size=64)
                with patch.dict(registry[owner], whole):
                    with self.assertRaisesRegex(ValueError, differs):
                        check()
                    struct.pack_into('<I', primary_payload, 0, base + 4)
                    self.assertEqual(check(), expected)
                    for field, value in [('size', 4), ('foff', start + 4), ('true_name', f'func_{base + 4:08X}')]:
                        with self.subTest(whole=field), patch.dict(registry[owner], {field: value}):
                            with self.assertRaisesRegex(ValueError, differs):
                                check()
            with patch.dict(reads.PRIMARY_SPELL_MODULE_ENTRIES, {primary_bank + 1: 'absent'}):
                with self.assertRaisesRegex(ValueError, differs):
                    check()
            struct.pack_into('<I', primary_payload, 0, base + 32)


    def test_dispatch_file_list_follows_the_shared_record_and_checks_image_commands(self):
        base = 0x8006C000
        image = bytearray(0x2000)
        reader = bytes(range(32))
        records = reads.TOWN_DISPATCH_RECORDS
        record, files, first, second = base + 0x1800, base + 0x1820, base + 0x1840, base + 0x1848

        def put(address, *words):
            struct.pack_into('<%dI' % len(words), image, address - base, *words)

        put(base + 0x100, *struct.unpack('<8I', reader))
        for entry in reads.DISPATCH_FILE_LIST_ENTRIES:
            put(records + 12 * entry + 4, record)
        put(record + 12, files)
        put(files, first, second, 0)
        put(first, 2 << 23, 102)
        put(second, 1 << 23, 104)
        executable = b'PS-X EXE' + bytes(16) + struct.pack('<II', base, len(image)) + bytes(0x7E0) + bytes(image)
        payload = bytearray(4096)
        struct.pack_into('<HHIhhhh', payload, 0, 5, 16, 0x40, 96, 8, 16, 32)
        struct.pack_into('<HHIhhhh', payload, 16, 2, 16, 0x440, 0x7040, 2, 0, 0)
        small = bytearray(2048)
        struct.pack_into('<HHIhhhh', small, 0, 2, 16, 0x30, 0x7080, 1, 0, 0)
        disc = {('main', 4096): bytes(payload), ('main', 8192): bytes(small)}
        volumes = {'main': (100, 16 * 2048), 'town': (200, 4 * 2048)}

        def read_slice(family, start, size):
            return disc[family, start][:size]

        readers = {'reader': (base + 0x100, 32, sha256(reader).hexdigest())}
        transfers = reads.dispatch_file_list_transfers
        with patch.object(reads, 'DISPATCH_FILE_READERS', readers):
            self.assertEqual(transfers(executable, volumes, read_slice), {'main': [[4096, 8192], [8192, 10240]]})
            relocation = bytearray(payload)
            struct.pack_into('<HH', relocation, 16, 9, 16)
            disc['main', 4096] = bytes(relocation)
            with self.assertRaisesRegex(ValueError, 'invalid Dungeon graphics command'):
                transfers(executable, volumes, read_slice)
            struct.pack_into('<HHIhhhh', payload, 0, 5, 16, 0x40, 96, 8, 64, 64)
            disc['main', 4096] = bytes(payload)
            with self.assertRaisesRegex(ValueError, 'raw image lies outside its transfer'):
                transfers(executable, volumes, read_slice)
        with patch.object(reads, 'DISPATCH_FILE_READERS', {'reader': (base + 0x100, 32, '0' * 64)}):
            with self.assertRaisesRegex(ValueError, 'differs from the disc witness'):
                transfers(executable, volumes, read_slice)
        changed = bytearray(executable)
        struct.pack_into('<I', changed, 0x800 + first - base, (2 << 23) | 0x1000)
        with patch.object(reads, 'DISPATCH_FILE_READERS', readers):
            with self.assertRaisesRegex(ValueError, 'does not go to the scratch buffer'):
                transfers(bytes(changed), volumes, read_slice)
            struct.pack_into('<I', changed, 0x800 + records + 12 * 3 + 4 - base, files)
            with self.assertRaisesRegex(ValueError, 'no longer share one file list record'):
                transfers(bytes(changed), volumes, read_slice)

if __name__ == '__main__':
    unittest.main()
