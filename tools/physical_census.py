#!/usr/bin/env python3
"""Count disjoint physical byte ownership from the ledgers and matching disc files.

A short map entry's digest authenticates its sixteen-byte extraction window.
A boundary change inside that window can pass the digest check. The summary
comparison catches changes to the resulting class totals.
"""
from __future__ import annotations

import argparse
import bisect
from collections import Counter, defaultdict
from functools import partial
import hashlib
import json
import os
from pathlib import Path
import random
import re
import struct
import sys
import textwrap

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / "tools")]
from tools import coverage as C
from tools import code_without_c, decoded_images, diagnostic_code, library_signatures, scene_read_spans, sprite_read_spans
from tools.build import name_inputs
from tools.build.retail_spans import hash_extent
from tools.byte_map import RETAIL, load_maps
from tools.decoded.lz import decode, encode
from tools.retail_text_imports import check as check_text_imports
from tools.monster_bank_loads import intervals as monster_bank_intervals, normal_geometry

MAP_SECTION = re.compile(r'^(\.\S+)\s+0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)'
                         r'(?:\s+load address 0x([0-9a-fA-F]+))?\s*$')
MAP_INPUT = re.compile(r'^\s+(?:(\.\S+)\s+)?0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)'
                       r'\s+(build/\S+\.o)\s*$')
UNTYPED_HOLE = 'untyped_data_hole'
HOLE_MANIFEST = Path('config/physical_census/untyped_holes.json')
COMPRESSED_CODE = 'compressed_code_stream'
OLDER_MENU = 'older_menu_stream'
OLDER_MENU_MANIFEST = Path('config/physical_census/older_menu_streams.json')
REPEATED_EXTENTS_MANIFEST = Path('config/physical_census/repeated_extents.json')
SLUS_TRAILER = 'slus_executable_trailer'
ZERO_FILL = 'zero_fill'
GENERATED_FILL = 'generated_fill'
COMPRESSED_STREAM = 'compressed_stream'
IMAGE_LIST = 'image_command_list'
IMAGE_SOURCE = 'image_list_source'
IMAGE_RELOCATION_OFFSETS = 'image_list_relocation_offsets'
IMAGE_SPRITES = 'image_list_sprite_frames'
STATUS_PORTRAITS = 'status_portrait_payload'
DISPLACED_SPRITE = 'displaced_sprite_bundle'
FAMILIAR_SPELL = 'familiar_spell_module_read'
STATE_IMAGE = 'game_state_image'
PALETTE_LIST = 'palette_upload_list'
REPRODUCED_STREAM = 'reproduced_compressed_stream'
RELINKED_SCRIPT = 'relinked_scene_script'
SYMBOL_TABLE = 'draft_symbol_table'
TOWN_STATE_TEMPLATE = 'town_state_template'
OBJECT_CACHE = 'object_set_cache_payload'
HUT_SCENE = 'town_hut_scene_read'
HOME_SIDE = 'home_side_room_read'
ROOM_SCRIPT = 'room_script_map_change'
EXIT_HOME = 'exit_home_cache_read'
POLYGON_DEBUG = 'polygon_type_records'
RELATIVE_SECTOR = 'relative_script_sector'
INDEXED_DRAFT = 'indexed_script_draft'
MOVED_DRAFT = 'moved_script_section'
DRAFT_DISPATCH = 'draft_handler_table'
PACKED_GRAPHICS = 'matched_palette_pack'
SECTOR_COPY = 'copy_of_checked_sector'
SEPIA_PAGE = 'paired_page_palette'
SIBLING_BANK = 'monster_factory_slot_read'
ALT_FACTORY = 'relinked_factory_data'
TREE_PAGE = 'reconstructed_tree_stream'
SAME_OFFSET_COPY = 'same_offset_copy'
EFFECT_PARTS = 'linked_spell_sprites'
IMAGE_PADDING = 'image_page_alignment'
CARD_HEADER = 'card_header_template'
CARD_CURSOR = 'paired_card_cursors'
COLOUR_RAMP = 'ordered_palette_ramp'
CARD_FILES = 'card_file_parameters'
CARD_LAYOUT = 'card_dialog_layout'
CARD_LABELS = 'card_slot_labels'
CARD_ORDER = 'card_panel_indices'
CARD_PACKET = 'card_background_packets'
CARD_ENTRY = 'linked_card_entry'
EMPTY_FLOOR = 'empty_floor_spawn_record'
SINGLE_PAGE = 'single_image_directory'
LINKED_DISPATCH = 'relinked_dispatch_words'
SEQUENCE_END = 'sequence_alignment'
ABILITY_END = 'ability_label_ending'
SCENARIO_DRAFT = 'numbered_draft_scenarios'
DRAFT_MENUS = 'draft_menu_pair'
FLAG_SCENES = 'paired_flag_scenes'
JUMP_ROOM = 'six_jump_scene'
ASM_PREFIX = 'assembly_source_prefix'
EIGHT_JUMP = 'eight_jump_scene'
DEVKIT_PATHS = 'indexed_scene_files'
SCENE_VARIANTS = 'paired_scene_rows'
SCENE_PAGE = 'numbered_scene_programs'
SCENE_LOCAL = 'devkit_local_programs'
FIXED_SCENES = 'paired_fixed_scenes'
SCENE_DIAGNOSTICS = 'scene_reporter_copy'
EMPTY_CHOICE = 'stored_choice_program'
EARLY_PAGE = 'early_scene_pages'
EARLY_CALLS = 'early_scene_helpers'
DRAFT_MESSAGES = 'bounded_draft_messages'
MENU_PARTS = 'draft_menu_fragments'
AFTER_TABLE = 'post_table_programs'
DETACHED_MESSAGES = 'unindexed_draft_messages'
DRAFT_DIRECTORY = 'draft_jump_directory'
ROW_REMAINDERS = 'directory_remainders'
PAIRED_HOME = 'paired_home_layout'
DEVKIT_SCENE_FIELDS = 'devkit_scene_fields'
DEVKIT_SCENE_ROW_SIZE = 20
DEVKIT_SCENE_ROW_END = 0x80
DEVKIT_SCENE_READERS = {
    'dev_report_kind_mode_sno_alt': (144, '93cfff5543bc731933415088ed7afe7297cf6ef0d804c839b0c8080a4d73ae9d'),
    'mark_devkit_list_busy_and_remap_callbacks': (236, 'e200dd978f867976c2f5cbbb18282c578fa8a8b24ed91e04d1c116e665aa08ac'),
    'bind_setup_scene_rows_and_remap_ids': (236, '68d109d4513462ec2fe9d0fcf609e08af8114a7881bd691002a896f14115676b'),
    'load_fixed_record_list': (236, 'bcc7474bd0f4f959da93a5ed2892ef05242204350b2b5c5371b57929d894abd6'),
    'invoke_indexed_runtime_operation': (80, '156616e5687f5babac5d938130e92922ca3f6171cb6903f2c23756eb1396ab01'),
    'select_flag_row_and_load_scene_data': (148, '33e1920b7c157debc22b91b374fd40e12f9a1a6e52b9c545f2166224befbe55b'),
    'load_scene_data_block': (304, '572c5b191332c52c278f00d33fe50967f6cae7d856878b3d2130044c6ec8b8b1'),
    'redraw_devkit_list_and_rekey_rows': (236, 'c6fa5600e0bc3347ad180ef175c9b3ef52c1f5c42c27ee6f79dff778f2198b26'),
}
NAME_RECORD_ID = 'name_record_id'
NAME_RECORD_STRIDE = 36
NAME_RECORD_ID_WORD = struct.Struct('<I')
# The shuffled control preserves nearby values and the candidate field positions.
NAME_RECORD_MIN_FIELDS = 6
NAME_RECORD_CONTROL_BLOCK = 4096
NAME_RECORD_CONTROL_TRIALS = 512
NAME_SLICE_FORMATS = {'census data slice: format:ascii', 'census data slice: format:sjis'}
STREAM_MANIFEST = Path('config/physical_census/compressed_streams.json')
FILL_MANIFEST = Path('config/physical_census/generated_fill.json')
# The fill generator is a linear congruential generator, state = state * 22695477 + 1 modulo 2**32, whose
# output byte is bits 16 to 23 of the new state. Those bits depend only on the low 24 bits of the state,
# so the census works modulo 2**24. The census never stores a state: it recovers each stream's state
# from the first sixteen bytes of the stream's first run and regenerates every byte of every run.
FILL_MULTIPLIER, FILL_INCREMENT, FILL_MASK = 22695477, 1, (1 << 24) - 1
COPY_OF_CONTENT = 'copy_of_checked_content'
COPY_OF_EXTENT = 'copy_of_checked_extent'
REPEATED_BLOCK = 'repeated_block_copy'
COPY_CLASSES = (COPY_OF_CONTENT, COPY_OF_EXTENT, REPEATED_BLOCK)
COPY_MANIFEST = Path('config/physical_census/copies.json')
MIN_EXTENT = 16
COPY_WINDOW = 32
# A recognized layout can help locate a reference without establishing
# ownership of the layout itself. These observations stay in unclassed.
STRUCTURE_ONLY = (
    COLOUR_RAMP, SCENARIO_DRAFT, DRAFT_MENUS, FLAG_SCENES, JUMP_ROOM, ASM_PREFIX,
    EMPTY_CHOICE, EARLY_CALLS, DRAFT_DISPATCH, DRAFT_MESSAGES, MENU_PARTS,
    AFTER_TABLE, DETACHED_MESSAGES, DRAFT_DIRECTORY, DISPLACED_SPRITE, REPRODUCED_STREAM, TREE_PAGE,
)
# Entire net reads with opaque payloads. Mixed records supply individual
# ranges at the reader. The Town portions of STATE_IMAGE use field checks.
OPAQUE_READS = {
    'dungeon': (STATUS_PORTRAITS, FAMILIAR_SPELL, STATE_IMAGE, SIBLING_BANK),
    'town': (PALETTE_LIST, OBJECT_CACHE, HUT_SCENE, HOME_SIDE, ROOM_SCRIPT, EXIT_HOME),
}
PAIRED_CLASSES = (
    RELINKED_SCRIPT, MOVED_DRAFT, PAIRED_HOME, INDEXED_DRAFT, RELATIVE_SECTOR, EIGHT_JUMP,
    SCENE_PAGE, SCENE_LOCAL, SCENE_VARIANTS, FIXED_SCENES, EARLY_PAGE,
)
RECORD_CLASSES = (
    IMAGE_SPRITES, STATUS_PORTRAITS, FAMILIAR_SPELL,
    STATE_IMAGE, PALETTE_LIST, RELINKED_SCRIPT, SYMBOL_TABLE,
    TOWN_STATE_TEMPLATE, OBJECT_CACHE, HUT_SCENE, PAIRED_HOME, HOME_SIDE,
    ROOM_SCRIPT, EXIT_HOME, POLYGON_DEBUG, RELATIVE_SECTOR, INDEXED_DRAFT,
    MOVED_DRAFT, PACKED_GRAPHICS, SECTOR_COPY, SEPIA_PAGE, SIBLING_BANK,
    ALT_FACTORY, SAME_OFFSET_COPY, EFFECT_PARTS, IMAGE_PADDING,
    CARD_HEADER, CARD_CURSOR, CARD_FILES, CARD_LAYOUT, CARD_LABELS, CARD_ORDER,
    CARD_PACKET, CARD_ENTRY, EMPTY_FLOOR, SINGLE_PAGE, LINKED_DISPATCH,
    SEQUENCE_END, ABILITY_END, EIGHT_JUMP, DEVKIT_PATHS, SCENE_VARIANTS,
    SCENE_PAGE, SCENE_LOCAL, FIXED_SCENES, SCENE_DIAGNOSTICS, EARLY_PAGE,
    ROW_REMAINDERS,
)
CLASSES = (*sorted(C.RETAIL_RESIDUE_CATEGORIES), 'c_text', 'c_data', 'proven_c_copy',
           'sdk_asm', 'hand_asm', 'linked_asset', COMPRESSED_CODE, OLDER_MENU,
           'verified_asset', 'verified_zero_padding', SLUS_TRAILER,
           'monster_bank_transfer', scene_read_spans.SCENE, scene_read_spans.MOVIE,
           sprite_read_spans.CLASS, scene_read_spans.INDEXED_SPRITES, sprite_read_spans.TOWN_CLASS,
           *scene_read_spans.AUDIO_CATEGORIES, scene_read_spans.TOWN_TEXTURES,
           scene_read_spans.TOWN_CHARACTERS, *scene_read_spans.FLOOR_CATEGORIES,
           scene_read_spans.TOWN_CHUNKS, scene_read_spans.TOWN_SETUP,
           scene_read_spans.TOWN_DEFAULT_SCENE, scene_read_spans.FLOOR_SPAWNS,
           scene_read_spans.FLOOR_MODULE_READ, UNTYPED_HOLE,
           # These sector envelopes include separately reviewed holes.
           scene_read_spans.TOWN_RUNTIME_RESOURCES, scene_read_spans.CALLBACK_MODULE_READ,
           scene_read_spans.SPELL_MODULE_READ, scene_read_spans.DUNGEON_STARTUP_READ,
           scene_read_spans.FLOOR_PACKAGE_READ, scene_read_spans.TOWN_CATALOG_MODULE,
           scene_read_spans.TOWN_CATALOG_TEXTURE, scene_read_spans.TOWN_DOOR_SCENE,
           scene_read_spans.TOWN_TRANSITION_SCENE, scene_read_spans.TOWN_MINIGAME_MODULE,
           scene_read_spans.TOWN_SCRIPT_SCENE, scene_read_spans.TOWN_SCRIPT_CACHE,
           scene_read_spans.TOWN_BUILDINGS, scene_read_spans.TOWN_MAP_FILES,
           scene_read_spans.TOWN_HOME_CACHE, scene_read_spans.TOWN_STAGED_CACHE,
           scene_read_spans.TRANSITION, scene_read_spans.DISPATCH_FILE_LIST,
           # Rule and copy classes come last: they take only bytes no other class owns.
           ZERO_FILL, GENERATED_FILL, IMAGE_LIST, COMPRESSED_STREAM, IMAGE_SOURCE, IMAGE_RELOCATION_OFFSETS,
           *COPY_CLASSES, DEVKIT_SCENE_FIELDS, NAME_RECORD_ID, *RECORD_CLASSES)
# These classes are checked by the census itself against the disc and, where
# applicable, the matching linker map, loader witness or import declaration.
CHECKED_CLASSES = ({'linked_asset', 'verified_asset', 'verified_zero_padding', SLUS_TRAILER,
                    'monster_bank_transfer', 'imported_retail_text', diagnostic_code.CLASS,
                    sprite_read_spans.CLASS, sprite_read_spans.TOWN_CLASS, UNTYPED_HOLE,
                    COMPRESSED_CODE, OLDER_MENU, ZERO_FILL, GENERATED_FILL, IMAGE_LIST, COMPRESSED_STREAM, IMAGE_SOURCE,
                    scene_read_spans.DISPATCH_FILE_LIST, IMAGE_RELOCATION_OFFSETS, DEVKIT_SCENE_FIELDS,
                    *COPY_CLASSES, NAME_RECORD_ID, *RECORD_CLASSES}
                   | scene_read_spans.CATEGORIES)
# Bytes equal to a range of these classes equal bytes whose content the census checks. Bytes equal to a range of
# the other checked classes equal bytes whose extent (a transfer, a hole) is checked but not their content.
CONTENT_CLASSES = {'c_text', 'c_data', 'linked_asset', 'verified_asset', 'verified_zero_padding', SLUS_TRAILER,
                   'imported_retail_text', diagnostic_code.CLASS, COMPRESSED_CODE, OLDER_MENU, ZERO_FILL,
                   GENERATED_FILL, COMPRESSED_STREAM}
SUMMARY = Path('docs/evidence/physical_coverage.tsv')
SCAN_NOTES = (
    ('physical_census',
     'The partition checks ownership records and byte identity. Execution needs separate loader and caller evidence.'),
    ('return_scan',
     'The closing survey searched unclassed bytes at all four alignments. Its two return hits were unaligned inside compressed data. '
     'Code without a recognizable return can escape it.'),
    ('marker_scan',
     'The survey tested aligned function markers. Validity depends on the decoder, and short valid runs also occur in tables.'),
    ('run_scan',
     'The survey used markers and calls to identify valid runs. An interior fragment without those signals can escape it.'),
    ('call_scan',
     'The survey checked direct targets against registered entries. Unregistered entries and computed targets remain unresolved.'),
    ('class_scan',
     'The survey covered C data and the other scannable classes separately from unclassed bytes. '
     'The 848 asset-overlap bytes were C data. Checked bank transfers cover some of those extents. '
     'The 60 largely unclassed bank slots were included in the unclassed sweep.'),
    ('ledger_estimates',
     'The closing review compared active estimates with C and classed ranges. The row coverage report '
     'applies exclusions before library code, which can produce different totals.'),
    ('compressed_streams',
     'A separate survey tried the known format at program-file offsets and searched nested outputs. '
     'It skipped starts with sixteen leading zero bytes and found four known code streams. '
     'Other formats, streams crossing file boundaries or assembled from separate pieces, '
     'and decoded code without signatures can escape it.'),
    ('video_readback',
     'The surveyed upload routes cover enumerated inputs. Later dungeon floors, save-restored familiars '
     'and GPU drawing into the read-back area remain outside the survey.'),
    ('untyped_holes',
     'Hole boundaries and windows are checked here. Hole contents and short asset remainders were assessed by shape and neighbours.'),
    ('zero_fill',
     'Zero fill is checked by rule: a leftover map entry whose bytes are all zero. Runs of one value inside '
     'other data are not counted.'),
    ('generated_fill',
     'A linear congruential generator reproduces these bytes byte for byte from a state the census recovers '
     'from each stream\'s first sixteen bytes. It does not show who wrote them or that any code reads them.'),
    ('image_command_list',
     'Each image command list at a sector start is parsed again and names at least one image that decodes as a '
     'complete stream of the size its command gives, or names only raw images and palette rows whose rectangles and '
     'extents are within bounds, at least one raw image. It shows the shape the image loader reads, not that code '
     'reads that sector.'),
    ('image_list_source',
     'The raw images and palette rows that a kept image command list names, with the extent its command gives '
     '(width times height halfwords, or 32 bytes per palette row). Sources for commands 2 and 6 count only when '
     'width bit 0 is clear. When it is set, 7 modifies all but the first color and 8 skips the first color of each row. '
     'The check establishes each source extent. '
     'Nine Dungeon lists have a compiled reader (image_list_sprite_frames). Caller evidence for the other '
     'sectors remains open.'),
    (IMAGE_RELOCATION_OFFSETS,
     'The command 9 table ends at the start of the first of two checked image streams. Its relative offset '
     'fields name aligned payload positions or the start of the current group of table records. '
     'The class checks those fields and their three group boundaries.'),
    ('compressed_stream',
     'Each listed stream decodes with the tree\'s decoder, consumes exactly its extent, expands and matches a '
     'digest of its output. --write-streams takes the starts that image command lists name, then tries every offset '
     'as a start; a scanned start can take in bytes before the real start. A stream that no list names is kept from '
     '128 bytes, above the longest parse the scan accepts inside bytes with C (NOTE stream_floor). Readers are not '
     'traced.'),
    ('copies',
     'Each copy record names a target, a source range and a digest; the census compares every byte. What is checked '
     'is equality: the two checked-source classes are equal to a checked range elsewhere on the disc (its content, '
     'or its transfer or bounds, checked), which may lie before or after the target; the class says that the bytes '
     'are equal, not which was written first. A repeated block is equal to an unclassed range earlier in the '
     'census order: that range (the first instance) stays unclassed and unexplained.'),
    ('name_record_id',
     'Each four-byte Town field immediately precedes a verified name slice. A qualifying run has consecutive '
     'little-endian IDs in at least six records spaced 36 bytes apart. The census reads the initial ID from '
     'the disc and checks the increments. Only the ID fields are classed by this rule.'),
    (DEVKIT_SCENE_FIELDS,
     'The Town devkit scene reader selects a row list from a pointer table or uses its override list. '
     'A redraw reader walks a separate list directly. The census checks the readers and walks the 20-byte '
     'rows to their terminators. The class covers the populated table pointers, row tags and row index fields.'),
    ('decoded_menu',
     'The physical census verifies the consumed compressed inputs. The decoded-image check '
     'reports executable imports and verifies C separately in decoded image coordinates. '
     'Older menu streams are counted separately from the live cache.'),
)


def slus_spans(map_text, retail, zero_padding=()):
    """Return the map classes and imported inputs within the executable file."""
    if not retail.startswith(b'PS-X EXE') or len(retail) < 0x800:
        raise ValueError('invalid SLUS executable header')
    base, size = struct.unpack_from('<II', retail, 0x18)
    if not 0 < size <= len(retail) - 0x800:
        raise ValueError('SLUS header load size differs')
    if struct.unpack_from('<I', retail, 0x24)[0]:
        raise ValueError('SLUS header declares a separate data load')
    load_end = 0x800 + size
    marker = 'Linker script and memory map\n'
    if marker not in map_text:
        raise ValueError('SLUS input is missing the emitted link map')
    totals = defaultdict(list)
    allocations = []
    assets = []
    output = section = None
    seen = set()
    for line in map_text.split(marker, 1)[1].splitlines():
        if line.startswith('.'):
            output = line.split()[0]
            if output == '._800':
                layout = MAP_SECTION.fullmatch(line)
                if not layout or tuple(int(item, 16) for item in layout.groups()[1:]) != (base, len(retail)-0x800, 0x800):
                    raise ValueError('SLUS map load bounds differ from the disc')
                if output in seen:
                    raise ValueError('more than one SLUS load section')
                seen.add(output)
        if output != '._800':
            continue
        match = MAP_INPUT.fullmatch(line)
        if not match:
            section = line.strip() if re.fullmatch(r'\s+\.\S+\s*', line) else None
            continue
        kind, address, length, path = match.groups()
        kind = kind or section
        section = None
        address, length = int(address, 16), int(length, 16)
        if not length:
            continue
        offset = address - base + 0x800
        end = offset + length
        if not kind or not 0x800 <= offset < end <= len(retail):
            raise ValueError('SLUS map input has missing section or exceeds the executable')
        allocations.append([offset, end])
        asset = path.startswith(('build/assets/', 'build/module_assets/'))
        if asset:
            assets.append([offset, end])
        if end > load_end:
            if not asset:
                raise ValueError('SLUS trailer overlaps a non-asset linker input')
            totals[SLUS_TRAILER].append([max(offset, load_end), end])
            if offset < load_end:
                totals['linked_asset'].extend(C.subtract([[offset, load_end]], zero_padding))
            continue
        if path.startswith('build/src/'):
            label = 'c_text' if kind == '.text' or kind.startswith('.text.') else 'c_data'
        elif path.startswith(('build/asm/psyq/', 'build/asm/data/psyq/')):
            label = 'sdk_asm'
        elif path.startswith('build/asm/'):
            label = 'hand_asm'
        elif asset:
            label = 'linked_asset'
        else:
            raise ValueError(f'unknown SLUS map input {path}')
        totals[label].append([offset, end])
    if not totals['c_text'] or C.size(allocations) != sum(b - a for a, b in allocations):
        raise ValueError('SLUS map input allocations overlap or C text is absent')
    return totals, assets


def leaves(images, image):
    for entry in images[image]['entries']:
        if entry.get('kind') == 'image':
            yield from leaves(images, entry['ref'])
        else:
            yield entry


def untyped_hole_spans(container, records, map_entries, retail):
    """Bind reviewed holes to exact unresolved physical-map entries and disc windows."""
    unresolved = {(entry['foff'], entry['size']) for entry in map_entries
                  if entry.get('kind') == 'unresolved'}
    spans = []
    for row in records:
        start, size = row['foff'], row['size']
        if (type(start) is not int or type(size) is not int
                or not 0 <= start < start + size <= len(retail)
                or (start, size) not in unresolved):
            raise ValueError(f'{container}: untyped hole must name a distinct unresolved map extent')
        unresolved.remove((start, size))
        witness = row['retail_window']
        window, length = witness['offset'], witness['length']
        if (window, length) != hash_extent(start, size) or window + length > len(retail):
            raise ValueError(f'{container} +0x{start:X}: invalid untyped hole window')
        if hashlib.sha256(retail[window:window + length]).hexdigest() != witness['sha256']:
            raise ValueError(f'{container} +0x{start:X}: untyped hole window SHA-256 differs')
        spans.append([start, start + size])
    return spans


def compressed_code_spans(root, disc_root, regions, containers):
    """Join live stream extents to the decoded registry and reproduce their output."""
    C.decoded_stream_coverage(root, regions, containers)
    for image in decoded_images.manifests(root):
        if image['proof_mode'] == 'recompress':
            decoded, _ = decoded_images.reproduce(disc_root, image)
            decoded_images.audit_import_ranges(root, image, decoded)
    spans = defaultdict(list)
    for row in regions:
        if row['category'] == COMPRESSED_CODE:
            spans[row['container']].append(C.extent(row))
    return spans


def older_menu_spans(records, retail):
    """Authenticate only bytes consumed by each reviewed older stream."""
    spans = []
    for row in records:
        start, size, decoded_size = (row[key] for key in ('foff', 'size', 'decoded_size'))
        if any(type(value) is not int for value in (start, size, decoded_size)):
            raise ValueError('invalid older menu stream bounds')
        end = start + size
        if size < 16 or decoded_size < 16 or not 0 <= start < end <= len(retail):
            raise ValueError('invalid older menu stream bounds')
        compressed = retail[start:end]
        if hashlib.sha256(compressed).hexdigest() != row['retail_sha256']:
            raise ValueError('older menu compressed input SHA-256 differs')
        decoded, consumed = decode(compressed, decoded_size)
        if (consumed != size or len(decoded) != decoded_size
                or hashlib.sha256(decoded).hexdigest() != row['decoded_sha256']):
            raise ValueError('older menu decoded size, consumed size or SHA-256 differs')
        spans.append([start, end])
    return spans


def compressed_stream_spans(records, container, retail, listed=None):
    """Decode each manifest stream with the tree's decoder: exact input, expanded output, output digest.

    With listed (the starts image command lists name), a stream under SCANNED_STREAM_MIN_SIZE bytes that no list
    names is refused.
    """
    spans = []
    for row in records:
        start, size, decoded_size = (row.get(key) for key in ('foff', 'size', 'decoded_size'))
        if any(type(value) is not int for value in (start, size, decoded_size)):
            raise ValueError(f'{container}: invalid compressed stream bounds')
        if not (MIN_EXTENT <= size < decoded_size and 0 <= start < start + size <= len(retail)):
            raise ValueError(f'{container} +0x{start:X}: compressed stream is short, does not expand '
                             'or exceeds the container')
        if listed is not None and size < SCANNED_STREAM_MIN_SIZE and start not in listed:
            raise ValueError(f'{container} +0x{start:X}: a stream under {SCANNED_STREAM_MIN_SIZE} bytes that no '
                             'image command list names')
        try:
            decoded, consumed = decode(retail[start:start + size], decoded_size)
        except ValueError as error:
            raise ValueError(f'{container} +0x{start:X}: compressed stream does not decode: {error}')
        if (consumed != size or len(decoded) != decoded_size
                or hashlib.sha256(decoded).hexdigest() != row.get('decoded_sha256')):
            raise ValueError(f'{container} +0x{start:X}: compressed stream consumed size, decoded size or '
                             'SHA-256 differs')
        spans.append([start, start + size])
    if C.size(spans) != sum(end - start for start, end in spans):
        raise ValueError(f'{container}: compressed streams overlap')
    return C.merge(spans)


STREAM_MIN_OUTPUT = 64
_OK, _NEED, _DEAD = 0, 1, 2   # stream scan memo states: resolved, failed for lack of history, never valid


def _stream_walk(data, start, memo):
    """Parse from start with empty history and memoise every token boundary where a flag byte is read.

    The parse (tokens, counts, distances) depends only on the input bytes and validity only on the output length,
    so a boundary has a fixed future: the output it needs before it, the output it adds and its end. Returns
    (end, output size) when start is a complete stream, else None.
    """
    size = len(data)
    cursor, output, bits, flags = start, 0, 0, 0
    nodes = []          # (cursor, output so far, largest need in the segment before the node)
    segment = -(1 << 60)
    result = state = None
    dead = (_DEAD, 0, 0)
    while True:
        if not bits:
            if cursor != start:
                known = memo.get(cursor)
                if known is not None:
                    kind, need, added, end = known
                    segment = max(segment, need - output)
                    if kind == _OK:
                        if output >= need:
                            result = (end, output + added)
                        state = (_OK, output + added, end)
                        break
                    if kind == _DEAD:
                        state = dead
                        break
                    if output < need:
                        state = (_NEED, 0, 0)
                        break
                nodes.append((cursor, output, segment))
                segment = -(1 << 60)
            if cursor >= size:
                state = dead
                break
            flags, bits, cursor = data[cursor], 8, cursor + 1
        flag, flags, bits = flags & 1, flags >> 1, bits - 1
        if not flag:
            if cursor >= size:
                state = dead
                break
            cursor, output = cursor + 1, output + 1
            continue
        if not bits:
            if cursor >= size:
                state = dead
                break
            flags, bits, cursor = data[cursor], 8, cursor + 1
        flag, flags, bits = flags & 1, flags >> 1, bits - 1
        if not flag:
            if cursor + 2 > size:
                state = dead
                break
            token, cursor = data[cursor] << 8 | data[cursor + 1], cursor + 2
            if not token:
                result, state = (cursor, output), (_OK, output, cursor)
                break
            if token & 15:
                count = (token & 15) + 2
            else:
                if cursor >= size:
                    state = dead
                    break
                count, cursor = data[cursor] + 1, cursor + 1
            distance = token >> 4
            if not distance:
                state = dead
                break
        else:
            high = 0
            for _ in range(2):
                if not bits:
                    if cursor >= size:
                        state = dead
                        break
                    flags, bits, cursor = data[cursor], 8, cursor + 1
                high, flags, bits = (high << 1) | (flags & 1), flags >> 1, bits - 1
            if state is not None:
                break
            if cursor >= size:
                state = dead
                break
            count, distance, cursor = high + 2, data[cursor] or 256, cursor + 1
        segment = max(segment, distance - output)
        if distance > output:
            state = (_NEED, 0, 0)
            break
        output += count
    kind, total, end = state
    need = segment
    for node, before, previous in reversed(nodes):
        memo[node] = ((_OK, before + need, total - before, end) if kind == _OK
                      else (_NEED, before + need, 0, 0) if kind == _NEED else (_DEAD, 0, 0, 0))
        need = max(need, previous)
    return result if kind == _OK else None


def stream_groups(data, minimum=STREAM_MIN_OUTPUT):
    """{end: (start, output size)}: for each end, the earliest start whose stream ends there.

    Every byte offset is tried as a start with empty history (no header: the grammar is the only test; a start whose
    first flag bit is 1 refers into empty output or ends with none, and is rejected). A start that joins a parse
    already walked from an earlier valid start yields a suffix of that stream's output and the same end, so only the
    earliest start of each end is kept. Streams whose output is shorter than minimum are left out.
    """
    memo, groups, prune = {}, {}, 1 << 20
    for start in range(len(data)):
        if data[start] & 1:
            continue
        if start >= prune:
            for key in [key for key in memo if key < start]:
                del memo[key]
            prune = start + (1 << 20)
        known = memo.get(start)
        if known is not None:
            kind, need, added, end = known
            if kind == _OK and need <= 0:
                if added >= minimum and end not in groups:
                    groups[end] = (start, added)
                continue
            if kind == _DEAD or need > 0:
                continue
        found = _stream_walk(data, start, memo)
        if found and found[1] >= minimum and found[0] not in groups:
            groups[found[0]] = (start, found[1])
    return groups


def stream_tokens(data):
    """(literal tokens, reference tokens) of the complete stream data."""
    cursor = flags = bits = literals = references = 0

    def flag():
        nonlocal cursor, flags, bits
        if not bits:
            flags, bits, cursor = data[cursor], 8, cursor + 1
        value, flags, bits = flags & 1, flags >> 1, bits - 1
        return value

    while True:
        if not flag():
            literals, cursor = literals + 1, cursor + 1
            continue
        if not flag():
            token, cursor = data[cursor] << 8 | data[cursor + 1], cursor + 2
            if not token:
                return literals, references
            cursor += 0 if token & 15 else 1
        else:
            flag()
            flag()
            cursor += 1
        references += 1


IMAGE_COMMAND = struct.Struct('<HHIhhhh')
IMAGE_LIST_ENTRIES = 64
# Below 1.2 times expansion a scanned stream is kept only from this input size; list-named streams that expand less
# than 1.2 times are 6,911 bytes and longer.
LOW_EXPANSION_MIN_SIZE = 1024
# A scanned stream that no image command list names is kept only from this input size: the scan also accepts parses
# inside bytes with C, and `--check` measures the longest of them again (strict_parse_control) and refuses a floor
# that does not exceed it. List-named streams have no floor but MIN_EXTENT.
SCANNED_STREAM_MIN_SIZE = 128


def scanned_stream_ok(data, start, end, decoded_size):
    """The scan's acceptance of a complete stream data[start:end] (without the size floor and the unclassed test).

    At least MIN_EXTENT input bytes, the output larger than the input, references in at least 5% of the tokens,
    and an expansion of at least 1.2 times unless the input is at least LOW_EXPANSION_MIN_SIZE bytes.
    """
    size = end - start
    if size < MIN_EXTENT or decoded_size <= size or (5 * decoded_size < 6 * size and size < LOW_EXPANSION_MIN_SIZE):
        return False
    literals, references = stream_tokens(data[start:end])
    return 20 * references >= literals + references


def strict_parse_control(data, spans):
    """(parses, longest input): the scan's accepted streams that lie wholly inside the given spans of data.

    Parsing bytes with C gives the negative control for SCANNED_STREAM_MIN_SIZE.
    """
    count = longest = 0
    for low, high in C.merge(spans):
        piece = data[low:high]
        for end, (start, decoded_size) in stream_groups(piece).items():
            if scanned_stream_ok(piece, start, end, decoded_size):
                count, longest = count + 1, max(longest, end - start)
    return count, longest


def image_list_source(retail, sector, end, command, source, x, y, width, height):
    """[start, end) of a raw image (command 5) or palette rows (commands 2, 6, 7, 8) a list names, or None.

    The bounds are run_image_load_commands' arithmetic as check_dungeon_graphics_payload states it: a raw image is
    width * height halfwords inside VRAM; palette rows are y rows of sixteen colours (32 bytes) at an even source,
    with x a palette slot. Width bit 0 skips the upload. Commands 7 and 8 still modify part of the
    bounded source. The caller excludes untouched colors after checking the full extent.
    The source lies after the list and the extent inside the file.
    """
    start = sector + source
    if not end <= start < len(retail):
        return None
    if command == 5:
        if not (0 <= x < x + width <= 1024 and 0 <= y < y + height <= 512):
            return None
        size = width * height * 2
    elif command in (2, 6, 7, 8):
        if command in (2, 6) and width & 1:
            return None
        slot = (x - 0x7000) >> 6
        left = ((slot & 0x40) << 1) + ((x & 0x3f) << 4)
        if not (0 <= slot < 128 and 0 < y <= (1024 - left) // 16) or source % 2:
            return None
        size = y * 32
    else:
        return None
    return [start, start + size] if start + size <= len(retail) else None


def image_lists(retail):
    """[(sector, end, {start: decoded size}, [source extents])]: the image command lists at sector starts.

    A list is 16-byte commands (command 1-9, step 16) ended by a zero command within 64 entries, as
    run_image_load_commands reads it; end is the offset after the zero command's first word. A command 1 source
    (an encoded image) is named when the tree's decoder, given the image's size in bytes (width * height * 2, or
    width * height), consumes a complete stream that fills it. A list is kept when it names a stream, or when it has
    no command 1 and every command is a raw image or palette rows within bounds (image_list_source), at least one of
    them a raw image. The source extents are the raw images and palette rows within bounds of a kept list.
    """
    lists = []
    for sector in range(0, len(retail) - IMAGE_COMMAND.size + 1, 2048):
        commands, end = [], None
        for index in range(IMAGE_LIST_ENTRIES):
            cursor = sector + index * IMAGE_COMMAND.size
            if cursor + IMAGE_COMMAND.size > len(retail):
                break
            command, step, source, x, y, width, height = IMAGE_COMMAND.unpack_from(retail, cursor)
            if (command, step) == (0, 0):
                end = cursor + 4
                break
            if not 1 <= command <= 9 or step != IMAGE_COMMAND.size:
                break
            commands.append((command, source, x, y, width, height))
        if end is None:
            continue
        named = {}
        for command, source, _, _, width, height in commands:
            start = sector + source
            if command != 1 or width <= 0 or height <= 0 or not end <= start < len(retail) or start in named:
                continue
            for decoded_size in (width * height * 2, width * height):
                try:
                    decoded, consumed = decode(retail[start:start + decoded_size + decoded_size // 8 + 4],
                                               decoded_size)
                except ValueError:
                    continue
                if len(decoded) == decoded_size and consumed < decoded_size:
                    named[start] = decoded_size
                    break
        sources = [image_list_source(retail, sector, end, *row) for row in commands]
        raw_only = (all(sources) and all(row[0] in (2, 5, 6, 7, 8) for row in commands)
                    and any(row[0] == 5 for row in commands))
        if named or raw_only:
            reads = []
            for (cmd, _, _, _, flags, _), span in zip(commands, sources, strict=True):
                if not span:
                    continue
                # run_image_load_commands.c modifies the palette before testing
                # the upload flag. Command 7 skips one color, 8 one per row.
                if cmd in (7, 8) and flags & 1:
                    start, stop = span
                    step = stop - start if cmd == 7 else 32
                    reads.extend([pos + 2, pos + step] for pos in range(start, stop, step))
                else:
                    reads.append(span)
            lists.append((sector, end, named, reads))
    return lists


def listed_streams(retail, lists=None):
    """{start: decoded size} of the image streams that command lists at sector starts name (image_lists)."""
    found = {}
    for _, _, named, _ in image_lists(retail) if lists is None else lists:
        for start, decoded_size in named.items():
            found.setdefault(start, decoded_size)
    return found


def image_list_spans(retail, lists=None):
    """The command bytes of each kept image list: from its sector start to its zero command."""
    return C.merge([[sector, end] for sector, end, _, _ in (image_lists(retail) if lists is None else lists)])


def image_list_source_spans(retail, lists=None):
    """The raw images and palette rows that kept image lists name (image_list_source)."""
    return C.merge([span for _, _, _, sources in (image_lists(retail) if lists is None else lists)
                    for span in sources])


def image_list_relocation_spans(retail, lists):
    """Return the relative offset fields of tables bounded by a checked two-image list."""
    fields = []
    record_size = 8
    for sector, list_end, named, _ in lists:
        if len(named) != 2:
            continue
        stream = min(named)
        for cursor in range(sector, list_end - 4, IMAGE_COMMAND.size):
            command, _, source, count, _, _, _ = IMAGE_COMMAND.unpack_from(retail, cursor)
            table = sector + source
            if (command != 9 or source % 4 or not list_end <= table < stream
                    or table + count * record_size != stream):
                continue
            rows = range(table, stream, record_size)
            targets = [sector + struct.unpack_from('<I', retail, row + 4)[0] for row in rows]
            group_start = table
            groups = 0
            for row, target in zip(rows, targets, strict=True):
                if list_end <= target < table and (table - target) % 12 == 0:
                    continue
                if target != group_start or group_start >= row:
                    break
                groups += 1
                group_start = row + record_size
            else:
                if groups == 3 and group_start == stream and min(targets) == list_end:
                    fields.extend([row + 4, row + record_size] for row in rows)
    return C.merge(fields)


def image_page_end(retail, at, expected=None):
    """Return the consumed input end. An unlisted page must reproduce bit for bit."""
    if at % 4:
        return None
    limit = expected or 16384
    try:
        pixels, used = decode(retail[at:at+limit+limit//8+4], limit)
    except ValueError:
        return None
    if expected is None:
        if (len(pixels) not in (8192, 16384) or not 128 <= used < len(pixels)
                or encode(pixels) != retail[at:at+used]):
            return None
    elif len(pixels) != expected:
        return None
    return at + used


def image_page_padding(retail, start, end, length):
    """Rebuild the word padding between a named stream and the next verified source."""
    pos = image_page_end(retail, start, length)
    gaps = []
    while pos is not None and pos <= end:
        padding = -pos % 4
        if pos+padding > end or retail[pos:pos+padding] != bytes(padding):
            break
        if padding:
            gaps.append([pos, pos+padding])
        if pos+padding == end:
            return gaps
        # Some lists name just the first page several times. Do not bridge
        # any other kind of intervening data.
        pos = image_page_end(retail, pos+padding)
    return []


def image_padding_spans(retail, lists, palette_packs=()):
    """Only interior alignment bytes, never the suffix after the last page."""
    block = scene_read_spans.SECTOR_BYTES
    spans = []
    for _, end, named, sources in lists:
        targets = sorted(set(named) | {a for a, _ in sources})
        for start, stop in zip(targets, targets[1:]):
            if start in named:
                spans.extend(image_page_padding(retail, start, stop, named[start]))
        # A two-page list is followed by a headerless copy and one more
        # page. Require exact duplication through the second terminator.
        if len(targets) != 2 or len(named) != 2 or targets[0] != end:
            continue
        last = image_page_end(retail, targets[1], named[targets[1]])
        if last is None:
            continue
        base = (last+block-1) // block * block
        pos = base+last-end
        if retail[base:pos] != retail[end:last]:
            continue
        extra = (pos+3) & ~3
        if image_page_end(retail, extra) is None:
            continue
        spans.extend(image_page_padding(retail, base, extra, named[end]))
    # The eleven consecutive pages of a verified palette-first pack were
    # already re-encoded when matching their command lists.
    for _, first in palette_packs:
        cursor = first
        for index in range(11):
            pixels, used = decode(retail[cursor:cursor+16384], 16384)
            if len(pixels) not in (8192, 16384):
                raise ValueError('wrong palette pack page size')
            end = cursor+used
            cursor = (end+3) & ~3
            if retail[end:cursor] != bytes(cursor-end):
                raise ValueError('nonzero palette pack alignment')
            if index < 10 and end != cursor:
                spans.append([end, cursor])
    return C.merge(spans)


def colour_ramp(colours):
    """A transparent index then fifteen distinct near-neutral 15-bit shades."""
    if colours[0] or len(set(colours)) != 16 or max(colours) >= 0x8000:
        return False
    rgb = [[c >> shift & 31 for shift in (0, 5, 10)] for c in colours[1:]]
    if (min(rgb[0]) < 24 or max(rgb[0]) != 31 or max(rgb[-1]) > 4
            or any(max(pixel)-min(pixel) > 5 for pixel in rgb)):
        return False
    return all(0 <= a-b <= 6 for channel in zip(*rgb) for a, b in zip(channel, channel[1:]))


def colour_ramp_spans(retail, *, control=False):
    spans = []
    rng = random.Random(16)
    for pos in range(0, len(retail)-31, 32):
        if retail[pos] or retail[pos+1] or not retail[pos+3]:
            continue
        colours = struct.unpack_from('<16H', retail, pos)
        if not colour_ramp(colours):
            continue
        if control:
            for _ in range(512):
                trial = colours[:2] + tuple(rng.sample(colours[2:-1], 13)) + colours[-1:]
                if colour_ramp(trial):
                    raise ValueError('shuffled colours still formed a ramp')
        spans.append([pos, pos+32])
    return spans


def palette_cycle(row):
    """Four phases of a 15-color ramp, each ending in the same black entry."""
    colors = row[:15]
    return (len(row) == 256 and len(set(colors)) == 15 and min(colors) > 0x8000
            and all(row[i*16+15] == 0x8000 and row[i*16:i*16+15] == colors[s:]+colors[:s]
                    for i, s in enumerate((0, 3, 7, 11))))


def palette_row_match(row, reference):
    """Compare 256 BGR555 colors in the same 16-entry slots as the upload."""
    if len(row) != 256 or len(reference) != 256:
        return False

    def light(c):
        return 3*(c & 31) + 6*((c >> 5) & 31) + ((c >> 10) & 31)

    if palette_cycle(reference):
        return (palette_cycle(row) and sum((a ^ b) & 0x7fff != 0 for a, b in zip(row, reference)) <= 1
                and all(len({c >> 15 for c in row[i:i+16]}) == 1 for i in range(0, 256, 16)))
    if len({c >> 15 for c in row + reference}) != 1:
        return False
    if row == reference:
        return True
    if not any(row[128:]):
        if row[:128] == reference[:128]:
            return True
        # One half-palette was replaced. Both versions have 128 distinct
        # colors, no upper half and a descending ramp in all eight columns.
        return (not any(reference[128:]) and
                all(len(set(values[:128])) == 128 and
                    all(light(values[i]) > light(values[i+8]) for i in range(120))
                    for values in (row, reference)))
    # At least twelve unchanged strips. In altered strips the extreme colors
    # still bound the ramp, or the first entry precedes the bright end.
    changed = [row[i:i+16] for i in range(0, 256, 16) if row[i:i+16] != reference[i:i+16]]
    if len(changed) > 4:
        return False
    for strip in changed:
        values = list(map(light, strip))
        if values[0] == max(values) and values[-1] == min(values):
            continue
        if values[0] == min(values) and values[1] == max(values):
            continue
        if not (strip[1] > strip[0] and all(x-y == strip[1]-strip[0] for x, y in zip(strip[1:], strip))):
            return False
    return True


def ordered_sepia(colors):
    """Transparent entry followed by opaque warm colors in four descending columns."""
    if len(colors) != 128 or colors[0] or len(set(colors)) < 32:
        return False
    light = []
    for v in colors[1:]:
        red, green, blue = v & 31, (v >> 5) & 31, (v >> 10) & 31
        if not v & 0x8000 or not red >= green >= blue:
            return False
        light.append(red + green + blue)
    return (light[0] >= 80 and light[-1] <= 4
            and all(x >= y for x, y in zip(light, light[4:])))


def sepia_palette_spans(retail, *, control=False, structural=None):
    """Pairs of palette-first pages. The unused half is a generated red/green grid."""
    block = scene_read_spans.SECTOR_BYTES
    grid = struct.pack('<128H', *(0x8200 + 64*y + 2*x for y in range(8) for x in range(16)))
    pages = {}
    for base in range(0, len(retail)-512+1, block):
        if retail[base+256:base+512] != grid:
            continue
        colors = struct.unpack_from('<128H', retail, base)
        if not ordered_sepia(colors):
            continue
        start = base+512
        try:
            pixels, used = decode(retail[start:start+16384], 16384)
        except ValueError:
            continue
        if (len(pixels) != 128*128 or max(pixels) != 127 or min(pixels) != 0
                or len(set(pixels)) < 127 or encode(pixels) != retail[start:start+used]):
            continue
        end = (start+used+block-1) // block * block
        if end <= len(retail) and not any(retail[start+used:end]):
            pages[base] = end-base, colors
    spans = []
    rng = random.Random(0)
    for base, (size, colors) in pages.items():
        if not any(other in pages and pages[other][0] == size and pages[other][1] != colors
                   for other in (base-size, base+size)):
            continue
        if control:
            active = list(colors[1:])
            for _ in range(512):
                rng.shuffle(active)
                if ordered_sepia([0] + active):
                    raise ValueError('shuffled colors still form a sepia palette')
        if structural is not None:
            structural.append([base+2, base+256])
        spans.extend([[base, base+2], [base+256, base+512]])
    return spans


def packed_tile_halves(pixels):
    """Each 16 by 16 tile in a 128 by 128 page uses only one palette half."""
    return len(pixels) == 16384 and all(
        len({p >> 7 for v in range(y, y+16) for p in pixels[128*v+x:128*v+x+16]}) == 1
        for y in range(0, 128, 16) for x in range(0, 128, 16))


def packed_graphics_spans(retail, lists, *, control=False, structural=None, packs=None):
    """Match an older palette-first layout to the pages and rows of three named uploads."""
    block = scene_read_spans.SECTOR_BYTES
    groups = {}
    for sector, end, named, sources in lists:
        pages, rows = [], []
        for offset in range(sector, end-4, IMAGE_COMMAND.size):
            cmd, _, source, x, y, w, h = IMAGE_COMMAND.unpack_from(retail, offset)
            pos = sector + source
            if cmd == 1 and h == 128 and w in (32, 64) and named.get(pos) == 256*w:
                pages.append((pos, w))
            elif cmd in (2, 6) and y == 16 and [pos, pos+512] in sources:
                rows.append(pos)
            else:
                break
        else:
            groups[sector] = pages, list(dict.fromkeys(rows))

    spans = []
    rng = random.Random(0)
    for base in range(0, len(retail)-13*512+1, block):
        if not palette_cycle(struct.unpack_from('<256H', retail, base)):
            continue
        cursor = base + 13*512
        decoded = []
        for width in (32, 64, 64, 64, 64, 64, 32, 32, 32, 64, 32):
            length = width * 256
            try:
                pixels, used = decode(retail[cursor:cursor+length], length)
            except ValueError:
                break
            if (len(pixels) != length or encode(pixels) != retail[cursor:cursor+used]
                    or (width == 64 and not packed_tile_halves(pixels))):
                break
            decoded.append(pixels)
            cursor += used
            if any(retail[cursor:(cursor+3) & ~3]):
                break
            cursor = (cursor+3) & ~3
        else:
            # Match the narrow first page to the immediately following list.
            after = (cursor+block-1) // block * block
            if after not in groups:
                continue
            first_pages, first_rows = groups[after]
            if not any(same_graphics_page(retail, entry, decoded[0]) for entry in first_pages):
                continue
            first = [pos for pos in first_rows if palette_cycle(struct.unpack_from('<256H', retail, pos))]
            if len(first) != 1:
                continue
            candidates = []
            for sector, (pages, rows) in groups.items():
                if (len(pages), len(rows)) != (5, 7) or base <= sector < after:
                    continue
                following = (max(rows)+512+block-1) // block * block
                extra, tail = groups.get(following, ([], []))
                if len(extra) != 7 or len(tail) != 7:
                    continue
                refs = first + rows + tail[:5]
                if any(base <= pos < after for pos in refs):
                    continue
                if not all(same_graphics_page(retail, entry, page)
                           for entry, page in zip(pages + extra[:5], decoded[1:], strict=True)):
                    continue
                pairs = [(struct.unpack_from('<256H', retail, base+512*i),
                          struct.unpack_from('<256H', retail, pos)) for i, pos in enumerate(refs)]
                if (sum(x == y for x, y in pairs) >= 7
                        and all(palette_row_match(x, y) for x, y in pairs)):
                    candidates.append(pairs)
            if len(candidates) != 1:
                continue
            if control:
                for row, ref in candidates[0]:
                    n = 128 if not any(row[128:]) else 256
                    active = list(row[:n])
                    for _ in range(512):
                        rng.shuffle(active)
                        if palette_row_match(tuple(active)+row[n:], ref):
                            raise ValueError('shuffled palette still matches an upload')
            # Keep the pack boundary for the compressed-page check. Color
            # ordering alone cannot reproduce an edited palette entry.
            if packs is not None:
                packs.append([base, base+13*512])
            if structural is not None:
                structural.append([base, base+13*512])
            for i, (row, ref) in enumerate(candidates[0]):
                start = base + 512*i
                spans.extend([start+2*j, start+2*j+2]
                             for j, (a, b) in enumerate(zip(row, ref, strict=True)) if a == b)
    return C.merge(spans)


def same_graphics_page(retail, entry, pixels):
    pos, width = entry
    if width*256 != len(pixels):
        return False
    other, _ = decode(retail[pos:pos+len(pixels)], len(pixels))
    return (len(other) == len(pixels) and (width == 32 or packed_tile_halves(other))
            and 3*sum(x == y for x, y in zip(pixels, other)) >= 2*len(pixels))


def palette_list_spans(retail):
    """Read standalone command-6 lists. Each source must be a full, contiguous 256-color strip.

    src/engine/graphics/run_image_load_commands.c:25-30,47-54,83-90,108-112 ORs in flag 2.
    src/engine/graphics/upload_vram_row_and_cache.c:17-29 still tests flag 1 before LoadImage.
    """
    spans = []
    step = IMAGE_COMMAND.size
    for sector in range(0, len(retail), scene_read_spans.SECTOR_BYTES):
        slots, sources = set(), set()
        for cursor in range(sector, min(sector + IMAGE_LIST_ENTRIES * step, len(retail) - 3), step):
            if not struct.unpack_from('<I', retail, cursor)[0]:
                end = cursor + 4
                # Different destinations can reuse one strip. The distinct inputs must
                # exactly tile the bytes following the terminator, in any order.
                if sources and sorted(sources) == list(range(end, end + len(sources) * 512, 512)):
                    spans.append([sector, end + len(sources) * 512])
                break
            if cursor + step > len(retail):
                break
            command, size, offset, slot, count, flags, reserved = IMAGE_COMMAND.unpack_from(retail, cursor)
            if ((command, size, count, flags, reserved) != (6, step, 16, 2, 0)
                    or slot & 63 or slot in slots):
                break
            span = image_list_source(retail, sector, cursor + step, command, offset, slot, count, flags, reserved)
            if not span:
                break
            slots.add(slot)
            sources.add(span[0])
    return spans


SPRITE_PART = struct.Struct('<BBbbHHBBBB')
SPRITE_FRAME = struct.Struct('<HHI')
DUNGEON_LBA = 0x3016
# src/engine/graphics/run_cd_image_commands.c: size and digest of the compiled reader.
IMAGE_READER = 'run_cd_image_commands'
IMAGE_READER_BODY = (656, '659becfce681153fa84e816c58281cdf7a27693525b4964b5a7c8d57413a92dd')


def sprite_frame_targets(retail, sector, table, end):
    """Check the duration/kind pairs and three back-links. Return the frame references."""
    group, groups, targets = table, 0, []
    for row in range(table, end, SPRITE_FRAME.size):
        ticks, kind, offset = SPRITE_FRAME.unpack_from(retail, row)
        target = sector + offset
        if kind == 2:
            if ticks not in (4, 6, 8) or target >= table:
                return []
            targets.append(target)
        elif kind in (0, 1) and ticks == 0 and group < row and target == group:
            group, groups = row + SPRITE_FRAME.size, groups + 1
        else:
            return []
    return targets if groups == 3 and group == end else []


def sprite_chain_starts(parts, base, page, palette, colors, height):
    """Walk textured SpritePartCommand chains independently of the frame pointers."""
    starts = set()
    new_chain = True
    for index, (flags, code, _, _, tpage, clut, u, v, width, rows) in enumerate(parts):
        if (flags & ~0x81 != 0x40 or code != 0x2c or tpage != page or not palette <= clut < palette + colors
                or (u | v | width | rows) & 7 or not width or not rows or u + width > 256 or v + rows > height):
            return set()
        if new_chain:
            starts.add(base + index * SPRITE_PART.size)
        new_chain = bool(flags & 0x80)
    return starts if new_chain else set()


def fixed_sprite_bytes(pos, value, size, choices):
    """Keep a byte only if the other bytes of the field rule out every alternative."""
    for i in range(size):
        mask = 0xff << (8*i)
        if not any(other != value and (other & ~mask) == (value & ~mask) for other in choices):
            yield [pos+i, pos+i+1]


def sprite_record_spans(retail, sector, base, table, end, page, palette, colors, height, *, control=None):
    """Validate whole records, then credit only bytes forced by the layout."""
    targets = Counter(sprite_frame_targets(retail, sector, table, end))
    parts = list(SPRITE_PART.iter_unpack(retail[base:table]))
    bounds = base, page, palette, colors, height
    starts = sprite_chain_starts(parts, *bounds)
    if base not in targets or not targets.keys() <= starts:
        return []

    fields = []
    referenced = False
    for i, part in enumerate(parts):
        pos = base + i * SPRITE_PART.size
        if pos in starts:
            referenced = pos in targets
        if not referenced:
            continue
        # The flip bit and both signed coordinates are free. The command
        # and page are exact. A palette can admit several different indices.
        fields.extend([[pos+1, pos+2], [pos+4, pos+6]])
        fields.extend(fixed_sprite_bytes(pos+6, part[5], 2, range(palette, palette+colors)))
        u, v, width, rows = part[6:]
        # Origins start at zero and dimensions at eight, both in steps of eight.
        for offset, room in enumerate((256-width, height-rows, 256-u-8, height-v-8), 8):
            if room < 8:
                fields.append([pos+offset, pos+offset+1])

    offsets = {start-sector for start in starts}
    for row in range(table, end, SPRITE_FRAME.size):
        _, kind, offset = SPRITE_FRAME.unpack_from(retail, row)
        if kind == 2:
            # The low duration byte can change. Only the sole reference
            # to the first chain is compulsory. Any other chain can be reused.
            fields.append([row+1, row+4])
            if sector+offset == base and targets[base] == 1:
                fields.append([row+4, row+8])
            else:
                fields.extend(fixed_sprite_bytes(row+4, offset, 4, offsets))
        else:
            # Both end kinds are legal. The zero duration and back-link are exact.
            fields.extend([[row, row+2], [row+3, row+8]])
    if control is not None:
        for _ in range(512):
            control.shuffle(parts)
            if targets.keys() <= sprite_chain_starts(parts, *bounds):
                raise ValueError(f'0x{sector:X}: shuffled sprite chains still satisfy all frame references')
    return C.merge(fields)


def image_sprite_spans(retail, lists, *, control=False, structural=None):
    """Match three animation groups to complete 12-byte chains and their two adjacent image rectangles.

    See src/engine/texture/offset_sprite_part_chains.c (kind 2, chain end) and
    src/dungeon/effect/dispatch.c:1044-1075,1195-1200,1243-1245 (part fields and stride).
    This checks the file structure. The command 9 loop itself updates just the first pointer.
    """
    spans = []
    randomizer = random.Random(0) if control else None
    for sector, list_end, named, sources in lists:
        if len(named) != 2 or len(sources) != 1 or list_end - sector != 4 * IMAGE_COMMAND.size + 4:
            continue
        commands = [IMAGE_COMMAND.unpack_from(retail, pos) for pos in range(sector, list_end - 4, 16)]
        if [row[0] for row in commands] != [1, 1, 6, 9]:
            continue
        left, right = sorted(commands[:2], key=lambda row: row[3])
        _, _, _, x, y, width, height = left
        if (x % 64 or not 0 <= x <= 960 or y != 0 or width != 32 or not 0 < height <= 256
                or right[3:] != (x + width, y, width, height)
                or named != {sector + row[2]: width * height * 2 for row in (left, right)}):
            continue
        _, _, _, palette, colors, _, _ = commands[2]
        _, _, relative, count, _, _, _ = commands[3]
        table = sector + relative
        end = table + count * SPRITE_FRAME.size
        if relative % 4 or not list_end < table < end <= len(retail):
            continue
        # The next input starts at the first aligned word after each compressed stream.
        first, second = sorted(named)
        palette_start, palette_end = sources[0]
        boundaries = ((first, second), (second, palette_start))
        for start, stop in boundaries:
            try:
                _, used = decode(retail[start:stop], named[start])
            except ValueError:
                break
            if ((start + used + 3) & ~3) != stop:
                break
        else:
            # The parts and frame table precede both images or follow the palette.
            if end == first:
                base = list_end
            elif first == list_end:
                base = palette_end
            else:
                continue
            if base >= table or (table - base) % SPRITE_PART.size:
                continue
            fields = sprite_record_spans(retail, sector, base, table, end, x // 64, palette,
                                         colors, height, control=randomizer)
            spans.extend(fields)
            if fields and structural is not None:
                structural.extend(C.subtract([[base, end]], fields))
    return C.merge(spans)


def is_transfer(word):
    """A MIPS I branch or jump."""
    return 1 <= word >> 26 <= 7 or (word >> 26 == 0 and word & 0x3f in (8, 9))


def image_reader_calls(bank, base, target):
    """Calls to target with a constant first and third argument: [(call offset, first argument, third argument)].

    Follow only LUI, ADDIU and register moves, from the previous jump through the delay slot.
    """
    words = [word for word, in struct.iter_unpack('<I', bank)]
    call = 3 << 26 | (target & 0xfffffff) >> 2
    calls = []
    for i, word in enumerate(words[:-1]):
        if word != call:
            continue
        # The word after an earlier branch or jump is its delay slot and belongs to that transfer.
        start = i
        while start > max(0, i - 16) and not is_transfer(words[start-1]):
            start -= 1
        if start and is_transfer(words[start-1]):
            start = min(start + 1, i)
        known = {0: 0}
        for at in (*range(start, i), i + 1):
            op, source, dest = words[at] >> 26, words[at] >> 21 & 31, words[at] >> 16 & 31
            low = words[at] & 0xffff
            if op == 15:
                known[dest] = low << 16
            elif op == 9 and source in known:
                known[dest] = known[source] + low - ((low & 0x8000) << 1) & 0xffffffff
            elif op == 0 and words[at] & 0x7ff in (0x21, 0x25) and source in known and dest in known:
                known[words[at] >> 11 & 31] = known[source] + known[dest] & 0xffffffff
            elif op == 0:
                known.pop(words[at] >> 11 & 31, None)
            elif op not in (40, 41, 43):
                known.pop(dest, None)
            known[0] = 0
        if 4 in known and 6 in known:
            calls.append((4*i, known[4], known[6]))
    return calls


def monster_image_reads(retail, code, lists, target):
    """The image list read of each monster bank whose compiled code loads a list and then runs it.

    Require the same two calls and the same descriptor words in all seven cache slots of a species, with the
    descriptor inside the bank and both calls inside compiled text. Return {species: transferred extent}.
    """
    sector = scene_read_spans.SECTOR_BYTES
    size = 12 * sector
    code = C.merge(code)
    starts = {row[0] for row in lists}
    reads = {}
    for species in range(1, 56):
        if species == 49:
            continue
        found = set()
        for slot in range(7):
            _, base, at = normal_geometry(species, slot)
            bank = retail[at:at+size]
            calls = [row for row in image_reader_calls(bank, base, target)
                     if C.intersection(code, [[at+row[0], at+row[0]+8]]) == [[at+row[0], at+row[0]+8]]]
            sources = {source - base for _, source, _ in calls}
            if ({execute for _, _, execute in calls} != {0, 1} or len(sources) != 1
                    or not 0 <= min(sources) <= size - 8 or min(sources) % 4):
                found.add(None)
                break
            source = min(sources)
            found.add((source, *struct.unpack_from('<2I', bank, source)))
        if None in found or len(found) != 1:
            continue
        (_, packed, lba), = found
        start = (lba - DUNGEON_LBA) * sector
        end = start + (packed >> 23) * sector
        # The runner parses the list at the start of the transfer, and every input it names lies inside.
        if packed & 0x7fffff and start in starts and start < end <= len(retail):
            reads[species] = [start, end]
    return reads


def checked_image_reads(root, retail, executable, code, lists):
    """Authenticate the resident reader, then compare each transfer with the disc."""
    address = int(name_inputs.table(root / 'config/names.tsv')[IMAGE_READER].removeprefix('func_'), 16)
    base, = struct.unpack_from('<I', executable, 0x18)
    start = address - base + 0x800
    size, expected = IMAGE_READER_BODY
    if hashlib.sha256(executable[start:start+size]).hexdigest() != expected:
        raise ValueError('monster image list reader differs from its checked body')
    reads = monster_image_reads(retail, code, lists, address)
    image = Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')
    volume = scene_read_spans.VOLUMES['dungeon']
    with scene_read_spans.Disc(image) as disc:
        if disc.locate(volume) != (DUNGEON_LBA, len(retail)):
            raise ValueError('unexpected monster image list volume')
        for a, b in reads.values():
            if disc.slice(volume, a, b-a) != retail[a:b]:
                raise ValueError('monster image list transfer differs from the disc')
    return C.merge(reads.values())


def sprite_pixel_input(data, width, height):
    """Bytes consumed for these part dimensions, or zero on an inconsistent stream.

    src/engine/graphics/pack_texture_into_vram_wide.c:20-23,54 sets the upload size.
    src/engine/resource/decode_or_copy_resource_pixels.c counts nibbles. Column
    order can finish inside a packet or between packets with one high nibble left.
    """
    stride = 2 * ((width + 3) // 4)
    size = stride * (height + 1)
    if not data or not width or not height:
        return 0
    linear = data[0] == 1
    pos = 1
    if not linear:
        if len(data) < 3 or int.from_bytes(data[1:3], 'little') != size:
            return 0
        pos = 3
        if not data[0]:
            return pos + size if pos + size <= len(data) else 0
        if data[0] & 1 or not width // 2 <= data[0] // 2 <= stride:
            return 0
    left = 2 * size
    while pos < len(data):
        command = data[pos]
        pos += 1
        if command >> 4:
            left -= (command >> 4) + 1
        elif linear and not command:
            return pos if left in (0, 1) else 0
        else:
            length = 2 * command if linear else min(2 * command, left)
            pos += (length + 1) // 2
            left -= length
        if not linear and left <= 1:
            return pos if pos <= len(data) else 0
    return 0


def sprite_part_block(data, start, end, count, palettes):
    """Walk backwards from the end flag, consuming the reverse offset list before each chain."""
    starts, rectangles, padding, streams, colors = set(), set(), set(), {}, set()

    def part(at):
        flags, code, _, _, page, clut, _, _, w, h = SPRITE_PART.unpack_from(data, at)
        return not flags & ~0xc1 and code in (0x2c, 0x2d) and page in (0, 32) and clut < palettes and w and h

    while end > start:
        first = end - SPRITE_PART.size
        if first < start or not part(first) or not data[first] & 0x80:
            return None
        while first - SPRITE_PART.size >= start:
            prev = first - SPRITE_PART.size
            if data[prev] & 0x80 or not part(prev):
                break
            first = prev
        starts.add(first)
        cursor = first
        for at in range(first, end, SPRITE_PART.size):
            flags, _, _, _, _, clut, u, v, w, h = SPRITE_PART.unpack_from(data, at)
            count -= 1
            colors.add(clut)
            if flags & 0x40:
                if u + w > 256 or v + h > 256:
                    return None
                rectangles.add((u, v, w, h))
                continue
            # src/engine/graphics/upload_entry_textures_wide.c:15-20 decrements before use.
            cursor -= 2
            offset = u | (v << 8)
            if (cursor < start or struct.unpack_from('<H', data, cursor)[0] != offset
                    or streams.setdefault(offset, (w, h)) != (w, h)):
                return None
        end = cursor & ~3
        if end != cursor:
            padding.add(struct.unpack_from('<H', data, end)[0])
    if count or not padding <= streams.keys() or 0 not in streams or not rectangles:
        return None
    return starts, rectangles, streams, colors


def sprite_page_mask(page, rectangles):
    """The four blocks are ordered down, then across (src/engine/graphics/upload_tile_image_blocks.c:21-38)."""
    mask = bytearray(len(page))
    for u, v, w, h in rectangles:
        ink = 0
        for y in range(v, v + h):
            for x in range(u, u + w):
                block = (x // 128) * 2 + y // 128
                at = block * 0x2000 + (y % 128) * 64 + (x % 128) // 2
                bits = 0xf << (4 * (x & 1))
                if mask[at] & bits:
                    return None
                mask[at] |= bits
                ink |= page[at] & bits
        if not ink:
            return None
    return int.from_bytes(mask, 'little')


def sprite_streams_match(pixels, streams):
    offsets = sorted(streams)
    for offset, limit in zip(offsets, offsets[1:] + [len(pixels)]):
        used = sprite_pixel_input(pixels[offset:limit], *streams[offset])
        if not used:
            return False
        end = offset + used
        if offset == offsets[-1]:
            if (end + 3) & ~3 != limit or any(pixels[end:]):
                return False
        elif end != limit:
            return False
    return True


def displaced_sprite_spans(data, *, control=False):
    """Recover a split sprite bundle with a second index and a missing suffix of frame groups.

    This is a structure check only. The relocator in src/engine/texture/relocate_sprite_metadata_pointers.c:15-31
    does not compensate for missing groups. Require one unique cut explaining the frame links, part counts,
    texture offsets, compressed extents, image split and palette position together.
    """
    split = sprite_read_spans.METADATA_SECTORS * sprite_read_spans.SECTOR
    if len(data) != split + sprite_read_spans.IMAGE_SECTORS * sprite_read_spans.SECTOR:
        return []
    first, groups, end, textures, parts, image, blocks, palette, colors, anchor = struct.unpack_from('<10I', data)
    base = first + 4 * groups
    resumed = base + 4 * (groups + 1)
    if ((first, blocks, colors, anchor) != (40, 4, 16, 0) or not groups or groups % 2 == 0
            or not resumed < end < textures < image <= split or image % 4 or textures % 4
            or palette != image + blocks * 0x2000 or parts * SPRITE_PART.size > textures - end):
        return []
    index = struct.unpack_from(f'<{groups}I', data, first) + (end,)
    if index[0] != base or any(b <= a or (b - a) % 8 for a, b in zip(index, index[1:])):
        return []
    for i, at in enumerate(index[:-1]):
        value, = struct.unpack_from('<I', data, base + 4 * i)
        if value != (at if i & 1 else (at - base) // 8):
            return []
    matches = []
    for cut in index[1:-1]:
        missing = end - cut
        if cut <= resumed or missing >= 0x8000:
            continue
        block = sprite_part_block(data, cut, textures - missing, parts, colors)
        if not block:
            continue
        starts, rectangles, streams, used_colors = block
        for at in range(resumed, cut, 8):
            ticks, kind, target = SPRITE_FRAME.unpack_from(data, at)
            group = bisect.bisect_right(index, at) - 1
            if at + 8 == index[group + 1]:
                if ticks or kind not in (0, 1) or target != index[group]:
                    break
            elif kind != 2 or not ticks or target - missing not in starts:
                break
        else:
            if not sprite_streams_match(data[textures - missing:image - missing], streams):
                continue
            # The image starts in the metadata transfer. Its continuation and palette are in the second.
            logical = data[image - missing:image] + data[split:]
            page = logical[:palette - image]
            rows = logical[len(page):len(page) + colors * 32]
            if any(rows[32*i:32*i+2] != bytes(2) or not any(rows[32*i:32*i+32]) for i in used_colors):
                continue
            mask = sprite_page_mask(page, rectangles)
            if mask is None or int.from_bytes(page, 'little') & ~mask:
                continue
            if control:
                for shift in range(1, 513):
                    if not int.from_bytes(page[shift:] + page[:shift], 'little') & ~mask:
                        raise ValueError('shifted sprite page still fits the part rectangles')
            # One word between the second index and surviving frames has no known interpretation.
            matches.append([[0, resumed - 4], [resumed, image], [split, split + len(page) - missing]])
    return matches[0] if len(matches) == 1 else []


def checked_displaced_sprites(root, retail, checked, *, control=False):
    """Only examine pairs outside the existing reader proof."""
    spans = []
    sprites = sprite_read_spans
    with scene_read_spans.Disc(Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')) as disc:
        first, size = disc.locate(sprites.VOLUME)
        if size != len(retail):
            raise ValueError('sprite volume size mismatch')
        for species in sprites.NORMAL_SPECIES:
            start, length = sprites.transfer(species, first, size)
            if C.intersection(checked, [[start, start + length]]):
                continue
            raw = retail[start:start + length]
            if disc.slice(sprites.VOLUME, start, length) != raw:
                raise ValueError('sprite pair differs from extracted container')
            spans.extend([start + a, start + b] for a, b in displaced_sprite_spans(raw, control=control))
    return spans


def familiar_spell_banks(items, handlers, alternate, stats):
    """Follow both spell modes for taught abilities and Hikewne's built-in first ability."""
    scene = scene_read_spans
    # src/dungeon/item/use_magic_ball.c:69-95 writes one of three IDs into the empty slot.
    selectors = set()
    for item in range(1, min(16, len(items) // 20)):
        flags, _, name = struct.unpack_from('<HhI', items, item * 20)
        if flags & 0x10 or not name:
            continue
        scene.item_action_flags(item, items, handlers, scene.MAGIC_BALL_HANDLER)
        selectors.update(range(3 * item - 2, 3 * item + 1))
    # src/engine/entity/init_monster_from_stats.c copies the first 20 bytes.
    # src/dungeon/monster/hikewne/update_hikewne_spell_cast.c:46-89,128-143 uses the
    # same ability with alternate_table 0 and 1. It treats 46..48 specially after loading.
    if len(stats) != 24 or not 46 <= stats[8] <= 48 or not stats[9] or not stats[10]:
        raise ValueError('missing Hikewne initial ability')
    selectors.add(stats[8])
    if max(selectors) >= len(alternate):
        raise ValueError('familiar ability outside alternate spell table')
    banks = {i - 1 for i in selectors}
    for selector in selectors:
        value = alternate[selector]
        banks.add(scene.EQUIPPED_SPELL_SUBSTITUTIONS.get(value, value))
    return banks


def sibling_factory_header(bank, base, text):
    """Normalize the factory word and following switch addresses to bank offsets."""
    low, high = text
    if not 84 <= low < high <= len(bank):
        return None
    pointers = struct.unpack_from('<21I', bank)
    if not pointers[0] or len(set(pointers) - {0}) < 10:
        return None
    offsets = []
    for value in pointers:
        if value and (value % 4 or not low <= value-base < high):
            return None
        offsets.append(value-base if value else None)
    offset = offsets[0]
    if offset+64 > high:
        return None
    return text, offsets, bank[offset:offset+64]


def sibling_bank_spans(retail, code, entries, witnessed):
    """Require the same linked factory layout in each of seven normal cache slots."""
    spans = []
    size = 12 * scene_read_spans.SECTOR_BYTES
    code = C.merge(code)
    witnessed = set(map(tuple, witnessed))
    for resource in range(1, 56):
        if resource == 49:
            continue
        layout = [normal_geometry(resource, j) for j in range(7)]
        slots = [(a, a+size) for _, _, a in layout]
        if len(witnessed.intersection(slots)) < 3:
            continue
        headers = []
        for _, base, at in layout:
            if at + size > len(retail):
                break
            bank = retail[at:at+size]
            entry = at + struct.unpack_from('<I', bank)[0] - base
            index = bisect.bisect_right(code, [entry, len(retail)+1])-1
            if index < 0:
                break
            low, high = code[index]
            if not low <= entry < high or (entry != low and entry not in entries):
                break
            header = sibling_factory_header(bank, base, (low-at, high-at))
            if not header or (headers and header != headers[0]):
                break
            headers.append(header)
        else:
            spans.extend([a, b] for a, b in slots)
    return spans


def checked_sibling_banks(root, retail, executable, code, registry, witnessed):
    """Use the authenticated normal loader, then compare the actual twelve-sector reads."""
    scene = scene_read_spans
    scene.check_resource_descriptor_packer(executable)
    entries = {r['foff'] for r in registry.values()
               if r['container'] == 'dungeon' and r.get('kind') == 'overlay' and r.get('row_kind') != 'data'}
    spans = sibling_bank_spans(retail, code, entries, witnessed)
    volume = scene.VOLUMES['dungeon']
    image = Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')
    with scene.Disc(image) as disc:
        if disc.locate(volume) != (0x3016, len(retail)):
            raise ValueError('unexpected monster bank volume')
        for a, b in spans:
            if disc.slice(volume, a, b-a) != retail[a:b]:
                raise ValueError('monster bank transfer differs from the disc')
    return C.merge(spans)


def relocated_factory_tail(original, other, base, linked, text):
    """Compare all bytes from the end of the compiled body through the script end.

    Return the external address edits for comparison across all the copies.
    The byte after the end opcode varies independently and is always omitted.
    """
    low, first = text
    stop = len(original) - 11
    if (len(other) != len(original) or not 84 <= low < first < stop
            or original[stop-1] != 1 or any(original[stop+1:]) or any(other[stop+1:])):
        return None
    expected = bytearray(original)
    edits = []
    count = data_refs = 0
    off = first
    while off <= stop-4:
        word, = struct.unpack_from('<I', original, off)
        if base <= word < base+len(original):
            target = word-base
            if not low <= target < stop or (target < first and target % 4):
                return None
            count += 1
            data_refs += target >= first
            struct.pack_into('<I', expected, off, linked+target)
        elif 0x80010000 <= word < 0x80100000:
            adjusted, = struct.unpack_from('<I', other, off)
            if (not 0x80010000 <= adjusted < 0x80100000 or word % 4 or adjusted % 4
                    or not 0 < abs(adjusted-word) <= 8192):
                return None
            edits.append((off, word, adjusted))
            struct.pack_into('<I', expected, off, adjusted)
        else:
            off += 1
            continue
        off += 4
    if (count < 40 or data_refs < 12 or len(edits) != 2 or original[edits[-1][0]-1] != 0x4c
            or expected[first:stop] != other[first:stop]):
        return None
    return edits


def alternate_factory_spans(retail, code, verified, fill, *, control=False):
    """Check seven images linked below the placements for the last normal factory.

    The fixed read for 56 selects a different address and disc region.
    """
    size = 12 * scene_read_spans.SECTOR_BYTES
    _, _, source = normal_geometry(55, 0)
    origin = source + 7*size
    if C.subtract([[source, origin]], verified) or origin + 7*size > len(retail):
        return []
    ends = {b: a for a, b in fill}
    lengths = {ends.get(a+size, a)-a for a in range(origin, origin+7*size, size)}
    if len(lengths) != 1 or min(lengths) < 2048:
        return []
    length = lengths.pop()
    bodies = C.merge(code)
    variants = []
    reference = None
    for j in range(7):
        _, old_base, current = normal_geometry(55, j)
        start = current + 7*size
        original = retail[current:current+length]
        alternate = retail[start:start+length]
        displacement = struct.unpack_from('<I', alternate)[0] - struct.unpack_from('<I', original)[0]
        linked = old_base+displacement
        if displacement >= 0 or displacement % scene_read_spans.SECTOR_BYTES or not -size < displacement:
            return []
        entry = start + struct.unpack_from('<I', alternate)[0] - linked
        index = bisect.bisect_right(bodies, [entry, len(retail)+1])-1
        if index < 0:
            return []
        a, b = bodies[index]
        text = a-start, b-start
        if not a <= entry < b or [current+a-start, current+b-start] not in bodies:
            return []
        header = sibling_factory_header(alternate, linked, text)
        parent = sibling_factory_header(original, old_base, text)
        if not header or not parent or header[:2] != parent[:2]:
            return []
        edits = relocated_factory_tail(original, alternate, old_base, linked, text)
        if not edits or (reference is not None and reference != (header, displacement, edits)):
            return []
        reference = header, displacement, edits
        variants.append((start, original, alternate, old_base, linked, text))
    spans = []
    for start, original, alternate, old_base, linked, text in variants:
        first, stop = text[1], length-11
        if control:
            part = alternate[first:stop]
            for i in range(1, min(513, len(part))):
                rotated = alternate[:first]+part[i:]+part[:i]+alternate[stop:]
                if relocated_factory_tail(original, rotated, old_base, linked, text):
                    raise ValueError('shifted data still matches a relocated factory')
        spans.extend(([start+first, start+stop], [start+stop+1, start+length]))
    return spans


def empty_floor_spawn_spans(retail, ordinary, fill, *, control=False):
    """Derive the empty slot before the 39 authenticated one-sector spawn reads."""
    block = scene_read_spans.SECTOR_BYTES
    pages = C.merge(ordinary)
    if len(pages) != 1:
        return []
    first, end = pages[0]
    start = first-block
    if start < 0 or first % block or end-first != 39*block or end > len(retail):
        return []
    # src/dungeon/level/generate.c:1174-1185 copies 32 bytes, 32 more, then the track byte.
    # src/dungeon/item/spawn_floor_monster_from_table.c:83-99 returns on a zero species.
    pool = retail[first+32:first+64]
    if (len(set(pool)) != 8 or any(not 1 <= species < 58 for species in pool)
            or C.subtract([[start+65, first]], fill)):
        return []
    for at in range(first, first+5*block, block):
        if (retail[at+32:at+64] != pool or not set(retail[at:at+32:2]) <= set(pool)
                or not all(1 <= level <= 5 for level in retail[at+1:at+32:2])):
            return []
    empty = bytes((0, 1))*16 + pool + retail[first+64:first+65]
    if retail[start:start+65] != empty:
        return []
    if control:
        rng = random.Random(39)
        for _ in range(512):
            if bytes(rng.sample(empty[:32], 32)) == empty[:32]:
                raise ValueError('shuffled empty floor still matches all sixteen slots')
    return [[start, start+65]]


def header_page_size(retail, at):
    """Recognize a compressed image following a one-entry directory."""
    source = retail[at:at+8192]
    try:
        pixels, size = decode(source, 8192)
    except ValueError:
        result = unpack_tree_page(source)
        if result is None:
            return None
        pixels, size = result
        pack = pack_tree_page
    else:
        pack = encode
    if (len(pixels) not in (672, 5760, 8192) or not 128 <= size < len(pixels)
            or pack(pixels) != source[:size]):
        return None
    return size


def single_page_headers(retail, *, control=False):
    """Sector starts with a page count of one and a single offset to the next byte."""
    block = scene_read_spans.SECTOR_BYTES
    pages = {}
    for at in range(0, len(retail)-16, block):
        count, offset = struct.unpack_from('<II', retail, at+8)
        if count != 1 or offset != 8+4*(1+count):
            continue
        size = header_page_size(retail, at+offset)
        if size is not None:
            pages[at] = (at+offset+size+block-1)//block * block
    spans = []
    for start in sorted(set(pages)-set(pages.values())):
        at = start
        group = []
        while at in pages:
            group.append(at)
            at = pages[at]
        if len(group) < 4 or sum(any(retail[pos:pos+8]) for pos in group) > 1:
            continue
        for pos in group:
            # Exclude both leading words of an exceptional nonzero prefix.
            skip = 8 if any(retail[pos:pos+8]) else 0
            spans.append([pos+skip, pos+16])
            if control:
                for shift in range(1, 513):
                    if header_page_size(retail, pos+16+shift) is not None:
                        raise ValueError('shifted single-page source reproduced')
    return spans


def linked_dispatch_spans(retail, code, assets, rows):
    """Rebuild dispatch words in a seventh image from six separately verified copies."""
    sector = scene_read_spans.SECTOR_BYTES
    stride = 12*sector
    text = set(map(tuple, C.merge(code)))
    assets = C.merge(assets)
    names = {row['foff']: row.get('true_name') for row in rows
             if row['container'] == 'dungeon' and row.get('foff') is not None}
    spans = []
    for low, high in sorted(text):
        start = low//sector*sector
        if (low-start < 4 or (low | high) & 3 or high+40 > start+stride or start+7*stride > len(retail)
                or not all((low+i*stride, high+i*stride) in text for i in range(1, 7))):
            continue
        # Each initial pointer addresses the first compiled function.
        bases = [struct.unpack_from('<I', retail, start+i*stride)[0] for i in range(7)]
        if (not all(names.get(low+i*stride) == f'func_{v:08X}' for i, v in enumerate(bases))
                or not all(v == bases[0]-i*stride for i, v in enumerate(bases))):
            continue
        words = [v for v, in struct.iter_unpack('<I', retail[high:start+stride])]
        first = None
        for index, value in enumerate(words+[None]):
            if value == 0:
                continue
            if value is not None and bases[0] <= value < bases[0]+high-low:
                if first is None:
                    first = index
                last = index
                continue
            if first is None:
                continue
            local = words[first:last+1]
            a, b = high+4*first, high+4*(last+1)
            first = None
            if len(set(local)-{0}) < 10 or any(C.subtract([[a+i*stride, b+i*stride]], assets) for i in range(6)):
                continue
            for i, base in enumerate(bases):
                linked = [v-i*stride if v else 0 for v in local]
                if (any(v and names.get(low+i*stride+v-base) != f'func_{v:08X}' for v in linked)
                        or struct.pack(f'<{len(local)}I', *linked) != retail[a+i*stride:b+i*stride]):
                    break
            else:
                spans.append([a+6*stride, b+6*stride])
    return spans


def sequence_end(data, start, limit):
    """Return the end of a version-one sequence with complete, balanced channel events."""
    if (start+15 > limit or not data.startswith(b'pQES', start)
            or struct.unpack_from('>IH', data, start+4) != (1, 480)
            or not any(data[start+10:start+13]) or data[start+13:start+15] != bytes((4, 2))):
        return None
    pos = start+15
    status = 0
    programs = set()
    notes = Counter()
    played = 0
    while pos < limit:
        # Variable-length delta time, then a status byte or a continuation of the previous status.
        for _ in range(4):
            if pos >= limit:
                return None
            pos += 1
            if data[pos-1] < 128:
                break
        else:
            return None
        if pos >= limit:
            return None
        if data[pos] >= 128:
            status = data[pos]
            pos += 1
        if status == 255:
            if (pos+2 > limit or data[pos:pos+2] != bytes((47, 0)) or any(notes.values())
                    or played < 64 or len(programs) < 4):
                return None
            return pos+2
        event, channel = status >> 4, status & 15
        width = 1 if event == 12 else 2
        if event not in (9, 11, 12, 14) or pos+width > limit or max(data[pos:pos+width]) >= 128:
            return None
        if event == 12:
            programs.add(channel)
        if event == 9:
            key = channel, data[pos]
            sounding = data[pos+1] != 0
            played += sounding
            notes[key] += 1 if sounding else -1
            if channel not in programs or notes[key] < 0:
                return None
        pos += width
    return None


def sequence_padding_spans(retail, assets, *, control=False):
    """Rebuild alignment immediately after two indexed sequences."""
    block = scene_read_spans.SECTOR_BYTES
    spans = []
    for start in range(0, len(retail)-80, block):
        first, second = struct.unpack_from('<II', retail, start)
        if (first != 64 or not first+16 < second < len(retail)-start-16 or second % 4
                or any(retail[start+8:start+first])):
            continue
        # Both offsets are relative to byte 16 of the sector.
        a, b = start+16+first, start+16+second
        if sequence_end(retail, a, b) != b or C.subtract([[a, b]], assets):
            continue
        end = sequence_end(retail, b, min(b+0x40000, len(retail)))
        if end is None or C.subtract([[b, end]], assets):
            continue
        aligned = (end+3) & ~3
        if aligned > end and retail[end:aligned] == bytes(aligned-end):
            if control:
                for lo, hi in ((a, b), (b, end)):
                    header = retail[lo:lo+15]
                    events = retail[lo+15:hi]
                    for shift in range(1, min(513, len(events))):
                        trial = header+events[shift:]+events[:shift]
                        if sequence_end(trial, 0, len(trial)) is not None:
                            raise ValueError('rotated sequence events still parse')
            spans.append([end, aligned])
    return spans


def ability_label_end(retail, starts, boundary):
    """Check the direct fullwidth strings up to the next compiled instruction."""
    if not starts:
        raise ValueError('no ability text references')
    for start, stop in zip(starts, starts[1:]+[boundary]):
        end = retail.find(b'\0', start, stop)
        if (not 0 <= start < end < stop <= len(retail) or start % 4 or (end+4) & ~3 != stop
                or any(retail[end:stop])):
            raise ValueError('bad ability text boundary')
        # src/dungeon/item/message/expand_text_control_codes.c:14-48 takes a pair
        # for a high lead byte and stops on zero outside table mode.
        text = retail[start:end]
        if (len(text) % 2 or min(text[::2]) < 128 or len(text.decode('shift_jis'))*2 != len(text)):
            raise ValueError('bad ability glyph')
    return end


def ability_label_spans(root, retail, code, rows):
    """Resolve the status names passed to the control-code expander."""
    names = name_inputs.table(root / 'config/names.tsv')

    def reader(name, size, digest):
        symbol = names[name]
        placed = [r for r in rows if r['container'] == 'dungeon' and r.get('true_name') == symbol]
        if len(placed) != 1:
            raise ValueError(f'missing unique Dungeon placement for {name}')
        a, b = C.extent(placed[0])
        scene_read_spans.check_reader(retail[a:b], size, digest, name)
        return a, int(symbol.removeprefix('func_'), 16), retail[a:b]

    # src/dungeon/fusion/build_actor_talent_name_list.c:17-145
    start, address, text = reader('build_actor_talent_name_list', 1452,
                                  'ddc3dbe93a8d57d7209bda267a662feb0dfe74850db8aac7ef8b28cf27d5ae49')
    _, expand, _ = reader('expand_text_control_codes', 192,
                          'cdebb2ef0a15004e2c9dec4f926ac5ec2c9d807c425b86c15985c3e3244b91f4')
    delta = start-address
    first = int(names['quick_ability_text'][2:], 16)
    last = int(names['attack_down_resist_ability_text'][2:], 16)
    labels = sorted(local_data_refs(text, first, last+1)[9])
    call = struct.pack('<I', (3 << 26) | (expand >> 2 & 0x3ffffff))
    if (len(labels) != 20 or labels[0] != first or labels[-1] != last
            or text.count(call) < len(labels)):
        raise ValueError('unexpected linked ability labels')
    boundary = min((a for a, _ in code if a > last+delta), default=-1)
    end = ability_label_end(retail, [v+delta for v in labels], boundary)
    # Include only the final terminator and its word alignment.
    return [[end, boundary]]


def unpack_tree_page(stream):
    """Decode a single 8 KiB page with byte flags and one- or two-byte references."""
    pixels = bytearray()
    pos = 0
    while pos < len(stream):
        flags = stream[pos]
        pos += 1
        for bit in range(8):
            if pos == len(stream):
                return None
            first = stream[pos]
            pos += 1
            if not flags & (1 << bit):
                if len(pixels) == 8192:
                    return None
                pixels.append(first)
                continue
            if first == 255:
                return (bytes(pixels), pos) if len(pixels) == 8192 else None
            if first < 128:
                if pos == len(stream):
                    return None
                length = 3 + (first >> 2)
                back = ((first & 3) << 8) | stream[pos]
                pos += 1
            elif first < 192:
                length = 2 + ((first >> 4) & 3)
                back = 1 + (first & 15)
            else:
                return None
            if not 1 <= back <= min(len(pixels), 990) or len(pixels)+length > 8192:
                return None
            for _ in range(length):
                pixels.append(pixels[-back])
    return None


def tree_page_matches(page):
    """Sliding binary search trees of 34-byte keys, one tree per first byte.

    The 1,024-byte ring holds 990 history bytes and the lookahead. Near the
    end of the page the lookahead still contains old bytes. Choose the match
    before clipping its length. Only ties on the search path prefer proximity.
    """
    if len(page) != 8192:
        raise ValueError('expected one 8 KiB page')
    buf = page + page[-1024:-990]
    roots = [None] * 256
    left, right, parent = {}, {}, {}

    def replace(old, new):
        node = parent.pop(old)
        if node is None:
            roots[buf[old]] = new
        elif left[node] == old:
            left[node] = new
        else:
            right[node] = new
        if new is not None:
            parent[new] = node

    def remove(old):
        if old not in parent:
            return
        if left[old] is None or right[old] is None:
            replace(old, right[old] if left[old] is None else left[old])
            return
        # With two children the predecessor becomes the new subtree root.
        node = left[old]
        if right[node] is not None:
            while right[node] is not None:
                node = right[node]
            replace(node, left[node])
            left[node] = left[old]
            parent[left[node]] = node
        right[node] = right[old]
        parent[right[node]] = node
        replace(old, node)

    def insert(i):
        node = roots[buf[i]]
        left[i] = right[i] = None
        if node is None:
            roots[buf[i]] = i
            parent[i] = None
            return 1, 0
        best, back = 1, 0
        while True:
            n = 1
            while n < 34 and buf[i+n] == buf[node+n]:
                n += 1
            if n > best or (n == best and i-node < back):
                best, back = n, i-node
            if n == 34:
                # Retain the newest instance of a complete key.
                replace(node, i)
                left[i], right[i] = left[node], right[node]
                for child in (left[i], right[i]):
                    if child is not None:
                        parent[child] = i
                break
            branch = left if buf[i+n] < buf[node+n] else right
            if branch[node] is None:
                branch[node] = i
                parent[i] = node
                break
            node = branch[node]
        return best, back

    cursor = 0
    for i in range(len(page)):
        remove(i-991)
        length, back = insert(i)
        if i == cursor:
            length = min(length, len(page)-i)
            if length == 1 or (length == 2 and back > 16):
                length, back = 1, 0
            yield i, length, back
            cursor += length
    yield len(page), 0, 0


def pack_tree_page(page):
    out = bytearray()
    for j, (i, n, back) in enumerate(tree_page_matches(page)):
        if j % 8 == 0:
            flag = len(out)
            out.append(0)
        if n == 1:
            out.append(page[i])
            continue
        out[flag] |= 1 << (j % 8)
        if n == 0:
            out.append(255)
        elif n <= 5 and back <= 16:
            out.append(128 | ((n-2) << 4) | (back-1))
        else:
            out.extend((((n-3) << 2) | (back >> 8), back & 255))
    return bytes(out)


def tree_page_spans(retail):
    """Require a complete re-encoding from pixels alone, including all tie choices."""
    spans = []
    for start in range(0, len(retail)-16, scene_read_spans.SECTOR_BYTES):
        if struct.unpack_from('<II', retail, start+8) != (1, 16):
            continue
        pos = start+16
        result = unpack_tree_page(retail[pos:pos+8192])
        if result is None:
            continue
        pixels, size = result
        if 128 <= size < len(pixels) and pack_tree_page(pixels) == retail[pos:pos+size]:
            spans.append([pos, pos+size])
    return spans


def local_data_refs(text, first, end):
    """Recover local constant references from LUI and its use in compiled text."""
    refs = defaultdict(set)
    words = [w for w, in struct.iter_unpack('<I', text)]
    for i, word in enumerate(words):
        if word >> 21 != 15 << 5:
            continue
        reg = word >> 16 & 31
        if reg == 0:
            continue
        for j in range(i+1, min(i+9, len(words))):
            use = words[j]
            op, source, dest = use >> 26, use >> 21 & 31, use >> 16 & 31
            if source == reg and op in (9, 33, 36, 41):
                address = ((word & 65535) << 16) + (use & 32767) - (use & 32768)
                if first <= address < end:
                    refs[op].add(address)
                    # A sprite source is installed by storing the pointer at +8.
                    if (op == 9 and dest and j+1 < len(words) and words[j+1] >> 26 == 43
                            and words[j+1] & 0x1fffff == dest << 16 | 8):
                        refs['source'].add(address)
            if (op == 0 and (use >> 11 & 31) == reg) or (op not in (0, 40, 41, 43) and dest == reg):
                break
    return refs


def effect_part(data, pos):
    flags, code, x, y, page, clut, u, v, w, h = SPRITE_PART.unpack_from(data, pos)
    return (flags in (0xc0, 0xc2) and code == 0x2c and 0 < page < 512
            and 0x7d00 <= clut < 0x8000 and u % 8 == v % 8 == 0 and u+w <= 256 and v+h <= 256
            and all(0 < n <= 64 and (n == 31 or n % 8 == 0) for n in (w, h))
            and -w <= x < 0 and -h <= y < 0)


def effect_sprite_tail(data, address, refs, retail):
    """Verify all texture commands, referenced fields and animation destinations."""
    part = SPRITE_PART.size
    row = SPRITE_FRAME.size
    if len(data) in (part, part+1):
        return (address in refs['source'] and effect_part(data, 0)
                and (len(data) == part or (address+part in refs[36] and data[-1] == 0)))
    if len(data) == 5*part+2:
        # Five sources and a signed halfword counter accessed by LH and SH.
        slots = {address+i*part for i in range(5)}
        counter = address + 5*part
        return (address in refs[9] and len(slots & refs[9]) >= 4 and refs[9] <= slots
                and counter in refs[33] and counter in refs[41] and not any(data[-2:])
                and all(effect_part(data, i*part) for i in range(5)))
    if len(data) == 8*part+14*row:
        # The second loop reuses four frames from the middle of the first.
        table = address + 8*part
        if table+9*row not in refs[9] or not refs[9] <= {table, table+9*row}:
            return False
        for i in range(8):
            if not effect_part(data, i*part):
                return False
            if data[i*part:i*part+8] != data[:8] or data[i*part+10:i*part+12] != data[10:12]:
                return False
            if data[i*part+8] != data[8]+32*(i%4) or data[i*part+9] != data[9]+32*(i//4):
                return False
        frames = [(2, 2, address+i*part) for i in range(8)]
        expected = frames + [(0, 1, table)] + frames[1:5] + [(0, 1, table+9*row)]
        return list(SPRITE_FRAME.iter_unpack(data[8*part:])) == expected
    if len(data) != part+17*row or not effect_part(data, 0):
        return False
    table = address+part
    if address not in refs['source'] or table not in refs[9]:
        return False
    # This sequence plays the resident animation backwards.
    if SPRITE_FRAME.unpack_from(data, part+16*row) != (0, 0, table):
        return False
    frames = list(SPRITE_FRAME.iter_unpack(data[part:-row]))[::-1]
    first = frames[0][2]
    if frames != [(2, 2, first+i*part) for i in range(16)]:
        return False
    pos = first - scene_read_spans.DUNGEON_ENGINE_DELTA
    if not 0 <= pos <= len(retail)-16*part or not all(effect_part(retail, pos+i*part) for i in range(16)):
        return False
    forward = b''.join(SPRITE_FRAME.pack(*frame) for frame in frames)
    start = retail.find(forward)
    if not 0 <= start <= len(retail)-len(forward)-row:
        return False
    return SPRITE_FRAME.unpack_from(retail, start+len(forward)) == (
        0, 0, start+scene_read_spans.DUNGEON_ENGINE_DELTA)


def effect_sprite_spans(retail, code, fill, *, control=False, structural=None):
    """Bind the data between each linked spell body and the generated sector suffix."""
    scene = scene_read_spans
    size = scene.SPELL_MODULE_SECTORS * scene.SECTOR_BYTES
    origin = (scene.SPELL_MODULE_FIRST_LBA-0x3016) * scene.SECTOR_BYTES
    pos, count = scene.SPELL_RESOURCE_IDS
    limit = max(retail[pos:pos+count], default=0)
    bodies = C.merge(code)
    starts = sorted(a for a, _ in fill)
    rng = random.Random(0)
    spans = []
    for i in range(limit+1):
        start = origin + i*size
        if start+size > len(retail):
            break
        entry = start + struct.unpack_from('<I', retail, start)[0] - scene.SPELL_MODULE_BASE
        j = bisect.bisect_right(bodies, [entry, len(retail)+1])-1
        if j < 0 or entry % 4:
            continue
        low, first = bodies[j]
        if not start < low <= entry < first < start+size or (first-low) % 4:
            continue
        k = bisect.bisect_left(starts, first)
        if k == len(starts) or not first < starts[k] <= start+size:
            continue
        end = starts[k]
        address = scene.SPELL_MODULE_BASE+first-start
        refs = local_data_refs(retail[low:first], address, address+end-first)
        payload = retail[first:end]
        if not effect_sprite_tail(payload, address, refs, retail):
            continue
        if control:
            shuffled = bytearray(payload)
            for _ in range(512):
                rng.shuffle(shuffled)
                if effect_sprite_tail(shuffled, address, refs, retail):
                    raise ValueError('shuffled spell data still fits linked sprite records')
        if len(payload) == 5 * SPRITE_PART.size + 2:
            for offset in range(0, 5 * SPRITE_PART.size, SPRITE_PART.size):
                if address + offset in refs[9]:
                    spans.append([first+offset, first+offset+SPRITE_PART.size])
                elif structural is not None:
                    structural.append([first+offset, first+offset+SPRITE_PART.size])
            spans.append([end-2, end])
        else:
            spans.append([first, end])
    return C.merge(spans)


def familiar_spell_entry(data, start, bodies, prefixes, registry, code):
    """Check a loader entry against a C function, including a native unit's read-only prefix."""
    scene = scene_read_spans
    entry, = struct.unpack_from('<I', data)
    offset = entry - scene.SPELL_MODULE_BASE
    if not 4 <= offset < len(data) or offset % 4:
        raise ValueError('familiar spell pointer outside module')
    prefix = prefixes.get(start + offset)
    if prefix is None:
        body = bodies.get(start + offset)
        if not scene.registered_body_matches(body, entry, start + offset, len(data) - offset):
            raise ValueError('familiar spell function differs from registered body')
    else:
        # body_offset is measured from the start of the registered unit, not a second entry.
        body = registry.get(prefix['id'])
        if ((prefix['foff'], prefix['vma'], prefix['body_offset'], prefix['function'])
                != (start, scene.SPELL_MODULE_BASE, offset, f'func_{entry:08X}')
                or not scene.registered_body_matches(body, scene.SPELL_MODULE_BASE, start, len(data))
                or prefix['size'] != body['size'] or body['size'] <= offset):
            raise ValueError('familiar spell entry differs from native body offset')
        # Optional alignment and switch tables. Every case must land in compiled text of this bank.
        for at in range(4, offset, 4):
            address, = struct.unpack_from('<I', data, at)
            if not address and at % 8 == 4:
                continue
            case = address - scene.SPELL_MODULE_BASE
            if (case % 4 or not offset <= case < len(data)
                    or C.subtract([[start + case, start + case + 4]], code)):
                raise ValueError('familiar spell switch target outside compiled text')
    if C.subtract([[start + offset, body['foff'] + body['size']]], code):
        raise ValueError('familiar spell body lacks compiled text')


def checked_familiar_spells(root, retail, executable, classes, registry):
    """Authenticate the familiar routes and check additional 12-sector transfers from the disc."""
    scene = scene_read_spans
    read = scene.executable_reader(executable)

    def extent(container, at, size):
        if container != 'dungeon':
            raise ValueError('unexpected familiar spell container')
        return retail[at:at + size]

    # Reuse the existing dispatcher, handler, charging, elemental, command and equipment proofs.
    alternate = extent('dungeon', *scene.SPELL_RESOURCE_IDS)
    scene.check_resource_descriptor_packer(executable)
    scene.magic_ball_spell_entries(executable, extent, alternate_ids=alternate)
    for name, (at, size, digest) in scene.SPELL_MODULE_READERS.items():
        scene.check_reader(retail[at:at + size], size, digest, name)
    for name, at, size, digest in (
            ('init_monster_from_stats', 0x80042640, 208,
             '5e8aae091142fef326ef2184b914e9b065a14bf27b9b71133f7e7ded8a3abc50'),
            ('apply_entity_effects', 0x80041e70, 1080,
             'dc824d527fde80c8ec592c283fda81824bf5ce5619902bb5145d5a4fc98c65db'),
            ('apply_actor_template_and_direction', 0x800423c0, 288,
             '3c0e626c7726e3423ae168690741371f01bb58e645dff5bcdca071a598d1914f')):
        scene.check_reader(read(at, size), size, digest, name)
    for name, at, size, digest in (
            ('dispatch_selected_item_use', 0xafdd8, 384,
             '95b60465f8b7ac541e4cc4531c805d2b13b15e641437aa2651f2c28a4de02685'),
            ('update_player_egg_hatching', 0xd1364, 3248,
             'c6ceeec4d83b992aba2e033e5b3fd668ce27980df49f4b1be96adc20a04d36ac')):
        scene.check_reader(retail[at:at + size], size, digest, name)

    # The type-2 fixed slot used by the egg path. Check the factory and action 0x12 dispatch.
    # src/dungeon/player/update_player_egg_hatching.c:305-331 passes a null template.
    _, base, at = normal_geometry(1, 6)
    bank = retail[at:at + 12 * scene.SECTOR_BYTES]
    scene.check_reader(bank, 12 * scene.SECTOR_BYTES,
                       '2692d943180960a6acb89041220f6762ed76bd3a153362def90ba21955192f1a',
                       'Hikewne factory, movement, actions and caster')
    if (struct.unpack_from('<I', bank)[0] != base + 0x3b0
            or struct.unpack_from('<I', bank, 0x3968 + 4 * 0x12)[0] != base + 0x2248):
        raise ValueError('invalid Hikewne factory or casting action')
    items, handlers = scene.dungeon_item_tables(read, extent, scene.MAGIC_BALL_CATEGORY, scene.MAGIC_BALL_ACTION_SLOT)
    banks = familiar_spell_banks(items, handlers, alternate, read(0x8006d168 + 24, 24))
    modules = json.loads((root / 'config/overlays/modules.json').read_text())['modules']
    prefixes = {m['foff'] + m['body_offset']: m for module in modules if module['container'] == 'dungeon'
                for m in module['members'] if m.get('body_offset')}
    bodies = {r['foff']: r for r in registry.values()
              if r['container'] == 'dungeon' and r.get('foff') is not None and r.get('row_kind') != 'data'}
    spans = []
    volume = scene.VOLUMES['dungeon']
    with scene.Disc(Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')) as disc:
        first, length = disc.locate(volume)
        size = scene.SPELL_MODULE_SECTORS * scene.SECTOR_BYTES
        for number in sorted(banks):
            lba = scene.SPELL_MODULE_FIRST_LBA + scene.SPELL_MODULE_SECTORS * number
            start = (lba - first) * scene.SECTOR_BYTES
            if length != len(retail) or not 0 <= start <= length - size:
                raise ValueError('familiar spell outside Dungeon')
            span = [start, start + size]
            if not C.subtract([span], classes.get(scene.SPELL_MODULE_READ, [])):
                continue
            data = disc.slice(volume, start, size)
            if data != retail[start:start + size]:
                raise ValueError('familiar spell module differs from extracted container')
            code = C.intersection([span], classes['c_text'])
            familiar_spell_entry(data, start, bodies, prefixes, registry, code)
            spans.append(span)
    return C.merge(spans)


def status_portrait_spans(retail, first_lba, boundary, codes, textures):
    """Parse the status portraits up to the next independent image list.

    src/engine/menu/monster_status_portrait_cache.c:11-41,65-90 makes one-sector requests.
    src/town/shop/stat_display.c:256-289 uploads the rectangle and, for nonzero slots, one palette.
    """
    sector = scene_read_spans.SECTOR_BYTES
    player_start = (0x42db - first_lba) * sector
    species_base = (0x42e6 - first_lba) * sector
    if (sorted(codes) != list(range(12)) or player_start + len(codes) * sector != species_base + sector
            or not 0 <= player_start < species_base + sector < boundary <= len(retail) or boundary % sector):
        raise ValueError('invalid status portrait sector bounds or player codes')
    if len(textures) != 4:
        raise ValueError('expected four status portrait slots')
    for texture in textures:
        flags, code, _, _, page, clut, u, v, width, height = SPRITE_PART.unpack(texture)
        x = ((page << 6) & 0x3c0) + (u >> 2)
        y = ((page << 4) & 0x100) + v
        if (flags & 0xa0 != 0x80 or code != 0x2c or (width, height) != (32, 32) or u % 4
                or x + (width >> 2) > 1024 or y + height > 512 or clut >> 6 >= 512):
            raise ValueError('invalid status portrait texture')
    pixels = 0x200  # 32 by 32 pixels, four bits per pixel. Also the callback's palette offset.
    spans = []
    for code in codes:
        start = player_start + code * sector
        if not any(retail[start:start + pixels]):
            raise ValueError('empty player portrait')
        spans.append([start, start + pixels])

    # The species catalog is a physical sequence, independent of which actors are present.
    # Values 0..2 select the three rows (src/engine/menu/display_icons.c:18-30,33-42, priority 3 maps to 0).
    for start in range(species_base + sector, boundary, sector):
        species = (start - species_base) // sector
        if species not in sprite_read_spans.NORMAL_SPECIES or not any(retail[start:start + pixels]):
            raise ValueError('invalid species portrait')
        end = start + pixels + 3 * 32
        for row in range(start + pixels, end, 32):
            if retail[row:row + 2] != bytes(2) or not any(retail[row:row + 32]):
                raise ValueError('invalid species portrait palette')
        spans.append([start, end])
    return C.merge(spans)


def checked_status_portraits(root, disc_root, retail, executable, lists):
    """Resolve the four status templates from the reproduced menu image and the resident player mapping."""
    menu = next((i for i in decoded_images.manifests(root) if i['image'] == 'dungeon/menu_cache'), None)
    if menu is None:
        return []
    image, _ = decoded_images.reproduce(disc_root, menu)
    units = {fn['name']: unit for unit in menu['units'] for fn in unit.get('functions', [])}
    for name in ('get_status_slot_sprite_commands', 'fill_cd_read_descriptor', 'set_monster_status_cd_read_target',
                 'get_monster_status_species_code', 'queue_monster_status_reload', 'complete_display_transfer'):
        if name not in units:
            raise ValueError(f'missing decoded status portrait reader {name}')
    binding = units['get_status_slot_sprite_commands']['bindings']['shop_monster_type_sprite_commands']
    table = decoded_images.number(binding) - decoded_images.number(menu['address'])
    if not 0 <= table <= len(image) - 16 or table % 4:
        raise ValueError('status portrait pointer table is outside the decoded menu')
    read = scene_read_spans.executable_reader(executable)
    for name, address, size, digest in (
            *scene_read_spans.CD_TRANSFER_READERS,
            ('select_mapped_object_status_code', 0x80049e88, 164,
             '8f16f0b868fbbcfc6d7441204296197bd259ced0b4395087c4bd900299ce81f0'),
            ('get_low_flag_priority and get_actor_element_priority', 0x80049944, 120,
             'b7329ba95d0c0fdc590678d7468f5c58b77ed3bfd6f81c85320fbf3d98348dbd')):
        scene_read_spans.check_reader(read(address, size), size, digest, name)
    textures = [read(address, SPRITE_PART.size) for address in struct.unpack_from('<4I', image, table)]
    # src/engine/menu/display_icons.c:45-61 searches downward and splits the duplicate query by sign.
    queries = read(0x800712e4, 12)
    if queries[7:9] != bytes((7, 7)) or len(set(queries)) != 11:
        raise ValueError('invalid player portrait query mapping')
    codes = read(0x800712f0, 12)
    with scene_read_spans.Disc(Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')) as disc:
        volume = scene_read_spans.VOLUMES['dungeon']
        lba, size = disc.locate(volume)
        first = (0x42db - lba) * scene_read_spans.SECTOR_BYTES
        boundary = min((start for start, _, _, _ in lists if start > first), default=0)
        spans = status_portrait_spans(retail, lba, boundary, codes, textures)
        if size != len(retail) or disc.slice(volume, first, boundary - first) != retail[first:boundary]:
            raise ValueError('status portrait sectors differ from the extracted container')
    return spans


class CardProgram:
    """Resolve references in MAIN's separately linked developer card program."""

    def __init__(self, retail, image, rows, names):
        self.first, self.end = C.extent(image)
        self.delta = image['vma'] - self.first
        if image['container'] != 'main' or not 0 <= self.first < self.end <= len(retail):
            raise ValueError('bad card program placement')
        self.data, self.names = retail, names
        self.rows = {r['foff']: r for r in rows if r['container'] == 'main' and r.get('foff') is not None
                     and self.first <= r['foff'] < self.end}

    def offset(self, address, size):
        pos = address - self.delta
        if size <= 0 or not self.first <= pos <= self.end - size:
            raise ValueError('reference outside card program')
        return pos

    def reader(self, name, size, digest):
        symbol = name if name.startswith('func_') else self.names[name]
        pos = self.offset(int(symbol.removeprefix('func_'), 16), size)
        row = self.rows.get(pos)
        if not row or row.get('true_name') != symbol or row['size'] != size:
            raise ValueError(f'bad placement for {name}')
        code = self.data[pos:pos+size]
        scene_read_spans.check_reader(code, size, digest, name)
        return code

    def source(self, code, at, size, label=None, *, op=9):
        """LUI and signed immediate in the same register, including a signed low half."""
        high, low = struct.unpack_from('<II', code, at)
        reg = high >> 16 & 31
        if not reg or high >> 21 != 15 << 5 or low >> 16 != (op << 10 | reg << 5 | reg):
            raise ValueError('bad card source address pair')
        address = ((high & 65535) << 16) + (low & 32767) - (low & 32768)
        if label and address != int(self.names[label].removeprefix('D_'), 16):
            raise ValueError(f'card source differs from {label}')
        return self.offset(address, size)


    def named(self, label, size=1):
        return self.offset(int(self.names[label].removeprefix('D_'), 16), size)

    def string(self, start, limit):
        """Find a C string within a fixed buffer without crossing the linked image."""
        end = self.data.find(b'\0', start, min(start+limit, self.end))
        if not self.first <= start <= end or start % 4:
            raise ValueError('unaligned or unterminated card string')
        return self.data[start:end]


class CardStrings:
    """Keep the bounded strings separate from the padding between references."""

    def __init__(self, card):
        self.card = card
        self.reads = {}
        self.padding = []

    def aligned(self, starts, stop, limit):
        values = []
        for a, b in zip(starts, starts[1:] + [stop]):
            value = self.card.string(a, limit)
            end = a+len(value)+1
            if (end+3) & ~3 != b or any(self.card.data[end:b]):
                raise ValueError('bad card string alignment')
            self.reads[a] = [a, end]
            if end < b:
                self.padding.append([end, b])
            values.append(value)
        return values

    def spans(self, fields, opaque, structural, *, fixed=(), unused=()):
        """A variable string is opaque through its terminator, even if its format is known."""
        if structural is not None:
            structural.extend(self.padding)
            structural.extend(self.reads[pos] for pos in unused)
        for pos, span in self.reads.items():
            if pos not in unused:
                fields.append(span)
                if opaque is not None and pos not in fixed:
                    opaque.append(span)
        return C.merge(fields)


def card_file_spans(card, *, opaque=None, structural=None):
    """Bound the device paths, numbered suffixes and diagnostic formats."""
    strings = CardStrings(card)
    # src/frontend/card/card_dev_build_slot_path.c:12-18 and
    # src/frontend/card/service/count_dev_card_entries_matching_search_path.c:16-22
    build = card.reader('card_dev_build_slot_path', 124,
                        '4db2b1d3e935890b1b2164d79766481646aebf49db0693d23969a8f9bd58e261')
    search = card.reader('count_entries_for_selected_card_path', 156,
                         'c0825afb6225699dddba804fc53b45893ea7ce711f1c3bb654a952113a45f885')
    paths = card.source(build, 0x1c, 8, 'dev_card_paths')
    prefix = card.source(build, 0x3c, 13, 'dev_card_save_file_prefix')
    if paths != card.source(search, 0x20, 8) or paths+8 != prefix:
        raise ValueError('conflicting card devices')
    devices = [card.offset(v, 6) for v in struct.unpack_from('<2I', card.data, paths)]
    wildcard = card.source(search, 0x40, 2, 'dev_card_directory_wildcard')
    # src/frontend/card/card_dev_write_save_via_temporary_path.c:13-18 uses index 5.
    temp = card.reader('card_dev_write_save_via_temporary_path', 208,
                       'fee0afa69b9a69b35b2a4884dd5ea68f4ae486e36f3e7ec37e032a5c18cd52fa')
    count = 1 + struct.unpack_from('<H', temp, 0x38)[0]
    table = card.named('dev_card_slot_names', 4*count)
    if (count != 6 or indexed_card_load(card, build, 0x50, 35, 4*count) != table
            or not re.fullmatch(rb'[A-Z]{6}-[0-9]{5}', strings.aligned([prefix], table, 32)[0])):
        raise ValueError('invalid card path suffix table')
    slots = [card.offset(v, 3) for v in struct.unpack_from('<6I', card.data, table)]

    # src/frontend/card/service/card_dev_format_card_and_wait.c:20-33
    # src/frontend/card/card_dev_print_status.c:10-13
    # src/frontend/card/card_dev_store_save_xor_checksum.c:21-24
    operation = card.reader('card_dev_format_card_and_wait', 196,
                            'd2f5b78c83da51bd3bb110399bebca8cfbf6ff4b5e1abc762608a3784b2ce5e7')
    status = card.reader('card_dev_print_status', 168,
                         'e4354850fee028b2674cbb3dc41edaceae7e7d5671644f865c9368cb7ba0f714')
    store = card.reader('card_dev_store_save_xor_checksum', 84,
                        'cfe374f450747b9068b90cec00d17a9d6b6f0c6f3a7bccf9ee95e2c692360e50')
    counter = card.source(operation, 0x80, 4, 'card_counter_label')
    checksum = card.source(store, 0x2c, 4, 'checksum_trace_format')
    ordered = devices[::-1] + [wildcard, counter] + slots[::-1]
    values = strings.aligned(ordered, checksum, 32)
    if (not all(re.fullmatch(rb'[a-z]{2}[0-1]0:', v) for v in values[:2])
            or values[0][:2] != values[1][:2] or int(values[0][2:4]) - int(values[1][2:4]) != 10
            or values[2] != b'*' or not re.fullmatch(rb'[a-z]{3}', values[3])
            or not re.fullmatch(rb'[A-Z]{3}', values[4])
            or values[5:][::-1] != [f'{i:02}'.encode() for i in range(count-1)]
            or any(len(path)+12+len(slot)+1 > 32 for path in values[:2] for slot in values[4:])):
        raise ValueError('invalid card labels, device or slot names')
    for start, following, kinds in (
            (card.source(operation, 0x78, 4, 'card_decimal_format'), 'card_first_flg_label', b'sd'),
            (card.source(status, 0x28, 4, 'dev_card_operation_state_format'), 'dev_card_event_mode_format', b'd'),
            (checksum, 'saved_checksum_label', b'sx')):
        stop = card.named(following)
        fmt, = strings.aligned([start], stop, 32)
        if (not fmt.endswith(b'\n') or any(not 32 <= x < 127 for x in fmt[:-1])
                or fmt.count(b'%') != len(kinds) or b''.join(re.findall(rb'%([a-z])', fmt)) != kinds):
            raise ValueError('invalid card diagnostic format')
    return strings.spans([[paths, prefix], [table, table+4*count]], opaque, structural,
                         fixed=[wildcard, *slots[:-1]])


def indexed_card_load(card, code, at, op, size):
    """Resolve the base of an indexed LBU or LW through the assembler temporary."""
    high, add, load = struct.unpack_from('<III', code, at)
    if (high >> 16 != 0x3c01 or add & ~0x1f0000 != 0x200821 or not add & 0x1f0000
            or load >> 21 != op << 5 | 1):
        raise ValueError('bad indexed card load')
    return card.offset(((high & 65535) << 16) + (load & 32767) - (load & 32768), size)


def card_layout_rows(rows, values):
    """Check byte widths, row bounds, empty items and repeated choice labels."""
    common = None
    for row, (width, height, choices, selected) in enumerate(rows):
        lines = values[4*row:4*row+4]
        if (len(lines) != 4 or not lines[0] or not 1 <= height <= 4 or any(lines[height:])
                or not 0 < width <= 32 or max(map(len, lines)) != 2*width
                or choices not in (0, 2) or selected >= max(1, choices)):
            return False
        for i, value in enumerate(lines):
            if choices and i == height-1:
                # src/frontend/card/find_text_word_bounds.c skips spaces, then takes pairs.
                words = value.split()
                if len(words) != choices or (common is not None and common != words):
                    return False
                common = words
            elif b' ' in value:
                return False
    return common is not None


def card_dialogue_spans(card, *, control=False, opaque=None, structural=None):
    """Relate the dialog layouts to the parallel table of four strings per row."""
    # src/frontend/card/message/card_dev_build_message_window_packets.c
    draw = card.reader('card_dev_build_message_window_packets', 412,
                       'c0b321fd0eee2f548dc0e03a09657fdc0a300065d5c8fb606bf0486c874b9ff1')
    ids = card.source(draw, 8, 4, 'card_dialog_frame_flags')
    quad = card.source(draw, 0xe0, 24)
    layout = indexed_card_load(card, draw, 0x40, 36, 4)
    if layout != card.named('card_dev_dialog_layouts') or indexed_card_load(card, draw, 0x68, 36, 1) != layout+1:
        raise ValueError('displaced card layout dimensions')
    # src/frontend/card/message/card_dev_position_dialog_text.c
    display = card.reader('card_dev_position_dialog_text', 244,
                          'a32cbbffdb099f85262445da71c601a9eeb85b1c7c7ed0277b6e58b8af1cb30c')
    items = card.source(display, 0x18, 16, 'card_layout_text_items')
    # src/frontend/card/card_dev_update_message_choice_highlight.c:12-17 and src/frontend/card/message/initialize_card_dialog_layout_and_input.c:16-20
    last = card.reader('card_dev_update_message_choice_highlight', 172, '8e3663024c790b00df0a4ea275213241b14d7c480c7479e93347a9bab6d8b613')
    init = card.reader('func_80402F04', 128, '5b0363195901c77cff29b4b6188a1fdd5b09f92c5dac0352c99f4235079ba105')
    if (card.source(last, 0x50, 16) != items or indexed_card_load(card, last, 0x20, 36, 1) != layout+1
            or indexed_card_load(card, last, 0x2c, 36, 1) != layout+2
            or indexed_card_load(card, init, 0x30, 36, 1) != layout+3):
        raise ValueError('displaced card choice or selection')
    data = card.data
    if (layout % 4 or not ids+4 <= layout < items < quad or 4*(items-layout) != quad-items
            or data[ids:ids+4] != bytes(range(4))):
        raise ValueError('bad card layout table extents')
    command, colour, size, *others = struct.unpack_from('<6I', data, quad)
    if (command != 0x38 << 8 or not 0 < colour < 1 << 24 or not all(c == colour for c in others)
            or size & 65535 or not size >> 24 or not size >> 16 & 255):
        raise ValueError('invalid card layout command template')
    pointers = [card.offset(v, 1) for v, in struct.iter_unpack('<I', data[items:quad])]
    starts = sorted(set(pointers))
    text = CardStrings(card)
    strings = text.aligned(starts, ids, 65)
    for value in strings:
        if any(len(word.decode('shift_jis'))*2 != len(word) for word in value.split(b' ')):
            raise ValueError('invalid card double-byte text')
    rows = list(struct.iter_unpack('<4B', data[layout:items]))
    lookup = dict(zip(starts, strings))
    values = [lookup[pos] for pos in pointers]
    if not card_layout_rows(rows, values):
        raise ValueError('card dialogue disagrees with its dimensions')
    if control:
        rng = random.Random(4)
        for _ in range(512):
            if card_layout_rows(rows, rng.sample(values, len(values))):
                raise ValueError('shuffled text still fits dialog layouts')
    if opaque is not None:
        # The copied quad has two nonzero dimensions. For choices the
        # initial selection can vary. Other rows can include empty lines.
        opaque.append([quad+10, quad+12])
        for i, (_, _, choices, _) in enumerate(rows):
            pos = layout + 4*i
            if choices:
                opaque.append([pos+3, pos+4])
            elif not values[4*i+3]:
                opaque.append([pos+1, pos+2])
    return text.spans([[ids, ids+4], [layout, quad+24]], opaque, structural)


def card_glyph_count(value):
    """Validate the double-byte labels and the controls present in the detail text."""
    i = count = 0
    while i < len(value):
        c = value[i]
        if c in (10, 32):
            i += 1
        elif c == 9 and value[i+1:i+2].isdigit():
            i += 2
        elif c >= 128 and i+2 <= len(value) and len(value[i:i+2].decode('shift_jis')) == 1:
            count += 1
            i += 2
        else:
            raise ValueError('invalid card label or control')
    return count


def card_label_spans(card, *, control=False, structural=None, opaque=None):
    """Resolve the developer command panel, slot labels and detail text."""
    # src/frontend/card/card_dev_bind_row_labels.c:13-19
    bind = card.reader('card_dev_bind_row_labels', 116,
                       'd6a5e64a1b3769d168e7ef41e848907b8dac00cb44ea783e3eaa0425d4d31855')
    labels = card.source(bind, 0x18, 16, 'card_dev_command_panel_row_label_pointers')

    text = CardStrings(card)

    def strings(table, count, more, stop):
        starts = [card.offset(v, 1) for v in struct.unpack_from(f'<{count}I', card.data, table)]
        starts = starts[::-1]+more
        end = card.named(stop)
        return starts, text.aligned(starts, end, 64)

    _, commands = strings(labels, 4, [], 'card_options_assert_format')
    # Under src/frontend/card/, card_dev_layout_title_entries.c:13-15,
    # card_dev_layout_selected_slot_entries.c:23-24 and card_dev_layout_dungeon_save_badge.c:17-18.
    title = card.reader('card_dev_layout_title_entries', 200,
                        'bcd413cbe9967f5f966186314279f3604adc0bc9605af0ab542d0414a6ba50bf')
    titles = indexed_card_load(card, title, 0x30, 35, 8)
    selected = card.reader('card_dev_layout_occupied_slot_entries', 332,
                           '904b938d4040f9e52975ee60a7d188fa3d3100354dc4ce4b7dabe0a0d56d5d57')
    option = card.reader('card_dev_layout_dungeon_save_badge', 176,
                         '56b1526bd2163201a6d61493cf49f3d38b0123e107726b015dabbf40b573b34a')
    before = [card.source(selected, 0x68, 3), card.source(option, 0x20, 7, 'card_dev_slot_option_text')]
    slot, lines = strings(titles, 2, before, 'card_window_slot_assert_format')

    # src/frontend/card/card_build_selected_slot_details.c:44-64,83-88,108-115
    info = card.reader('card_build_selected_slot_details', 1280,
                       '9a1a19453978de75de8145a91b2c8231840cdad46ca27b3ed61678192c34abe3')
    count = card.reader('card_dev_build_remaining_saves_text', 328,
                        '833ccd6375044d1ddbb96b92f63e9e57d7cca8dd092f5beabe57a88313d40597')
    a = card.source(info, 0x34, 1, 'card_slot_title_separator_text')
    b = card.source(info, 0x78, 42)
    prefixes = card.source(info, 0x13c, 8, 'card_slot_extra_detail_prefix_strings', op=35)
    icons = card.source(info, 0x43c, 44, 'card_slot_status_icon_payloads')
    suffix = card.source(info, 0x17c, 1, 'card_slot_extra_detail_suffix_text')
    separator = card.source(info, 0x278, 1, 'card_dev_play_time_separator_text')
    footer = card.source(info, 0x400, 3, op=33)
    # src/frontend/card/card_dev_build_remaining_saves_text.c:25-40
    lead = card.source(count, 0x5c, 5, 'card_dev_remaining_saves_lead_message', op=35)
    if (prefixes+8 != icons or card.source(info, 0x408, 1, op=32) != footer+2
            or card.source(count, 0x64, 1, op=32) != lead+4):
        raise ValueError('card text copy extents disagree')
    remaining = [card.source(count, 0x34, 1, 'card_dev_low_blocks_top_message'),
                 card.source(count, 0x44, 1, 'card_dev_low_blocks_bottom_message'), lead,
                 card.source(count, 0x9c, 1, 'card_dev_remaining_saves_suffix_text')]
    tail, parts = strings(prefixes, 2, [suffix, separator, footer]+remaining, 'card_info_assert_format')
    intro, detail = text.aligned([a, b], tail[0], 64)
    # The slot builder selects the first prefix. Both pointer targets form a
    # contiguous pair between the end of the detail copy and the suffix.
    if (not all(map(card_glyph_count, commands)) or lines[0] or not all(map(card_glyph_count, lines[1:]))
            or not card_glyph_count(intro) or not card_glyph_count(detail) or len(detail) != 41
            or not all(map(card_glyph_count, parts[:3]+parts[5:])) or parts[3] != b' '
            or len(parts[4]) != 2 or not parts[4].isdigit() or len(parts[-2]) != 4
            or parts[0][-2:] != parts[1][-2:]):
        raise ValueError('invalid slot labels or detail strings')
    if control:
        rng = random.Random(42)
        for _ in range(512):
            try:
                valid = all(card_glyph_count(bytes(rng.sample(v, len(v)))) for v in parts[:3]+[detail])
            except ValueError:
                continue
            if valid:
                raise ValueError('shuffled card labels still decode')
    return text.spans([[titles, titles+8]], opaque, structural,
                      fixed=[slot[0], separator], unused=[tail[0]])


def card_entry_order(data, start, last):
    """Both zero-based and one-based lists end with their upper bound."""
    entries = data[start:start+last+1]
    for base in (0, 1):
        count = last-base+1
        if (len(entries) >= count and entries[count-1] == last
                and sorted(entries[:count]) == list(range(base, last+1))):
            return count
    return 0


def card_order_spans(card, *, control=False):
    """Require the same relationship in every binding to the common panel routine."""
    tables = {}
    wrappers = set()
    for pos, row in card.rows.items():
        if row['size'] != 40:
            continue
        code = card.data[pos:pos+40]
        # Leave only the linked LUI/ADDIU pair and the delay-slot immediate variable.
        fixed = code[:8]+code[16:20]+code[22:]
        call, argument = struct.unpack_from('<II', code, 16)
        if call != (3 << 26 | (0x80047358 >> 2 & 0x3ffffff)):
            continue
        wrappers.add(bytes(fixed))
        last = argument & 65535
        if not 4 <= last < 32 or code[10] != 5 or argument >> 16 != 0x2406:
            raise ValueError('invalid card binding limit or register')
        at = card.source(code, 8, last+1)
        if at % 4 or at in tables:
            raise ValueError('bad card panel list placement')
        tables[at] = last
    if len(wrappers) != 1 or len(tables) != 7 or len(set(tables.values())) != 6:
        raise ValueError('incomplete panel bindings')
    spans = []
    for at, last in sorted(tables.items()):
        length = card_entry_order(card.data, at, last)
        if not length or (spans and at < spans[-1][1]):
            raise ValueError('invalid or overlapping panel order')
        spans.append([at, at+length])
    if control:
        for shift in range(1, 513):
            if all(card_entry_order(card.data, pos+shift, n) for pos, n in tables.items()):
                raise ValueError('shifted card panel lists still match all seven limits')
    return spans


def card_packet_spans(card):
    """The three background builders copy the same three fields to packet offsets 8, 12 and 4."""
    # In src/frontend/card/, card_background_init_prims.c:11-18,
    # card_background_init_overlay_prims.c:10-18 and card_background_init_selected_prims.c:14-22.
    packets = []
    for name, size, digest in (
            ('card_background_init_prims', 104, 'c581670619ee546596352270b6094bf34c7fe908d8e107440ecd85639fdf85a7'),
            ('card_background_init_overlay_prims', 112, '83314c536be5d40e1c26e47a35007b27be00e077d145903f87da759a7be23f50'),
            ('card_background_init_selected_prims', 112, '0e2bdb8071604376cceb542e43e603bc5e90d371a64ebd294cc214774064b5d7')):
        code = card.reader(name, size, digest)
        first = card.source(code, 8, 4, op=35)
        second = card.source(code, 0x24 if not packets else 0x20, 4, op=35)
        third = card.source(code, 0x18, 4, op=35)
        if (first % 4 or second != first+4 or third != first+8
                or packets and first != packets[-1]+12):
            raise ValueError('bad background packet references')
        packets.append(first)
    a, b, c = struct.unpack_from('<III', card.data, packets[0])
    d, e, f = struct.unpack_from('<III', card.data, packets[1])
    if (a & 255 or a >> 16 & 255 != a >> 24 or c >> 24 or not c or b or e
            or not d >> 16 or d & 65535 or not f or f >> 24
            or (d, e, f) != struct.unpack_from('<III', card.data, packets[2])):
        raise ValueError('bad background packet values')
    # src/frontend/card/card_background_build_border_packets.c:15-27
    border = card.reader('card_background_build_border_packets', 180,
                         '7a64837bd6816d771d12ffe9beae6e6f8913bdc86285715dbe9b2c1c0b593c48')
    tags = indexed_card_load(card, border, 0x68, 36, 4)
    if tags != card.named('card_background_border_packet_tag_bytes') or card.data[tags:tags+4] != bytes(range(4)):
        raise ValueError('bad border packet indices')
    return [[packets[0], packets[-1]+12], [tags, tags+4]]


def card_entry_spans(card):
    """Re-derive the leading word from the linked group of three compiled mode adapters."""
    def call(name):
        target = int(card.names[name].removeprefix('func_'), 16)
        return (3 << 26) | (target >> 2 & 0x3ffffff)

    calls = (call('card_dev_init'), call('card_dev_create_or_reset_chooser'))
    adapters = []
    for at, row in sorted(card.rows.items()):
        if row['size'] != 64:
            continue
        code = card.data[at:at+64]
        if len(code) != 64:
            continue
        words = struct.unpack('<16I', code)
        if (words[6], words[9]) != calls:
            continue
        adapters.append((at, code[:40]+code[44:], words[10]))
    if (len(adapters) != 3 or len({bytes(fixed) for _, fixed, _ in adapters}) != 1
            or [arg for _, _, arg in adapters] != [0x24050001, 0x24050002, 0x2821]):
        raise ValueError('bad card mode selectors')
    # The display modes are one, two and the default. Only the delay slots differ.
    entry = adapters[0][0]
    for i, name in enumerate((
            'card_dev_open_normal_save_chooser', 'card_dev_open_dungeon_save_chooser', 'card_dev_open_file_management_chooser')):
        symbol = card.names[name]
        pos = entry+64*i
        if (adapters[i][0] != pos or card.rows[pos].get('true_name') != symbol
                or int(symbol.removeprefix('func_'), 16) != pos+card.delta):
            raise ValueError('misplaced card mode adapter')
    if card.data[card.first:card.first+4] != struct.pack('<I', entry+card.delta):
        raise ValueError('card image does not start with the linked mode entry')
    return [[card.first, card.first+4]]


def card_cursor_spans(card, *, control=False):
    """Check the paired cursor streams and all their linked texture parts."""
    # src/frontend/card/card_dev_refresh_slot_pair_display.c:21-42 indexes these three pairs.
    code = card.reader('card_dev_refresh_slot_pair_display', 312,
                       'ff3a6395741781a4b43b7ade2402428ef120eb92067ea873da1b48e66031be4c')
    layout = card.source(code, 0x18, 4, 'card_dev_slot_pair_row_mapping')
    table = card.source(code, 0x24, 16, 'card_dev_paired_choice_data')
    data = card.data
    if table != layout+4 or sorted((data[layout:layout+2], data[layout+2:table])) != [bytes([0, 1]), bytes([1, 0])]:
        raise ValueError('bad cursor selection matrix')
    low, high, still, moving = struct.unpack_from('<4I', data, table)
    if low != 0x404040 or high != 2*low or still != int(card.names['card_dev_choice_cursor_data'][2:], 16):
        raise ValueError('bad choice display settings')
    # src/frontend/card/menu/card_dev_init_slot_pair.c:10-13 passes these two pairs to
    # src/frontend/card/card_dev_set_paired_choice_animations.c:14-28. Both slots test selected then enabled.
    setup = card.reader('card_dev_init_slot_pair', 80,
                        '9312f6245154c81231964e6594fb70c746c459f0c04d2e31654e225eafd33f5a')
    card.reader('card_dev_set_paired_choice_animations', 228,
                '02358654d7fa726f8e20572c6f202ec6cabbfec3b999dec48913897c15786fbe')
    enabled = card.source(setup, 0x1c, 8, 'card_dev_initial_slot_enabled_flags')
    selected = card.source(setup, 0x24, 8, 'card_dev_initial_slot_update_flags')
    if (enabled != table+16 or selected != enabled+8
            or struct.unpack_from('<4I', data, enabled) != (0, 0, 1, 1)):
        raise ValueError('bad initial card cursor flags')
    step = SPRITE_FRAME.size
    first = card.offset(moving, 9*step)
    next_ = card.offset(still, 2*step)
    if (first % 4 or first+9*step != next_ or not (next_+2*step <= layout or selected+8 <= first)):
        raise ValueError('invalid cursor stream placement')
    # src/engine/graphics/advance_timed_tagged_stream.c:20-42 advances on tag 2 and jumps on 0 or 1.
    frames = list(SPRITE_FRAME.iter_unpack(data[first:next_+2*step]))
    base = frames[0][2]
    parts = card.offset(base, 8*SPRITE_PART.size)
    if parts % 4 or parts < max(next_+2*step, selected+8):
        raise ValueError('invalid cursor texture placement')
    ordered = [(ticks, 2, base+i*SPRITE_PART.size) for i, ticks in enumerate((6, 4, 2, 4)*2)]
    if frames != ordered + [(0, 1, moving), (2, 2, base), (0, 0, still)]:
        raise ValueError('broken cursor animation')
    cells = set()
    for i in range(8):
        flags, kind, x, y, page, clut, u, v, w, h = SPRITE_PART.unpack_from(data, parts+i*SPRITE_PART.size)
        if not i:
            page0, palette = page, clut
        if (flags != 0xc0 or kind != 0x2c or not 0 < page0 < 256 or page not in (page0, page0+1)
                or not 0x7d00 <= clut < 0x8000 or clut != palette or 2*x+w != 64 or y != 24
                or h != 64 or w not in (32, 48) or u % 16 or u+w > 128 or v not in (128, 192)):
            raise ValueError('bad cursor texture part')
        for col in range(u, u+w, 16):
            cell = (page, col, v)
            if cell in cells:
                raise ValueError('overlapping cursor texture parts')
            cells.add(cell)
    if control:
        rng = random.Random(8)
        for _ in range(512):
            if rng.sample(frames[:8], 8) == ordered:
                raise ValueError('shuffled cursor frames retained their texture order')
    return [[first, next_+2*step], [layout, selected+8]]


def card_header_spans(card, *, opaque=None):
    """src/frontend/card/save/init_save_header_buffer.c:11-21 copies both templates."""
    code = card.reader('init_save_header_buffer', 440,
                       '04614a22045355618c90372c0054bce5e89da0d0420f00e134641fefeba8821a')
    start = card.source(code, 0x1c, 512, 'card_dev_save_header_template')
    title = card.source(code, 0xc0, 39, 'card_dev_save_title_template')
    header = card.data[start:start+512]
    name = card.data[title:title+39]
    # A single double-byte character, reserved space, and three primary colours.
    # Each 16 by 16 frame uses only its own four-bit palette index.
    if (struct.unpack_from('<I', header)[0] != 0x03134353 or len(header[4:6].decode('shift_jis')) != 1
            or any(header[6:96]) or any(header[102:128]) or name[38] or 0 in name[:38]
            or len(name[:38].decode('shift_jis')) != 19):
        raise ValueError('bad developer card title or header')
    for i in range(3):
        if (struct.unpack_from('<H', header, 96+2*i)[0] != 31 << (5*i)
                or header[128+128*i:256+128*i] != bytes([17*i])*128):
            raise ValueError('bad developer card icon')
    if opaque is not None:
        opaque.extend([[title, title+38], [start+4, start+6]])
    return [[title, title+39], [start, start+512]]


STATE_SIZE = 0x6000
STATE_FIELDS_END = 0x5c84
STATE_MAP_RECT = struct.pack('<6H', 0xd5, 0x38, 0x6b, 0x70, 0x100, 0x78)


def matching_state_fields(left, right, start, end, *, control=False):
    """Compare aligned bytes of two separately recognized Town layouts.

    A template is almost all zero. Even a shifted template can agree at 99%
    of offsets. Require at least as many *nonzero* agreements as differences,
    with at least 32 distinct shared nonzero values.
    """
    left, right = left[start:end], right[start:end]
    occupied = [(i, x) for i, x in enumerate(left) if x]

    def matches(other):
        common = [x for i, x in occupied if other[i] == x]
        # Each remaining occupied position already costs one difference.
        if 2 * len(common) < len(occupied) or len(set(common)) < 32:
            return []
        edits = [i for i, (x, y) in enumerate(zip(left, other, strict=True)) if x != y]
        if len(edits) > min(len(common), len(left) // 20):
            return []
        return [[start + a + 1, start + b] for a, b in zip([-1, *edits], [*edits, len(left)]) if b > a + 1]

    spans = matches(right)
    if control and spans and any(matches(right[i:] + right[:i]) for i in range(1, 513)):
        raise ValueError('shifted Town state still matches its neighbor')
    return spans


def town_state_spans(images, start, end, fields, *, control, structural=None):
    """Pair consecutive images in order. A final odd image uses its predecessor."""
    spans = []
    paired = set()
    for base in sorted(images):
        if base in paired:
            continue
        if base + STATE_SIZE in images:
            other = base + STATE_SIZE
            members = (base, other)
            paired.add(other)
        elif base - STATE_SIZE in images:
            other = base - STATE_SIZE
            members = (base,)
        else:
            continue
        # A fixed neighbor is a useful control, never an alternate owner
        # when an individual field fails its check.
        matches = matching_state_fields(images[base], images[other], start, end, control=control)
        for pos in members:
            local = []
            spans.extend([pos + a, pos + b] for a, b in fields(images[pos], structural=local))
            if structural is not None:
                structural.extend([pos + a, pos + b] for a, b in matches + local)
    return C.merge(spans)


def town_repeated_fields(data):
    """Locate internal repetitions for the structural report only."""
    floor, = struct.unpack_from('<I', data, 0x2d60)
    if floor <= 40 and data[0x2d0c:0x2d5c] == data[0x2d60:0x2db0]:
        # The preceding word can differ even when the rest of the copy is intact.
        first = 0x2d08 if data[0x2d08:0x2d0c] == data[0x2d5c:0x2d60] else 0x2d0c
        yield first, 0x2d5c
        yield first + 84, 0x2db0
    # src/engine/script/vm/script_set_speaker_resource_and_fallback.c:13-19 stores the
    # same value in bytes 2 and 3. The other two bytes are independent.
    if data[0x35c6:0x3608:4] == data[0x35c7:0x3608:4]:
        for i in range(0x35c6, 0x3608, 4):
            yield i, i+2
    # src/town/map/build_land_building.c:10-37 pushes the new pending ID
    # ahead of the previous one. apply_building_pending_updates.c:28-34
    # copies both bytes once the pending slots have been promoted.
    current, pending = data[0x3608:0x360a], data[0x360a:0x360c]
    if any(v and (v < 4 or 37 <= v <= 41 or v >= 67) for v in current + pending):
        return
    # Determine which rule applies before looking for a match. A pending
    # building can have a cleared predecessor, so equality alone would
    # also accept replacing its ID with zero.
    updates = [v for v in data[0x33a5:0x33e8:2] if 4 <= v < 67 and not 37 <= v <= 41]
    if not updates and current == pending:
        yield 0x3608, 0x360c
    elif updates == [pending[0]] and pending[1] == current[0]:
        yield 0x3608, 0x3609
        yield 0x360a, 0x360c


def state_snapshot_links(data, carried, stored):
    """Check the species fields of 84-byte snapshots against both four-byte inventory tables."""
    species = data[0x2f0 + 19:0x980:84]
    # The carried records use the flag index or the physical item index throughout an image.
    active = [(i, value) for i, value in enumerate(species) if value]
    if active != sorted((slot, v) for _, slot, v in carried) and active != [(i, v) for i, _, v in carried]:
        return False
    # src/town/system/refresh_familiar_snapshots.c:24-29 indexes the separate 64-slot roster.
    return all(data[0xa80 + slot * 84 + 19] == value for slot, value in stored)


def state_image(data, *, control=None):
    """Identify a GameState image by its internal cross-references, independent of save validity."""
    if len(data) != STATE_SIZE or not data.startswith(STATE_MAP_RECT, 0x3630):
        return False
    # src/engine/runtime/reset_money_and_view_defaults.c:17-22 sets the viewport. The log and text ring follow.
    length, = struct.unpack_from('<H', data, 0x3716)
    log, = struct.unpack_from('<I', data, 0x371c)
    next_text, = struct.unpack_from('<I', data, 0x5c80)
    if (log % 4 or not 0x80010000 <= log <= 0x80010000 + STATE_FIELDS_END - 0x2000
            or length > 4096 or next_text >= 64):
        return False
    for field in (0x20c, 0x238):
        if not 0 < data.find(b'\0', field, field + 16) - field < 16:
            return False
    # src/engine/town/return_slotted_familiars_to_town.c:12-31 walks the null-terminated pointer list.
    items = {0x80010000 + j for j in range(0x248, 0x298, 4) if data[j]}
    pointers = struct.unpack_from('<21I', data, 0x29c)
    if (pointers[len(items)] or set(pointers[:len(items)]) != items
            or any(p and p not in items for p in pointers)):
        return False
    if any(not 1 <= data[j + 1] <= 19 for j in range(0x248, 0x298, 4) if data[j]):
        return False
    carried = [(i, data[j + 3] & 31, data[j]) for i, j in enumerate(range(0x248, 0x298, 4)) if data[j + 1] == 19]
    if sorted(slot for _, slot, _ in carried) != list(range(len(carried))):
        return False
    stored = [(data[j + 3] & 63, data[j]) for j in range(0x980, 0xa80, 4) if data[j + 1] == 19]
    if any(not 0 < species < 58 for species in [v for _, _, v in carried] + [v for _, v in stored]):
        return False
    if len(set(slot for slot, _ in stored)) != len(stored):
        return False
    if any(data[:0x200]):
        # CardSaveImage layout. The prefix describes three frames and three 8 KiB blocks.
        player = data[0x20c:data.index(b'\0', 0x20c)]
        title_end = data.find(b'\0', 4, 0x60)
        if (struct.unpack_from('<I', data)[0] != 0x03134353 or title_end <= 4 or player not in data[4:title_end]
                or struct.unpack_from('<I', data, 0x200)[0] != 1 or data[96:98] != bytes(2) or not any(data[98:128])
                or not all(any(data[j:j+128]) for j in range(128, 512, 128))
                or struct.unpack_from('<HH', data, 0x208) not in ((0, 0), (1, 1)) or not carried):
            return False
    else:
        # The headerless templates have an empty inventory and a complete indexed roster.
        if (items or len(stored) < 2 or [slot for slot, _ in stored] != list(range(len(stored)))
                or sorted(value for _, value in stored) != list(range(1, len(stored) + 1))):
            return False
    if not state_snapshot_links(data, carried, stored):
        return False
    if control is not None:
        # Hold inventory and header fixed. Sample just the relevant positions of a random
        # permutation of 32-bit words in each array (species is byte 3 of word 4).
        changed = bytearray(data)
        for _ in range(512):
            for a, b in ((0x2f0, 0x980), (0xa80, 0x1f80)):
                order = control.sample(range(a + 3, b, 4), (b - a) // 84)
                changed[a+19:b:84] = bytes(data[i] for i in order)
            if state_snapshot_links(changed, carried, stored):
                raise ValueError('shuffled state snapshots still agree with inventory')
    return True


def town_carry_fields(data, *, structural=None):
    """Check the earlier carry layout by its index lists and species links.

    Compare src/dungeon/player/item/snapshot_inventory_and_familiars.c.
    Here the player occupies 80 bytes and the twenty familiars 136 each.
    """
    if structural is not None and data[0x20c:0x21c] == data[0x21c8:0x21d8]:
        structural.extend([[0x20c, 0x21c], [0x21c8, 0x21d8]])
    items = list(struct.iter_unpack('4B', data[0x21e4:0x2234]))
    used = [i for i, item in enumerate(items) if item[0]]
    order = data[0x2234:0x2248]
    if (not used or sorted(order[:len(used)]) != used or order[len(used):] != b'\xff' * (20-len(used))
            or data[0x2248:0x225c] != bytes(range(20))
            or any(bool(item) != bool(kind) or kind > 19 for item, kind, _, _ in items)):
        return
    linked = sorted((flags & 31, item) for item, kind, _, flags in items if kind == 19)
    species = data[0x225c+19:0x2cfc:136]
    if not linked or linked != [(i, value) for i, value in enumerate(species) if value]:
        return
    # The permutation and the consecutive indices have field rules.
    # Equality with a second inventory or snapshot cannot authenticate either.
    yield 0x2234, 0x225c
    if structural is None:
        return
    if data[0x248:0x298] == data[0x21e4:0x2234]:
        structural.extend([[0x248, 0x298], [0x21e4, 0x2234]])
    for i, (item, kind, _, _) in enumerate(items):
        pos = 0x21e4 + 4*i
        if not item and not any(data[pos:pos+4]):
            structural.append([pos, pos+4])
        if kind == 19:
            structural.extend([[pos, pos+2], [pos+3, pos+4]])
        record = 0x225c + 136*i
        snapshot = 0x2f0 + 84*i
        if species[i] and data[record:record+0x48] == data[snapshot:snapshot+0x48]:
            structural.extend([[record, record+0x48], [snapshot, snapshot+0x48]])
        else:
            structural.append([record+19, record+20])


def town_storage_sequence(left, right):
    """Two headerless roster images continue a single enumeration of item keys.

    src/town/shop/item/find_stored_item.c compares subtype and kind.
    The four-byte slots here have zero amount and flags and a cleared suffix.
    """
    subtype = kind = 0
    for data in (left, right):
        if any(data[:0x200]):
            return False
        if kind and data[0x1f81] != kind:
            return False  # The second page continues the last category of the first.
        count = 0
        for pos in range(0x1f80, 0x2080, 4):
            item, category, amount, flags = data[pos:pos+4]
            if not item:
                if any(data[pos:0x2080]):
                    return False
                break
            if amount or flags or not 1 <= category < 19:
                return False
            if category != kind:
                if category <= kind or (not kind and category != 1):
                    return False
                subtype, kind = 0, category
            if item != subtype + 1:
                return False
            subtype = item
            count += 1
        if count < 20:
            return False
    return True


def town_action_fields(data):
    """Recognize counted action sequences, including remnants past the cursor.

    src/dungeon/action_log/append_packed_action_record.c:35-65 packs three object
    bits into the action tag. Identical tags coalesce until the count hits 127.
    Restrict this to the first three repeatable actions (8, 16 and 24).
    """
    start = 0x3720
    for pos in range(start, 0x5720 + 2, 2):
        if pos < 0x5720 and 1 <= data[pos] <= 127 and 8 <= data[pos+1] < 32:
            continue
        if pos - start >= 16 * 2 and all(data[i] == 127 or data[i+1] != data[i+3]
                                         for i in range(start, pos-2, 2)):
            yield start, pos
        start = pos + 2


def town_image_fields(data, *, structural=None):
    """Count fixed fields and the pointer permutation in a validated image."""
    if any(data[:0x200]):
        yield 0, 4
        yield 0x200, 0x204
        if structural is not None:
            structural.extend([[4, data.index(b'\0', 4) + 1], [0x60, 0x200], [0x208, 0x20c]])
    elif structural is not None:
        structural.append([0, 0x200])
    # Each active pointer is determined by the occupied slots and the
    # remaining pointers. The reader stops at the first null.
    end = 0x29c + 4 * struct.unpack_from('<21I', data, 0x29c).index(0)
    if end > 0x29c:
        yield 0x29c, end
    yield from town_carry_fields(data, structural=structural)
    yield 0x3630, 0x363c
    if structural is None:
        return
    for pos in (0x20c, 0x238):
        structural.append([pos, data.index(b'\0', pos) + 1])
    structural.append([end, 0x2f0])
    for start, stop in ((0x248, 0x298), (0x980, 0xa80)):
        for pos in range(start, stop, 4):
            structural.append([pos if start == 0x248 else pos+1, pos+2])
            if data[pos+1] == 19:
                structural.extend([[pos, pos+2], [pos+3, pos+4]])
                if start == 0x980:
                    species = 0xa80 + (data[pos+3] & 63) * 84 + 19
                    structural.append([species, species+1])
    structural.extend([i, i+1] for i in range(0x2f0+19, 0x980, 84))
    for start, stop in ((0x2f0, 0x980), (0xa80, 0x1f80)):
        tails = range(start+80, stop, 84)
        if all(data[i:i+4] == data[i+4:i+8] for i in tails):
            structural.extend([i, i+8] for i in tails)
    structural.extend(town_repeated_fields(data))
    structural.extend([[0x3716, 0x3718], [0x371c, 0x3720], [0x5c80, STATE_FIELDS_END]])
    structural.extend(town_action_fields(data))


def state_image_spans(retail, *, dungeon_lba=None, control=False, structural=None):
    """Only the Dungeon preset reader supports a whole body."""
    stride = scene_read_spans.SECTOR_BYTES
    randomizer = random.Random(0) if control else None
    images = {j: retail[j:j+STATE_SIZE] for j in range(0, len(retail) - STATE_SIZE + 1, stride)
              if retail.startswith(STATE_MAP_RECT, j + 0x3630)
              and state_image(retail[j:j+STATE_SIZE], control=randomizer)}
    if dungeon_lba is not None:
        # src/dungeon/level/setup.c:197-206 reads 12 sectors per preset.
        presets = [(0x399d + 12*i - dungeon_lba) * stride for i in range(4)]
        return [[a, a + STATE_FIELDS_END] for a in presets if a in images
                and (a + STATE_SIZE in images or a - STATE_SIZE in images)]
    spans = town_state_spans(images, 0x200, STATE_FIELDS_END, town_image_fields,
                             control=control, structural=structural)
    for base, data in images.items():
        if base+STATE_SIZE in images and town_storage_sequence(data, images[base+STATE_SIZE]):
            for a in (base, base+STATE_SIZE):
                # The ordered keys stop at the first vacant slot. Keep
                # cleared amounts, flags and the unused suffix separate.
                spans.extend([i, i+2] for i in range(a+0x1f80, a+0x2080, 4) if retail[i])
                if structural is not None:
                    structural.append([a+0x1f80, a+0x2080])
    return C.merge(spans)


def template_building_slots(records, plots):
    """Possible current and pending IDs for each of the 34 building slots.

    src/town/map/load_building_slot_states.c:15-19 copies the two initial IDs.
    building_animation_and_lots.c:423-447,448-470 tests partners or dimensions.
    apply_building_pending_updates.c:21-26 promotes the pending ID.
    """
    if len(records) != 67 * 32 or len(plots) != 34 * 8:
        raise ValueError('invalid Town building or slot table size')
    options = []
    for pos in range(0, len(plots), 8):
        width, height, _, _, initial, pending = plots[pos+2:pos+8]
        if pending or initial >= 67:
            raise ValueError('invalid initial Town building slot')
        # Follow only reciprocal upgrade links, respecting the separate final slot.
        allowed = {(initial, 0)}
        current = initial
        while current:
            child = records[current * 32 + 7]
            if not 0 < child < 67 or (child, 0) in allowed:
                break
            kind = records[child * 32 + 3]
            if (records[child * 32 + 6] != current or
                    (kind != 16 if pos == 33 * 8 else kind not in (4, 8))):
                break
            allowed.update(((current, child), (child, 0)))
            current = child
        if pos < 33 * 8 and initial >= 0x2d and initial != 0x30:
            for index in range(1, 67):
                if records[index*32+3:index*32+6] == bytes((1, width, height)):
                    allowed.update(((initial, index), (index, 0)))
        options.append(allowed)
    return options


def town_state_template(data, options, *, control=None):
    """Earlier, headerless Town state with a different viewport scale and empty log."""
    if (len(data) != STATE_SIZE or len(options) != 34 or any(data[:0x20c])
            or not data.startswith(STATE_MAP_RECT, 0x3630) or struct.unpack_from('<I', data, 0x363c)[0] != 0x5000
            or any(data[0x2f0:0x2080]) or any(data[0x3710:])):
        return False
    # Two pairs of absent indices inside the otherwise empty carry area
    # must agree with the indicator even if a neighbor has different indices.
    marker, = struct.unpack_from('<I', data, 0x22c)
    if marker not in (0, 1) or any(data[0x220:0x22c]) or any(data[0x230:0x238]):
        return False
    absent = bytes([255 * marker]) * 2
    if (data[0x21dc:0x21de] != absent or data[0x2cfe:0x2d00] != absent
            or any(data[0x2080:0x21dc]) or any(data[0x21de:0x2cfe]) or any(data[0x2d00:0x2d08])):
        return False
    for field in (0x20c, 0x238):
        end = data.find(b'\0', field, field + 16)
        if end <= field:
            return False
        try:
            text = data[field:end].decode('shift_jis')
        except UnicodeDecodeError:
            return False
        if not text.isprintable() or 2 * len(text) != end - field:
            return False
    # The floor word also occurs one 84-byte record earlier in these templates.
    floor, = struct.unpack_from('<I', data, 0x2d60)
    if floor > 40 or data[0x2d0c:0x2d10] != data[0x2d60:0x2d64]:
        return False
    items = set()
    for pos in range(0x248, 0x298, 4):
        if any(data[pos:pos+4]):
            if not data[pos] or not 1 <= data[pos+1] < 19:
                return False
            items.add(0x80010000 + pos)
    pointers = struct.unpack_from('<21I', data, 0x29c)
    if set(pointers[:len(items)]) != items or any(pointers[len(items):]):
        return False
    slots = list(struct.iter_unpack('BB', data[0x33a4:0x33e8]))
    occupied = [index for pair in slots for index in pair if index]
    if len(set(occupied)) != len(occupied):
        return False

    def match():
        return all(slot in valid for slot, valid in zip(slots, options, strict=True))

    if not match():
        return False
    if control is not None:
        for _ in range(512):
            control.shuffle(slots)
            if match():
                raise ValueError('shuffled building slots still fit the Town building tables')
    return True


def template_fields(data, *, options=(), structural=None):
    """Count active pointers, table predictions and fixed viewport fields."""
    count = sum(bool(data[i]) for i in range(0x248, 0x298, 4))
    if count:
        yield 0x29c, 0x29c + 4*count
    if structural is not None:
        for pos in (0x20c, 0x238):
            end = data.index(b'\0', pos)
            structural.append([pos, end+1 if any(data[end:pos+16]) else pos+16])
        # Cleared slots, the carry area, sentinel pairs and repeated
        # floor words help recognize the layout without proving a read.
        structural.extend([[0x220, 0x238], [0x248, 0x298], [0x29c + 4*count, 0x2d08],
                           [0x2d0c, 0x2d10], [0x2d60, 0x2d64]])
        structural.extend(town_repeated_fields(data))
    # Hold the other 67 bytes fixed and predict this one from the plot
    # and upgrade tables. More than one legal building can fit a slot.
    slots = data[0x33a4:0x33e8]
    for i, choices in enumerate(options):
        for field in (0, 1):
            index = 2*i + field
            others = slots[:index] + slots[index+1:]
            allowed = {pair[field] for pair in choices
                       if pair[1-field] == slots[index ^ 1] and (not pair[field] or pair[field] not in others)}
            pos = 0x33a4 + index
            if allowed == {slots[index]}:
                yield pos, pos+1
            elif structural is not None:
                structural.append([pos, pos+1])
    yield 0x3630, 0x3640


def town_state_template_spans(retail, options, *, control=False, structural=None):
    rng = random.Random(0) if control else None
    images = {a: retail[a:a+STATE_SIZE] for a in range(0, len(retail) - STATE_SIZE + 1, scene_read_spans.SECTOR_BYTES)
              if retail.startswith(STATE_MAP_RECT, a + 0x3630)
              and town_state_template(retail[a:a+STATE_SIZE], options, control=rng)}
    fields = partial(template_fields, options=options)
    return town_state_spans(images, 0x20c, 0x3710, fields, control=control, structural=structural)


def exit_object_set(image, address, rank):
    """The transition room's entry_index is a one-based home map index."""
    base = scene_read_spans.TOWN_SCENE_BASE
    start = address - base
    if rank not in (1, 2, 3) or start % 4 or not 0 <= start <= len(image)-16:
        return None
    zero, *tables = struct.unpack_from('<4I', image, start)
    if zero or len(set(tables)) != len(tables):
        return None
    table = tables[rank-1]
    pos = table - base
    if pos % 4 or not 0 <= pos <= len(image)-56:
        return None
    flags, = struct.unpack_from('<I', image, pos)
    if flags != (rank << 24 | 0x800000) or any(image[pos+28:pos+56]):
        return None
    return table


def exit_home_spans(retail, first_lba, read_records):
    """Follow the three maps in town_transition_descriptors to their shared cache."""
    scene = scene_read_spans
    start, end = next(C.extent(row) for row in read_records
                      if row['category'] == scene.TOWN_TRANSITION_SCENE and row['group'] == 1)
    module = retail[start:end]
    results = []
    for rank in range(1, 4):
        binding = cache_record_binding(module, exit_rank=rank)
        if not binding:
            raise ValueError('invalid object-set table for the home transition')
        spans = cache_object_payloads(retail, first_lba, module, *binding, rank, ())
        if len(spans) != 1 or (results and spans != results):
            raise ValueError('home transitions must install the same single cache')
        results = spans
    return results


def cache_record_binding(image, *, exit_rank=None, empty_choice=False):
    """Follow the installed scene's init callback, object-set table and cache origin.

    Check the initializer, the object-set loop through both population calls and the
    masked-key installer against the same C in the Square. Ignore only the indicated
    linked address halves and branch words. Check the table and buffer bindings twice.
    """
    base = scene_read_spans.TOWN_SCENE_BASE

    def linked(start, size, halves, branches, digest):
        if start % 4 or not 0 <= start <= len(image) - size:
            return False
        code = bytearray(image[start:start+size])
        for i in halves:
            code[i:i+2] = bytes(2)
        for i in branches:
            word, = struct.unpack_from('<I', code, i)
            if word >> 26 != (2 if i == 0x130 else 3) or not 0 <= target(start+i) < len(image):
                return False
            code[i:i+4] = bytes(4)
        return hashlib.sha256(code).hexdigest() == digest

    def target(pos):
        return (struct.unpack_from('<I', image, pos)[0] & 0x3ffffff) * 4 - (base & 0xfffffff)

    def address(pos, low=4):
        return (struct.unpack_from('<H', image, pos)[0] << 16) + struct.unpack_from('<h', image, pos+low)[0]

    if len(image) < 12:
        return None
    init = struct.unpack_from('<I', image, 8)[0] - base
    if not linked(init, 132, (12, 16, 20, 36, 48, 52, 56, 60, 68, 80, 88, 92, 100, 104),
                  (32, 40, 64), 'b177f6da63410394576f3ccc903f2bce741b44be3b91bb8ff9f03f97f8524a8f'):
        return None
    # init_object_set_runtime_pointers.c:19-25. The callee stores the object-set
    # base to the very global passed to build_object_set_and_select_lists.
    setter = target(init + 40)
    if setter + 32 > len(image):
        return None
    op = struct.unpack_from('<8I', image, setter)
    if empty_choice:
        # src/town/scene/race_track/init_keima2_scene.c:4-6 installs the table after the service call.
        if not linked(setter, 68, (), (), '1c53152647bc24a9910d89fc061128b35eeb061b800023095a6f89ffc4156393'):
            return None
        table, slot = address(setter + 44), address(setter + 40, 16)
    elif exit_rank is not None:
        # process_history_and_copy_entry_value.c:11-15 indexes the pointer
        # table using the map index stored by init_town_resource_context.
        if not linked(setter, 68, (), (), '01adbcd034204c43a7616a97d8afd820cd34c63d37770d8b2ef6ca1ac5b1fab3'):
            return None
        table = exit_object_set(image, address(setter + 24, 8), exit_rank)
        if table is None:
            return None
        slot = address(setter + 48, 8)
    elif [v >> 16 for v in op[:3]] == [0x3c03, 0x3c02, 0x2442] and op[3] == 0x03e00008 and op[4] >> 16 == 0xac62:
        table, slot = address(setter + 4), address(setter, 16)
    elif [v >> 16 for v in op[1:4]] == [0x3c03, 0x3c02, 0x2442] and op[7] >> 16 == 0xac62:
        table, slot = address(setter + 8), address(setter + 4, 24)
    elif linked(setter, 148, (), (), '3bec7cef065afd6359b7104782ed0e89d4a2c66e82189a81f1de7795f40a21eb'):
        # select_scene_data_table_by_entry_index.c:11-26. Index 37 selects
        # the first of five tables, all written to the same pointer slot.
        table, slot = address(setter + 88, 8), address(setter + 44, 100)
    elif linked(setter, 68, (), (), '3869b5a07f34f7a2dd00d244b97d79b303995d656dd96257b89fe4a0bb9d9fa9'):
        # The paired home layouts both select their third table here.
        table, slot = address(setter + 24, 8), address(setter + 20, 16)
    elif linked(setter, 32, (), (), 'fc2557fad257900d23dbcfac97568fd31578e041e7d8b3b626e64d4603cd3f97'):
        # The first home side room installs both pointers before testing event state.
        table, slot = address(setter + 12, 8), address(setter + 8, 20)
    elif linked(setter, 80, (), (), '3824c46decb6ddd21d852cd543b09c9945b7ad690193264347f114fb225c9507'):
        table, slot = address(setter + 44), address(setter + 40, 20)
    elif linked(setter, 104, (), (), 'bfc280480797a5d5a8a476fceeedd17385df82ba070840d1ffacf8ab3889c9eb'):
        table, slot = address(setter + 80), address(setter + 76, 16)
    else:
        return None
    build = target(init + 64)
    if slot != address(init + 48) or not linked(
            build, 0x158, (0x11c, 0x120), (0xd4, 0x108, 0x124, 0x130, 0x154),
            '502caf93907ccdf9a21573ff5a097c1e6c1067c9b10b702445dfae4469227782'):
        return None
    install = target(build + 0x124)
    if not linked(install, 136, (68, 72), (32,),
                  '3f8c931383e90e15648ada1f78132641eb4463d348a98cc089ca9f37a32d3127'):
        return None
    buffer = address(init + 100)
    headers = address(init + 88)
    early, late = (headers, slot) if exit_rank is not None else (slot, headers)
    if (headers != address(build + 0x11c) or buffer != address(install + 68) + 4
            or not base <= table < early < late < buffer <= base + 0x10000):
        return None
    return table, buffer


def cache_spawn_choice(image, choices, limit):
    """The object set needs a nonempty spawn list before the builder requests a header."""
    base = scene_read_spans.TOWN_SCENE_BASE
    for i in range(choices - base, limit - base - 15, 16):
        predicate, text, spawn, flag = struct.unpack_from('<4I', image, i)
        if (flag > 0xffff or any(addr % 4 or not base <= addr <= base + len(image) - 8
                                for addr in (predicate, text, spawn))):
            return False
        # find_eligible_entry.c skips set flags. get_script_flag_mask.c
        # always returns true for index one, whatever the predicate does.
        if flag == 1:
            continue
        # populate_and_dispatch_entry_records.c:32-54 copies five words and advances
        # past a passive record, including the one with flag 0x80. A callback can
        # leave the output position unchanged, so do not count callback-only lists.
        passive = False
        for j in range(spawn - base, len(image) - 19, 20):
            if image[j+1] == 0x80:
                if passive and not image[j]:
                    return True
                break
            if not image[j]:
                passive = True
        else:
            return False
        if not flag and struct.unpack_from('<II', image, predicate - base) == (0x03e00008, 0x1021):
            break
    return False


def cache_object_payloads(retail, first_lba, image, table, buffer, room, buildings):
    """Check one 28-byte object-set table and the cache records it can install."""
    base = scene_read_spans.TOWN_SCENE_BASE
    if table % 4 or not base <= table < base + len(image):
        return []
    rows = []
    for pos in range(table - base, len(image) - 27, 28):
        flags, _, header, end, choices = struct.unpack_from('<5I', image, pos)
        if not flags:
            break
        if not header:
            continue
        if (header % 4 or not base <= header <= base + len(image) - 8 or choices % 4
                or not base <= choices <= base + len(image) - 16):
            return []
        rows.append((flags, header, end, choices))
    else:
        return []
    if not rows:
        return []
    # The resource number in the first word increases with the CD record ordinal.
    first = min(row[1] for row in rows)
    limits = sorted({table, base + len(image), *(row[3] for row in rows)})
    spans = []
    for flags, header, end, choices in rows:
        bank, group = (flags >> 23) & 1, (flags >> 24) & 63
        if (bank and group != room) or (not bank and (room or group not in buildings)):
            continue
        if not cache_spawn_choice(image, choices, limits[bisect.bisect_right(limits, choices)]):
            continue
        # find_masked_record_and_initialize.c:19-25 replaces the first word.
        # resource.c:105-148 uses the installed byte count.
        zero, lba = struct.unpack_from('<II', image, header - base)
        size = end - buffer + 8
        start = (lba - first_lba) * scene_read_spans.SECTOR_BYTES
        stop = start + size
        aligned = (stop + 2047) & ~2047
        if (zero or (header - first) % 8 or size % 4 or not 16 <= size <= 0x8000
                or not 0 <= start < stop <= aligned <= len(retail)
                or struct.unpack_from('<I', retail, start)[0] != 8 + (header - first) // 8
                or any(retail[stop-8:aligned])):
            continue
        spans.append([start, stop])
    return C.merge(spans)


def town_cache_record_spans(retail, first_lba, read_records, slots):
    """Only start at scene images already verified by the Square and door readers."""
    scene = scene_read_spans
    buildings = {active for options in slots[:33] for active, _ in options if active}
    spans = []
    for row in read_records:
        if row['category'] not in (scene.TOWN_DEFAULT_SCENE, scene.TOWN_DOOR_SCENE):
            continue
        start, end = C.extent(row)
        image = retail[start:end]
        binding = cache_record_binding(image)
        if binding:
            spans.extend(cache_object_payloads(retail, first_lba, image, *binding, row['group'], buildings))
    return C.merge(spans)


def town_room_extent(retail, first_lba, packed, lba):
    scene = scene_read_spans
    start = (lba - first_lba) * scene.SECTOR_BYTES
    end = start + (packed >> 23) * scene.SECTOR_BYTES
    if (0x80000000 | (packed & 0x7fffff)) != scene.TOWN_SCENE_BASE or not 0 <= start < end <= len(retail):
        raise ValueError('Town room outside the load window')
    return [start, end]


def short_room_cache(retail, first_lba, module, header, length, expected):
    """A single-sector descriptor whose length is replaced by the masked-key handler."""
    offset = header - scene_read_spans.TOWN_SCENE_BASE
    if offset % 4 or not 0 <= offset <= len(module)-8:
        raise ValueError('cache descriptor outside scene')
    packed, lba = struct.unpack_from('<II', module, offset)
    sector = scene_read_spans.SECTOR_BYTES
    start = (lba - first_lba) * sector
    end = start + length
    if (length != expected or packed != 1 << 23 or not 0 <= start <= len(retail)-sector
            or struct.unpack_from('<I', retail, start)[0] != 8 or any(retail[end-8:end])):
        raise ValueError('invalid short room cache')
    return [start, end]


def hut_door_descriptor(home, table, ranks):
    """Follow a rank-indexed door through all five of its map entries."""
    scene = scene_read_spans
    base = scene.TOWN_SCENE_BASE

    def read(address, fmt):
        i = address - base
        if i % 4 or not 0 <= i <= len(home) - struct.calcsize(fmt):
            raise ValueError('home pointer outside the room image')
        return struct.unpack_from(fmt, home, i)

    flags, _, header, _, spawn = read(table, '<5I')
    if flags != 0x01800000 or header or len(ranks) != 5 or len(set(ranks)) != 5:
        raise ValueError('invalid home object set or hut ranks')
    doors = []
    while True:
        active, flags, bit, _, state, item, variant, target, callback, _, _ = read(spawn, '<BBHBBBBIIHH')
        spawn += 20
        if flags == 0x80:
            break
        if ((active, flags, bit, state, item, variant, callback) ==
                (0, 0x40, 1, 0, 0, 1, scene.TOWN_DOOR_CALLBACK_ID)):
            doors.append(target)
    if len(doors) != 1:
        raise ValueError('expected one hut door')
    descriptors = set()
    for i, rank in enumerate(ranks):
        address, = read(doors[0] + 4*i, '<I')
        area, room, descriptor = read(address, '<HH4xI')
        if (area, room) != (12, rank):
            raise ValueError('hut door map disagrees with the selected rank')
        descriptors.add(read(descriptor, '<II'))
    if len(descriptors) != 1:
        raise ValueError('hut ranks select different modules')
    return descriptors.pop()


def town_hut_spans(retail, first_lba, read_records, slots):
    scene = scene_read_spans
    # The Square's verified room 1 load also authenticates the spawn walker,
    # callback slot, door handlers, change_map and optional descriptor loader.
    home, = (C.extent(row) for row in read_records
             if row['category'] == scene.TOWN_DOOR_SCENE and row['group'] == 1)
    module = retail[home[0]:home[1]]
    scene.check_reader(module, *scene.TOWN_HOME_CACHE_MODULE_WITNESS, 'home object sets')
    start = 0x800b28a0 - scene.TOWN_ENGINE_DELTA
    scene.check_reader(retail[start:start+120], 120,
                       '5e60db1d10ea72ca1560bf66b65f50e8b39bf1a231da2a6a9afca4a3b849b696',
                       'get_monster_hut_size_index')
    pos = scene.TOWN_HOME_VALUES + 4 - scene.TOWN_ENGINE_DELTA
    ranks = retail[pos:pos+5]
    if retail[pos+5] or list(ranks) != list(range(37, 42)) or set(ranks) != {active for active, _ in slots[33]}:
        raise ValueError('hut rank list differs from building slot 33')
    # Both room-1 object sets lead to the same map table, with and without
    # the staged event. The direct record precedes the cache record.
    packed, lba = hut_door_descriptor(module, scene.TOWN_STAGED_CACHE_WITNESSES[1][0] - 28, ranks)
    if (packed, lba) != hut_door_descriptor(module, 0x800182a4, ranks):
        raise ValueError('home variants disagree on hut descriptor')
    start, end = town_room_extent(retail, first_lba, packed, lba)
    # Each hut object set carries one cache key and the same spawn choice.
    # This header already contains a packed sector count on disc. Check it
    # independently against the size installed by the masked-key handler.
    hut = retail[start:end]
    binding = cache_record_binding(hut)
    if not binding:
        raise ValueError('invalid hut initializer')
    table, buffer = binding
    placements = set()
    for i, rank in enumerate(ranks):
        entry = table + i * 3 * 28
        index = entry - scene.TOWN_SCENE_BASE
        if (not 0 <= index <= len(hut) - 84 or any(hut[index+56:index+84])
                or struct.unpack_from('<I', hut, index+44)[0] != table-16):
            raise ValueError('hut table has inconsistent choice or terminator')
        placements.add(scene.runtime_cache_source(hut, [entry + 28], (1, rank, 0), 'hut'))
    if len(placements) != 1:
        raise ValueError('hut ranks disagree on cache key target')
    header, limit = placements.pop()
    if not cache_spawn_choice(hut, table-16, table):
        raise ValueError('missing hut cache spawn list')
    cache = short_room_cache(retail, first_lba, hut, header, limit-buffer+8, 12)
    return C.merge([[start, end], cache])


def home_side_rooms(image, tables, ranks):
    """Check the two event branches that dispatch on the home building ID."""
    scene = scene_read_spans
    base = scene.TOWN_SCENE_BASE
    result = {}
    for i, rank in enumerate(ranks):
        lists = set()
        for table in tables:
            if table % 4 or not base <= table <= base+len(image)-4*len(ranks):
                raise ValueError('invalid home rank table')
            index, = struct.unpack_from('<I', image, table-base+i*4)
            pos = index - base
            if pos % 4 or not 0 <= pos <= len(image)-20:
                raise ValueError('invalid home object-set address')
            flags, _, header, _, spawn = struct.unpack_from('<5I', image, pos)
            if flags != (rank << 24 | 1 << 23) or header:
                raise ValueError('missing direct object set for home rank')
            lists.add(spawn)
        if len(lists) != 1:
            raise ValueError('home variants disagree on spawn list')
        pos = lists.pop() - base
        if pos % 4 or not 0 <= pos <= len(image)-20:
            raise ValueError('invalid home spawn address')
        doors = []
        for j in range(pos, len(image)-19, 20):
            active, flags, bit, _, state, item, variant, ptr, cb = struct.unpack_from('<BBHBBBBII', image, j)
            if flags == 0x80:
                break
            if ((active, flags, bit, state, item, variant, cb) !=
                    (0, 0x40, 1, 0, 0, 0, scene.TOWN_DOOR_CALLBACK_ID)):
                continue
            if ptr % 4 or not base <= ptr <= base+len(image)-20:
                raise ValueError('invalid home side door')
            area, room = struct.unpack_from('<HH', image, ptr-base)
            if area == 12:
                doors.append((room, scene.town_interior_door_descriptor(image, base+j, room)))
        else:
            raise ValueError('unterminated home door spawns')
        if len(doors) != 1 or doors[0][0] in result:
            raise ValueError('expected one distinct side door per home rank')
        result.update(doors)
    return result


def home_side_room_spans(retail, first_lba, read_records, slots):
    scene = scene_read_spans
    home, = (C.extent(row) for row in read_records
             if row['category'] == scene.TOWN_DOOR_SCENE and row['group'] == 1)
    image = retail[home[0]:home[1]]
    # The hut check verifies the same module, including both rank dispatchers.
    service = scene.TOWN_SERVICES + 0x2d4 - scene.TOWN_ENGINE_DELTA
    callback, = struct.unpack_from('<I', retail, service)
    entry = callback - scene.TOWN_ENGINE_DELTA
    scene.check_reader(retail[entry:entry+108], 108,
                       '0a5bbf36aacd976b7383d6d9ba03c583159d9cbfa5a0577efb77680b601f9da8',
                       'get_player_homerank')
    pos = scene.TOWN_HOME_VALUES - scene.TOWN_ENGINE_DELTA
    ranks = retail[pos:pos+3]
    if retail[pos+3] or set(ranks) != {active for active, _ in slots[11]}:
        raise ValueError('home rank table disagrees with building slot 11')
    rooms = home_side_rooms(image, (0x80018448, 0x800186a8), ranks)
    spans = []
    for room, (packed, lba) in rooms.items():
        start, end = town_room_extent(retail, first_lba, packed, lba)
        spans.append([start, end])
        module = retail[start:end]
        binding = cache_record_binding(module)
        if not binding:
            continue
        table, buffer = binding
        header, limit = scene.runtime_cache_source(module, [table+28], (1, room, 0), 'home side room')
        choice, = struct.unpack_from('<I', module, table-scene.TOWN_SCENE_BASE+44)
        if not cache_spawn_choice(module, choice, table):
            continue
        spans.append(short_room_cache(retail, first_lba, module, header, limit-buffer+8, 16))
    return C.merge(spans)


# Lengths include the opcode. See enum ScriptOpcode in include/engine/script.h.
# Omit unused slots, computed jumps, and unsupported standalone choice dispatch.
SCRIPT_WIDTH = {op: width for width, group in (
    (1, (0, 1, 6, 8, 10, 11, 17, 22, 35, 48, 85, 86)),
    (2, (5, 9, 15, 25, 36, 37, 38, 42, 44, 46, 49, 50, 56, 75, 84, 87, 253, 254)),
    (3, (12, 13, 18, 19, 28, 30, 39, 51, 53, 55, 57, 59, 60, 61, 68, 73, 74, 83)),
    (5, (21, 23, 76, 255)),
    (6, (47, 52, 62, 63, 64, 65, 66, 67, 69)),
    (7, (24, 43, 54, 58, 70, 71, 77, 78, 79, 80)),
    (9, (29,)),
) for op in group}
SCRIPT_VARIABLE = {49, 51, 52, 53, 54, 55, 57, 58, 59, 60, 61, 62, 63, 64, 65,
                   66, 67, 68, 69, 70, 71, 73, 74, 75, 77, 78, 79, 80, 253}
SCRIPT_SECOND_VARIABLE = {51, 55, 59, 60, 61, 68, 71, 73, 74, 79, 80}


def script_graph(data, origin, entries, *, dispatch=(), extra_glyphs=None, draft_marks=False):
    """Walk complete branches with no conflicting interpretations of an operand.

    Treat each call as two edges (subroutine and continuation). This proves
    instruction boundaries independently of any particular choice or flag.
    """
    pending = list(entries)
    starts, used = {}, bytearray(len(data))
    while pending:
        i = pending.pop()
        if i in starts:
            continue
        if not 0 <= i < len(data):
            return {}
        op = data[i]
        if draft_marks and op == 0xf9 and i+1 < len(data) and data[i+1] < 64:
            # Only the older layouts use the alternate marker from relinked_script_pair.
            op = 5
        if 0x80 <= op < 0xfd:
            # The renderer consumes a glyph pair. Restrict the supported subset
            # to complete double-byte characters, without retaining any strings.
            if i+2 > len(data):
                return {}
            try:
                if len(data[i:i+2].decode('shift_jis')) != 1:
                    return {}
            except UnicodeDecodeError:
                # The duplicated dispatch images have an additional glyph.
                # Require a valid double-byte position and record all such
                # codes for a separate frequency and consistency check.
                if (extra_glyphs is None or not 0x81 <= op <= 0x9f
                        or not 0x40 <= data[i+1] <= 0xfc or data[i+1] == 0x7f):
                    return {}
                extra_glyphs[bytes(data[i:i+2])] += 1
            end = i+2
        else:
            if op not in SCRIPT_WIDTH or i + SCRIPT_WIDTH[op] > len(data):
                return {}
            end = i + SCRIPT_WIDTH[op]
            if ((op in SCRIPT_VARIABLE and data[i+1] >= 16)
                    or (op in SCRIPT_SECOND_VARIABLE and data[i+2] >= 16)):
                return {}
            if op == 0x0f and data[i+1]:
                end += 1
            if op == 0x47 and i in dispatch:
                # A checked table supplies every destination of the following
                # variable jump. Enter its targets separately, with no fallthrough.
                if end + 2 > len(data) or data[end] != 0x48 or data[end+1] != data[i+1]:
                    return {}
                end += 2
                op = 0x17
            elif op in (0x19, 0x2a, 0x2c) and end < len(data) and data[end] == 0x1a:
                # script_choice_menu supplies the number of inline jump targets.
                count = data[i+1]
                if count < 2 or end + 1 + 4*count > len(data):
                    return {}
                for j in range(end+1, end+1+4*count, 4):
                    pending.append(struct.unpack_from('<I', data, j)[0] - origin)
                end += 1 + 4*count
                op = 0x1a
            elif op in (0x15, 0x17, 0x18, 0x2b) or 0x3e <= op <= 0x43:
                pending.append(struct.unpack_from('<I', data, end-4)[0] - origin)
        if end > len(data) or any(used[i:end]):
            return {}
        starts[i] = end
        used[i:end] = bytes([1]) * (end-i)
        if op not in (0, 1, 0x16, 0x17, 0x1a, 0x23):
            pending.append(end)
    return starts


# Parent room, object-set row, choice, lookup ID and linked text selector.
# The last two numbers before the digest locate the high and low halves of
# the ScenePositionEntry table address in the selector.
ROOM_EVENT_TABLES = {
    10: (2, 0, 21, 56, 16, 24, 'c6333e633cc24cef02038ce588cfb75768af77fafbd8a2e5253076ad61c0932c'),
    11: (1, 5, 15, 76, 32, 36, 'd6ab1b11e8937b3daa65ae38e8d2b5edd6328647cf0d3507fabb26bae05b9a7d'),
    24: (1, 4, 13, 56, 16, 24, '6b178438b44a06a3ebef7fb587ea2763bf6f89b53710fc3127635a840056804a'),
}


def two_way_cache_program(page, buffer):
    """The single binary choice splits into adjacent, separately terminated arms."""
    if len(page) < 24 or struct.unpack_from('<I', page)[0] != 8:
        return False
    graph = script_graph(page, buffer, [4])
    menus = [i for i in graph if page[i] == 0x19]
    if (len(menus) != 1 or C.merge([[i, j] for i, j in graph.items()]) != [[4, len(page)]]):
        return False
    table = menus[0]
    if graph[table] != table+11 or page[table+1] != 2:
        return False
    first, second = [v-buffer for v in struct.unpack_from('<II', page, table+3)]
    return (first == table+11 and first < second and second-1 in graph
            and page[first] == page[second] == 8 and page[second-1] == page[-1] == 1)


def empty_choice_spans(retail, first_lba, destinations, *, control=False):
    """Recover the stored script in a room with only a sentinel in its spawn list.

    build_object_set_and_select_lists.c:89-95 excludes the one-record
    result from installation. This is deliberately a layout check.
    """
    base = scene_read_spans.TOWN_SCENE_BASE
    block = scene_read_spans.SECTOR_BYTES
    for a, b in destinations:
        module = retail[a:b]
        binding = cache_record_binding(module, empty_choice=True)
        if not binding:
            continue
        table, buffer = binding
        # The direct entry and selected entry have the same room ID.
        direct = table-base
        flags, _, _, _, text = struct.unpack_from('<5I', module, direct)
        choices, = struct.unpack_from('<I', module, direct+28+16)
        if (flags & 0xffffff != 1 << 23 or text != buffer+4
                or not base <= choices <= base+len(module)-16):
            raise ValueError('invalid empty-list event table')
        spawn, = struct.unpack_from('<I', module, choices-base+8)
        if not module.startswith(bytes([0, 128])+bytes(18), spawn-base) or spawn != buffer+24:
            raise ValueError('event spawn list is not empty')
        # dispatch_first.c:7-9 selects the fixed position table.
        selector = (1, 0, 21, 56, 16, 24, '6ebc68c55f2db2a2973ee461cf33968c4426d5256ff5fadd14a4a3d9fda05612')
        header, size, entry = script_map_source(module, flags >> 24, table, buffer, selector=selector)
        initial, sector = struct.unpack_from('<II', module, header-base)
        start = (sector-first_lba)*block
        end = start+size-8
        if (initial or entry != 4 or not 0 <= start < end <= start+block-8 or start+block > len(retail)
                or any(retail[end:start+block]) or struct.unpack_from('<I', module, buffer-base)[0] != 7):
            raise ValueError('invalid linked script extent or initial cache key')
        page = retail[start:end]
        if not two_way_cache_program(page, buffer):
            raise ValueError('unresolved two-way cache program')
        if control:
            for i in range(5, len(page)):
                if two_way_cache_program(page[:4]+page[i:]+page[4:i], buffer):
                    raise ValueError('rotated script still satisfies both choice arms')
        return [[start, end]]
    raise ValueError('missing empty-list scene binding')


def script_map_targets(script, origin, entry, module):
    """Resolve native change_map calls at instruction boundaries only."""
    base = scene_read_spans.TOWN_SCENE_BASE
    if not 4 <= entry < len(script) or not 0 < script[entry] < 0x80:
        return set()
    graph = script_graph(script, origin, [entry])
    # A suffix can reach the call even when the input is shifted. Require
    # both an inline choice table and two distinct destinations encoded by
    # ordinary branches or calls, with every path parsed to an endpoint.
    branches = {struct.unpack_from('<I', script, end-4)[0] for pos, end in graph.items()
                if script[pos] in (0x15, 0x17, 0x18, 0x2b) or 0x3e <= script[pos] <= 0x43}
    if (len(branches) < 2 or not any(script[pos] in (0x19, 0x2a, 0x2c) and end-pos > 3
                                     for pos, end in graph.items())):
        return set()
    # Require continuous coverage from the event entry to the map call.
    # A jump into an unrelated string elsewhere in the cache is insufficient.
    stop = entry
    while stop in graph:
        stop = graph[stop]
    targets = set()
    for pos in graph:
        if script[pos] != 0x4c:
            continue
        call = struct.unpack_from('<I', script, pos+1)[0] - base
        if call % 4 or not 0 <= call <= len(module)-8:
            return set()
        # Same linked service wrapper in each room, except for the map pointer.
        code = bytearray(module[call:call+56])
        if len(code) != 56:
            continue
        hi, lo = struct.unpack_from('<H14xh', code, 20)
        code[20:22] = code[36:38] = bytes(2)
        if hashlib.sha256(code).hexdigest() != '2370c6191fd6863709852655a7962a78b938468badedb6b431e70fd8c58b9081':
            continue
        if not entry <= pos < stop:
            return set()
        address = (hi << 16) + lo - base
        if address % 4 or not 0 <= address <= len(module)-20:
            return set()
        area, room, desc = struct.unpack_from('<HH4xI', module, address)
        offset = desc - base
        if area != 12 or not 1 <= room <= 63 or offset % 4 or not 0 <= offset <= len(module)-8:
            return set()
        targets.add((room, *struct.unpack_from('<II', module, offset)))
    return targets


def script_map_source(module, room, table, buffer, *, selector=None):
    """Follow the position lookup in the chosen object-set callback."""
    scene = scene_read_spans
    base = scene.TOWN_SCENE_BASE
    row, choice, key, size, high, low, digest = selector or ROOM_EVENT_TABLES[room]
    pos = table - base + row * 28
    if not 0 <= pos <= len(module)-28:
        raise ValueError('room event record outside module')
    flags, _, header, limit, choices = struct.unpack_from('<5I', module, pos)
    item = choices - base + choice * 16
    if ((flags >> 16) != ((room << 8) | 0x80) or not 0 <= item <= len(module)-16
            or item % 4 or not base <= header <= base+len(module)-8 or header % 4):
        raise ValueError('invalid room cache key or choice')
    callback = struct.unpack_from('<I', module, item+4)[0] - base
    if callback % 4 or not 0 <= callback <= len(module)-size:
        raise ValueError('invalid room choice callback')
    code = module[callback:callback+size]
    scene.check_reader(code, size, digest, 'room text selector')
    hi, = struct.unpack_from('<H', code, high)
    lo, = struct.unpack_from('<h', code, low)
    first = (hi << 16) + lo - base
    if first % 4 or not 0 <= first <= len(module)-8:
        raise ValueError('position table outside room')
    for j in range(first, len(module)-7, 8):
        index, _, result = struct.unpack_from('<HHI', module, j)
        if not result or not buffer + 4 <= result < limit:
            break
        if index == key:
            return header, limit-buffer+8, result-buffer
    raise ValueError('no room event at the selected position')


def script_map_spans(retail, first_lba, read_records, executable, *, control=False):
    scene = scene_read_spans
    read = scene.executable_reader(executable)
    native, = struct.unpack('<I', read(0x8006aa90+4*0x4c, 4))
    scene.check_reader(read(native, 116), 116,
                       'dcb85335e488d3e0c4304bcfdc2e865a887395fa59333dfbd2580e51b4cd5f08',
                       'script_call_native')
    change, = struct.unpack_from('<I', retail, scene.TOWN_SERVICES + 0x218 - scene.TOWN_ENGINE_DELTA)
    if change != 0x8003baf8:
        raise ValueError('Town service 0x218 does not select change_map')
    spans = []
    for room in ROOM_EVENT_TABLES:
        start, end = next(C.extent(row) for row in read_records
                          if row['category'] == scene.TOWN_DOOR_SCENE and row['group'] == room)
        module = retail[start:end]
        binding = cache_record_binding(module)
        if not binding:
            raise ValueError('missing event table binding')
        table, buffer = binding
        header, length, entry = script_map_source(module, room, table, buffer)
        lba, = struct.unpack_from('<I', module, header-scene.TOWN_SCENE_BASE+4)
        offset = (lba-first_lba) * scene.SECTOR_BYTES
        if [offset, offset+length] not in cache_object_payloads(retail, first_lba, module, table, buffer, room, ()):
            raise ValueError('room event outside the checked cache')
        script = retail[offset:offset+length]
        targets = script_map_targets(script, buffer, entry, module)
        if len(targets) != 1:
            raise ValueError('expected one native room change in the event')
        if control:
            for i in range(1, len(script)-4):
                shifted = script[:4] + script[4+i:] + script[4:4+i]
                if script_map_targets(shifted, buffer, entry, module):
                    raise ValueError('shifted cache still contains a linked map call')
        child, packed, lba = targets.pop()
        a, b = town_room_extent(retail, first_lba, packed, lba)
        spans.append([a, b])
        binding = cache_record_binding(retail[a:b])
        if binding:
            spans.extend(cache_object_payloads(retail, first_lba, retail[a:b], *binding, child, ()))
    return C.merge(spans)


class PairedSpans:
    """Preserve the correspondence between sites until independent ownership is known."""

    def __init__(self):
        self.observed = []
        self.pairs = []

    def add(self, a, b, size):
        first, later = sorted((a, b))
        if not 0 <= first < first + size <= later:
            raise ValueError('invalid or overlapping paired ranges')
        self.observed.extend([[first, first+size], [later, later+size]])
        self.pairs.append((first, later, size))

    def copies(self, retail, supported):
        """Only diverse, identical windows backed by a checked first site.

        Addresses and markers normalized by a parser locate counterparts.
        Compare the original bytes again so neither a transformation nor
        another copy can supply missing evidence for the earlier range.
        """
        by_offset = defaultdict(list)
        for first, later, size in self.pairs:
            if later + size > len(retail):
                raise ValueError('paired range outside container')
            by_offset[later-first].append([first, first+size])
        spans = []
        for delta, ranges in by_offset.items():
            if delta < COPY_WINDOW:
                continue
            for low, high in C.intersection(ranges, supported):
                for start in range(low, high-COPY_WINDOW+1):
                    end = start + COPY_WINDOW
                    block = retail[start:end]
                    if block == retail[start+delta:end+delta] and len(set(block)) >= 12:
                        spans.append([start+delta, end+delta])
        return C.merge(spans)


def paired_fields(items, *, control=False):
    """Locate corresponding fields after layout normalization."""
    (_, left), (_, right) = items
    if len(left) != len(right) or len(left) < 1024:
        return []

    def agrees(other):
        budget = len(left) // 100
        for x, y in zip(left, other):
            if x != y:
                budget -= 1
                if budget < 0:
                    return False
        return True

    if not agrees(right):
        return []
    if control and any(agrees(right[i:] + right[:i]) for i in range(1, 513)):
        raise ValueError('shifted image still agrees with its paired layout')
    differences = [i for i, (x, y) in enumerate(zip(left, right)) if x != y]
    return [[start+1, stop] for start, stop in zip([-1, *differences], [*differences, len(left)]) if stop > start+1]


def paired_cache_bases(retail, headers):
    """Find a unique common sector displacement from the four stale LBAs."""
    sector = scene_read_spans.SECTOR_BYTES
    if len(headers) != 4:
        return []
    first = headers[0][0]
    distance = 0
    for lba, size in headers:
        if lba != first + distance or size % 4 or not 16 <= size <= 0x8000:
            return []
        distance += (size + sector - 1) // sector

    def matches(start, size, ordinal):
        trailer = start + size - 8
        end = (trailer + 8 + sector - 1) // sector * sector
        return (struct.unpack_from('<I', retail, start)[0] == ordinal
                and any(retail[trailer-4:trailer]) and not any(retail[trailer:end]))

    bases = [p for p in range(0, len(retail) - distance*sector + 1, sector)
             if all(matches(p + (lba-first)*sector, size, 8+i%2)
                    for i, (lba, size) in enumerate(headers))]
    if len(bases) != 1:
        return []
    return [bases[0] + (lba-first)*sector for lba, _ in headers]


def normalize_home_doors(layout, lists, rank, home):
    """Both direct spawn lists must agree on three distinct doors in order."""
    scene = scene_read_spans
    base = scene.TOWN_SCENE_BASE
    variants = []
    for spawn in sorted(lists):
        doors = {}
        for j in range(spawn-base, len(layout)-19, 20):
            active, flags, _, _, _, _, variant, target, cb, x, y = struct.unpack_from('<BBHBBBBIIHH', layout, j)
            if flags == 0x80:
                break
            if (active or flags not in (0x40, 0x41) or cb != scene.TOWN_DOOR_CALLBACK_ID
                    or doors.setdefault(target, (variant, x, y)) != (variant, x, y)):
                raise ValueError('inconsistent home door spawns')
            layout[j+16:j+20] = bytes(4)
        else:
            raise ValueError('unterminated home door list')
        variants.append(list(doors.items()))
    if len(variants) != 2 or len(variants[0]) != 3 or variants[0] != variants[1]:
        raise ValueError('home variants disagree on doors')

    # The verified home has one 5-record table per rank. Door heights
    # agree throughout. Rank 3 has different horizontal positions.
    live = struct.unpack_from('<I', home, 0x22a4 + (rank-1)*140 + 16)[0] - base + 20
    previous = 0
    for i, (target, (variant, x, y)) in enumerate(variants[0]):
        address, cb, dx, dy = struct.unpack_from('<IIHH', home, live+i*20+8)
        old, new = target - base, address - base
        if (variant != (i == 0) or cb != scene.TOWN_DOOR_CALLBACK_ID or dy != y
                or not previous < x <= dx or (dx-x) % 64 or old % 4 or not 0 <= old <= len(layout)-20):
            raise ValueError('invalid home door placement')
        previous = x
        if i == 0:  # Variant 1 dispatches via a map pointer array.
            old = struct.unpack_from('<I', layout, old)[0] - base
            new = struct.unpack_from('<I', home, new)[0] - base
        if i == 1:
            # Square return, only the horizontal coordinate agrees by rank.
            old += 4
            new += 4
            count = 2
        else:
            count = 8
            if not 0 <= old <= len(layout)-20:
                raise ValueError('home map outside image')
            dest = struct.unpack_from('<I', layout, old+8)[0] - base
            ref = struct.unpack_from('<I', home, new+8)[0] - base
            if dest % 4 or not 0 <= dest <= len(layout)-8:
                raise ValueError('home descriptor outside image')
            packed, lba = struct.unpack_from('<II', layout, dest)
            actual, start = struct.unpack_from('<II', home, ref)
            if i == 0:
                shift = lba-start
            if packed != actual or not shift or lba-start != shift:
                raise ValueError('home map displacements disagree')
            layout[dest+4:dest+8] = bytes(4)
        if layout[old:old+count] != home[new:new+count]:
            raise ValueError('different home destination')
        layout[old:old+count] = bytes(count)


def paired_home_layout(image, rank, home):
    """Check the home object sets, entry lists and door variants for one rank."""
    base = scene_read_spans.TOWN_SCENE_BASE
    binding = cache_record_binding(image)
    if binding is None:
        raise ValueError('missing home object-set binding')
    third, buffer = binding
    layout = bytearray(image)
    headers, tables, lists = {}, [], set()
    door_lists = set()
    direct = struct.pack('<4I', rank << 24 | 1 << 23, 0, 0, 0)
    for m in re.finditer(re.escape(direct), image):
        pos = m.start()
        if pos % 4:
            continue
        tables.append(base + pos)
        for j in range(pos, len(image)-27, 28):
            flags, _, header, end, choice = struct.unpack_from('<5I', image, j)
            if not flags:
                break
            if (flags & 0xff800000) != ((rank << 24) | (1 << 23)):
                raise ValueError('home object-set rank mismatch')
            layout[j+3] = 0
            if j == pos:
                door_lists.add(choice)
                lists.add(choice)
                continue
            if (not base <= header <= base + len(image)-8 or header % 4
                    or not base <= choice <= base + len(image)-16 or choice % 4
                    or headers.setdefault(header, end) != end):
                raise ValueError('inconsistent home object-set pointers')
            lists.add(struct.unpack_from('<I', image, choice-base+8)[0])
        else:
            raise ValueError('unterminated home object set')
    if len(tables) != 4 or third != tables[2] or len(headers) != 2:
        raise ValueError('incomplete paired home tables')
    records = []
    for ptr, end in sorted(headers.items()):
        zero, lba = struct.unpack_from('<II', image, ptr-base)
        if zero:
            raise ValueError('unexpected home cache descriptor')
        records.append((lba, end-buffer+8))
        # Compared in relative sectors across both images below.
        layout[ptr-base+4:ptr-base+8] = bytes(4)

    last = 0
    for spawn in lists:
        if spawn % 4 or not buffer < spawn <= base + len(image)-20:
            raise ValueError('home spawn list out of bounds')
        for j in range(spawn-base, len(image)-19, 20):
            if image[j+1] == 0x80:
                last = max(last, j+20)
                break
            if image[j] or image[j+1] not in (0x40, 0x41):
                raise ValueError('invalid home spawn flags')
        else:
            raise ValueError('unterminated home spawn list')
    normalize_home_doors(layout, door_lists, rank, home)
    return layout[:last], records


def paired_home_spans(retail, first_lba, read_records, executable, *, control=False):
    """Check two adjacent earlier Town images as structures, without a live read claim."""
    scene = scene_read_spans
    read = scene.executable_reader(executable)
    primary = struct.unpack('<I', read(scene.TOWN_PRIMARY_HOME_MAPS, 4))[0]
    group = struct.unpack('<I', read(primary+8, 4))[0] - scene.TOWN_ENGINE_DELTA
    data = retail[group:group+24]
    square, = (C.extent(row) for row in read_records if row['category'] == scene.TOWN_DEFAULT_SCENE)
    home, = (C.extent(row) for row in read_records
             if row['category'] == scene.TOWN_DOOR_SCENE and row['group'] == 1)
    if len(data) != 24 or retail.count(data, *square) != 1:
        raise ValueError('home descriptors disagree with the Square')
    sector = scene.SECTOR_BYTES
    prev = None
    modules, headers = [], []
    for rank, (packed, lba) in enumerate(struct.iter_unpack('<II', data), 1):
        start, end = town_room_extent(retail, first_lba, packed, lba)
        if rank == 1:
            if [start, end] != home:
                raise ValueError('home table has a different primary image')
            continue
        if prev is not None and prev != start:
            raise ValueError('paired home images are not adjacent')
        prev = end
        normalized, records = paired_home_layout(retail[start:end], rank, retail[home[0]:home[1]])
        modules.append((start, normalized))
        headers.extend(records)
    spans = PairedSpans()
    starts = paired_cache_bases(retail, headers)
    if not starts:
        return PairedSpans()
    # Even the stale first sector must fall within the first cache image.
    if not 0 < (headers[0][0]-first_lba)*sector - starts[0] < headers[0][1]:
        return PairedSpans()
    layouts = [modules]
    for n in (0, 1):
        layouts.append([(starts[i], retail[starts[i]:starts[i]+headers[i][1]]) for i in (n, n+2)])
    for pair in layouts:
        matches = paired_fields(pair, control=control)
        if not matches:
            return PairedSpans()
        for low, high in matches:
            spans.add(pair[0][0]+low, pair[1][0]+low, high-low)
    return spans


def relative_sector_program(data):
    """Check each independent entry in a sector with a small numeric tag."""
    if len(data) != scene_read_spans.SECTOR_BYTES or not 1 <= struct.unpack_from('<I', data)[0] < 64:
        return 0
    pos = 4
    last = len(data.rstrip(b'\0'))
    entries = []
    reached = {}
    while pos < last:
        if pos in reached:
            pos = reached[pos]
            continue
        if not data[pos]:
            return 0
        entries.append(pos)
        graph = script_graph(data, 0, [pos])
        # An independent entry cannot borrow earlier code. This excludes
        # rotations by a complete entry that retain plausible jump targets.
        if not graph or min(graph) < pos:
            return 0
        reached.update(graph)
        pos = reached[pos]
    if (len(entries) < 2 or len(reached) < 128
            or sum(b-a for a, b in reached.items()) != pos-4):
        return 0
    # Several roots can share a subroutine. Check them together too, so no
    # target from one entry can point into another entry's operand or tag.
    if script_graph(data, 0, entries) != reached:
        return 0
    branches = {struct.unpack_from('<I', data, end-4)[0] for start, end in reached.items()
                if data[start] in (0x15, 0x17, 0x18, 0x2b) or 0x3e <= data[start] <= 0x43}
    if len(branches) < 4 or not any(data[i] in (0x19, 0x2a, 0x2c) and end-i > 3
                                    for i, end in reached.items()):
        return 0
    return pos


def relative_sector_spans(retail, *, control=False):
    block = scene_read_spans.SECTOR_BYTES
    candidates = defaultdict(list)
    for start in range(0, len(retail)-block+1, block):
        if 1 <= struct.unpack_from('<I', retail, start)[0] < 64:
            candidates[bytes(retail[start:start+block])].append(start)
    spans = PairedSpans()
    for data, starts in candidates.items():
        if len(starts) != 2:
            continue
        length = relative_sector_program(data)
        if not length:
            continue
        if control:
            for i in range(1, length-4):
                rotated = data[:4] + data[4+i:length] + data[4:4+i] + data[length:]
                if relative_sector_program(rotated):
                    raise ValueError('rotated script still has complete relative branches')
        spans.add(*starts, length)
    return spans


def optional_script_spans(retail, first_lba, executable, *, control=False):
    scene = scene_read_spans
    read = scene.executable_reader(executable)
    selectors = read(0x80053c3c, 192)
    scene.check_reader(selectors, 192, 'fe1cfbecd052352ebb4ff2ab48e20b03c5c538c69a18da45b3136ef89c7eed2f',
                       'optional resource loader and selectors')
    spans = relative_sector_spans(retail, control=control)
    selected = set()
    for address in (0x80053ca4, 0x80053cd0):
        high, low = struct.unpack('<H2xh2x', read(address+8, 8))
        descriptor = struct.unpack('<II', read((high << 16) + low, 8))
        start, end = town_room_extent(retail, first_lba, *descriptor)
        if (end-start != scene.SECTOR_BYTES or start in selected
                or not any(a == start and b <= end for a, b in spans.observed)):
            raise ValueError('optional room does not select one complete relative script')
        selected.add(start)
    if len(spans.pairs) != 2 or any(len({a, b} & selected) != 1 for a, b, _ in spans.pairs):
        raise ValueError('expected two matched pairs of optional scripts')
    # Only the addressed member has direct reader support.
    return spans, [[a, b] for a, b in spans.observed if a in selected]


def indexed_draft(data, *, shift=0):
    """Validate the four parallel dispatch tables in a zero-based draft."""
    if len(data) < 128 or data[0] != 0x17 or data[5] != 0x17:
        return []
    # A table begins just after load-by-variable and jump-to-variable.
    # The loaded variable is also the destination of the jump.
    tables = []
    for match in re.finditer(rb'\x47([\x00-\x0f])[\x00-\x0f].{4}\x48\1', data, re.S):
        if struct.unpack_from('<I', data, match.start()+3)[0] == match.end():
            tables.append(match.end())
        if len(tables) == 4:
            break
    if len(tables) < 4 or tables[-1]+16 > len(data):
        return []
    # Two dispatchers return their argument through v15. Their first target
    # bounds the complete pointer array, independently giving the case count.
    first, last = tables[0], tables[-1]
    count, rem = divmod(struct.unpack_from('<I', data, first)[0] - first, 4)
    if rem or not 4 <= count <= 64 or last+8*count > len(data):
        return []
    if shift:
        cut = last + 8*count
        if len(data) - cut <= shift:
            return []
        data = data[:cut] + data[cut+shift:] + data[cut:cut+shift]
    for start in (first, last):
        for i in range(count):
            target = start + 4*(count+i)
            if (struct.unpack_from('<I', data, start+4*i)[0] != target
                    or data[target:target+4] != bytes((0x33, 15, 0, 0x16))):
                return []
    roots = [0, 5]
    dispatch = {t-9 for t in tables}
    roots.extend(dispatch)
    ranges = []
    for start in tables:
        targets = struct.unpack_from(f'<{count}I', data, start)
        roots.extend(targets)
        ranges.append([start, start+4*count])
        if start in (first, last):
            continue
        # Each middle table selects a sequence of aligned message handlers
        # with one common block index, optionally followed by parked cases.
        active = [v for v in targets if v >= last+8*count]
        if (len(active) < 4 or active != sorted(set(active)) or tuple(active) != targets[:len(active)]
                or any(v % 4 or v+2 >= len(data) or data[v] != 5 for v in active)
                or len({data[v+1] for v in active}) != 1):
            return []
        parked = targets[len(active):]
        if parked and (len(set(parked)) != 1 or data[parked[0]] != 0x23):
            return []

    glyphs = Counter()
    graph = script_graph(data, 0, roots, dispatch=dispatch, extra_glyphs=glyphs)
    if (not graph or len(glyphs) > 1 or any(n < 3 for n in glyphs.values())
            or not dispatch.issubset(graph)):
        return []
    calls = {struct.unpack_from('<I', data, i+1)[0] for i in graph if data[i] == 0x15}
    if not {first-9, last-9}.issubset(calls):
        return []
    # The store opcode names the word, not its initial value. Accept only
    # aligned, zero-initialized words in the gap before the last dispatcher.
    for i in graph:
        if data[i] == 0x3a and not data[i+2]:
            word = struct.unpack_from('<I', data, i+3)[0]
            if tables[2]+4*count <= word <= last-13 and not word % 4 and not any(data[word:word+4]):
                ranges.append([word, word+4])
    ranges.extend([i, j] for i, j in graph.items())
    if C.size(C.merge(ranges)) != sum(b-a for a, b in ranges):
        return []
    return C.merge(ranges)


def indexed_draft_spans(retail, *, control=False):
    """Only test sector-aligned duplicates with the same initial jumps."""
    block = scene_read_spans.SECTOR_BYTES
    heads = defaultdict(list)
    for start in range(0, len(retail)-block+1, block):
        if retail[start] == retail[start+5] == 0x17:
            heads[bytes(retail[start:start+block])].append(start)
    spans = PairedSpans()
    for places in heads.values():
        if len(places) != 2:
            continue
        a, b = places
        size = block
        while (a+size+block <= b and b+size+block <= len(retail)
               and retail[a+size:a+size+block] == retail[b+size:b+size+block]):
            size += block
        data = retail[a:a+size]
        parts = indexed_draft(data)
        if not parts:
            continue
        if control:
            for n in range(1, 513):
                if indexed_draft(data, shift=n):
                    raise ValueError('shifted dispatch program still matches')
        for x, y in parts:
            spans.add(a+x, b+x, y-x)
    return spans


def polygon_definition(tag, kind):
    """Reconstruct a tagged polygon type from its shading and vertex count."""
    name = f'.{tag}fake'
    unlit = kind.startswith('N')
    gradients = kind.endswith('G')
    shape = kind.removeprefix('N').removesuffix('G')
    vertices = int(shape[1])
    gouraud = shape[0] == 'G'

    def counted(text):
        return bytes([len(text)]) + text.encode('ascii')

    def definition(value, storage, ctype, size, key, *, tagged=False):
        prefix = struct.pack('<IBHHI', value, 0x96 if tagged else 0x94, storage, ctype, size)
        return prefix + (bytes(2) + counted(name) if tagged else b'') + counted(key)

    colors = ['out', 'in', 'dummy', 'cd', 'r0', 'g0', 'b0', 'code']
    if gradients or (unlit and gouraud):
        for i in range(1, vertices):
            colors.extend(f'{channel}{i}' for channel in ('r', 'g', 'b', 'p' if unlit else 'dummy'))
    indices = []
    for i in range(vertices):
        if not unlit and (i == 0 or gouraud):
            indices.append(f'n{i}')
        indices.append(f'v{i}')
    if len(indices) % 2:
        indices.append(f'dummy{vertices}' if gradients else 'p')
    size = len(colors) + 2*len(indices)
    fields = [definition(i, 8, 12, 0, k) for i, k in enumerate(colors)]
    fields.extend(definition(len(colors) + 2*i, 8, 13, 0, k) for i, k in enumerate(indices))
    return [definition(0, 10, 8, size, name), *fields,
            definition(size, 102, 0, size, '.eos', tagged=True),
            definition(0, 13, 8, size, 'TMD_P_' + kind, tagged=True)]


def polygon_debug_spans(retail, *, control=False):
    """Require adjacent complete definitions and compare any surviving edge fragments."""
    complete = {}
    suffixes = {}
    for match in re.finditer(rb'\.([1-9]\d{0,3})fake[\x08\x09]TMD_P_(N?[FG][34]G?)', retail):
        tag = int(match[1])
        kind = match[2].decode('ascii')
        fields = polygon_definition(tag, kind)
        end = match.end()
        body = b''.join(fields)
        start = end - len(body)
        if start >= 0 and retail[start:end] == body:
            complete[start] = end, tag, kind, fields
        else:
            # The leading fragment ends in the tag, size and typedef. Require
            # exact agreement through at least eight complete member records.
            n = 0
            while n < min(len(body), end) and retail[end-n-1] == body[-n-1]:
                n += 1
            if n >= sum(map(len, fields[-10:])):
                suffixes[end] = tag, n

    spans = []
    rng = random.Random(0)
    for first in sorted(complete):
        if spans and first < spans[-1][1]:
            continue
        records = []
        end, tag = first, complete[first][1]
        while end in complete and complete[end][1] == tag + len(records):
            end, _, kind, fields = complete[end]
            records.append((kind, fields))
        if len(records) < 3:
            continue
        if control:
            # Keep each header, end marker and typedef. Change only the
            # order of whole member records, then repeat the complete check.
            for _ in range(512):
                shuffled = bytearray()
                for _, fields in records:
                    items = fields[1:-2]
                    rng.shuffle(items)
                    shuffled.extend(b''.join([fields[0], *items, *fields[-2:]]))
                if polygon_debug_spans(shuffled):
                    raise ValueError('permuted polygon fields still reproduce a type series')
        start = first
        if first in suffixes and suffixes[first][0] == tag - 1:
            start -= suffixes[first][1]
        # At a sector cut, test the next tag as the four-vertex counterpart
        # of a complete three-vertex declaration earlier in the same series.
        stop = ((end + 2047) // 2048) * 2048
        if 80 <= stop-end and stop <= len(retail):
            for kind, _ in records:
                if '3' not in kind:
                    continue
                body = b''.join(polygon_definition(tag + len(records), kind.replace('3', '4')))
                if retail[end:stop] == body[:stop-end]:
                    end = stop
                    break
        spans.append([start, end])
    return spans


DRAFT_LINK_BASE = 0x80700000


def draft_images(retail, first_lba):
    """Bound draft images using the 25 descriptors passed as a table in flgtst.c:39.

    The table establishes disc coordinates, without implying execution at the link address.
    """
    block = scene_read_spans.SECTOR_BYTES
    table = 0x800d3c00 - scene_read_spans.TOWN_ENGINE_DELTA
    for pos in range(table, table + 25 * 8, 8):
        packed, lba = struct.unpack_from('<II', retail, pos)
        start = (lba - first_lba) * block
        end = start + (packed >> 23) * block
        if packed & 0x7fffff != 0x16000 or not 0 <= start < end <= len(retail):
            raise ValueError('invalid Town draft scene descriptor')
        yield start, end


def draft_stub_end(data, start):
    """A draft placeholder is a self-addressed native call followed by a return."""
    pos = start
    while data.startswith(struct.pack('<BIB', 0x4c, DRAFT_LINK_BASE+pos, 0x16), pos):
        pos += 6
    return pos


def draft_menu_pair(data):
    """Two menus share a trailing pool of self-addressed call records."""
    origin = DRAFT_LINK_BASE
    if len(data) < 10 or data[0] != 0x15:
        return None
    pool = struct.unpack_from('<I', data, 1)[0] - origin
    if not 10 < pool <= len(data)-48 or draft_stub_end(data, pool) != pool+48:
        return None
    roots = [0]
    for part in range(2):
        start = roots[part]
        if not data.startswith(struct.pack('<BI', 0x15, origin+pool+6*part), start):
            return None
        graph = script_graph(data, origin, [start])
        intervals = C.merge([[i, j] for i, j in graph.items() if i < pool])
        if len(intervals) != 1 or intervals[0][0] != start:
            return None
        stop = intervals[0][1]
        choices = [i for i in graph if data[i] == 0x19]
        if len(choices) != 1 or not start < choices[0] < stop:
            return None
        menu = choices[0]
        if data[menu+1] != 3 or graph[menu] != menu+15:
            return None
        options = sorted(v-origin for v in struct.unpack_from('<3I', data, menu+3))
        if options[0] != menu+15 or len(set(options)) != 3 or options[-1] >= stop:
            return None
        if not part:
            if stop >= pool or data[stop-1] != 1:
                return None
            roots.append(stop)
        elif stop != pool or stop-5 not in graph or data[stop-5] != 0x17:
            return None
    # Reconcile the two paths, including all eight destinations.
    graph = script_graph(data, origin, roots)
    calls = {struct.unpack_from('<I', data, i+1)[0] - origin for i in graph if data[i] == 0x15}
    if (calls != set(range(pool, pool+48, 6))
            or C.merge([[i, j] for i, j in graph.items()]) != [[0, pool+48]]):
        return None
    return pool+48


def draft_menu_spans(retail, drafts, *, control=False):
    """Shuffle the menu code, retaining the first call and every stub."""
    spans = []
    rng = random.Random(0)
    for a, b in drafts:
        data = retail[a:b]
        end = draft_menu_pair(data)
        if end is None:
            continue
        spans.append([a, a+end])
        if control:
            body = bytearray(data[5:end-48])
            for _ in range(512):
                rng.shuffle(body)
                if draft_menu_pair(data[:5]+body+data[end-48:]):
                    raise ValueError('shuffled menus still reach the complete call pool')
    return spans


def normalized_draft_code(data, base, graph):
    """Replace each internal address by its displacement from the opcode."""
    result = bytearray(data)
    for i, end in graph.items():
        op = data[i]
        if op == 0xf9 and base:
            result[i] = 5
        elif op in (0x19, 0x2a, 0x2c) and end > i+2:
            for j in range(i+3, end, 4):
                target = struct.unpack_from('<I', data, j)[0] - base
                struct.pack_into('<i', result, j, target-i)
        elif op in (0x15, 0x17, 0x18, 0x2b, 0x45, 0x4c) or 0x3e <= op <= 0x43:
            target = struct.unpack_from('<I', data, end-4)[0] - base
            if target not in graph:
                return None
            struct.pack_into('<i', result, end-4, target-i)
    return result


def flag_scene(data, base, start):
    """Parse a flag selector and the adjacent Town event programs as a single graph."""
    select = start+26
    cases = select+(6 if base else 0)
    first = cases+15
    if not 0 <= start < first < len(data):
        return None
    flag, ptr, middle, last = struct.unpack_from('<HIxH4xxH', data, start+1)
    follow = ptr-base
    if (last != middle+1 or flag+6 != last or data[start] != 0x2b
            or not data.startswith(struct.pack('<BHIBHIBI', 0x2b, middle, base+cases,
                                               0x2b, last, base+cases+1, 0x17, base+cases+8), start+7)
            or not data.startswith(struct.pack('<BBBIBBBIB', 1, 0x34, 15, 1, 1, 0x34, 15, 2, 1), cases)):
        return None
    if base:
        if follow != select or data[select:select+2] != bytes([0x34, 16]):
            return None
        follow = struct.unpack_from('<I', data, select+2)[0] - base
    if not first < follow < len(data):
        return None

    # The first four entries are common. One image has two more bytes
    # before the next entry. Keep them outside the proof.
    marker = 0xf9 if base else 5
    pos = first
    roots = []
    for _ in range(32):
        if pos >= len(data) or data[pos] == 0:
            break
        if len(roots) < 4 and data[pos] != marker:
            return None
        if data[pos] not in (marker, 8, 0x0f, 0x18, 0x30) and not (
                not base and follow <= pos < follow+2 and data[pos] == 1):
            return None
        roots.append(pos)
        glyphs = Counter()
        graph = script_graph(data, base, roots, draft_marks=bool(base), extra_glyphs=glyphs)
        if not graph:
            return None
        while pos in graph:
            pos = graph[pos]
        if len(roots) == 4:
            common = pos
            if not base:
                pos += 2
    if len(roots) < 10 or follow not in roots or any(data[pos:]) or data[pos-1] != 1:
        return None
    gap = [] if base else [[common, common+2]]
    if C.merge([[i, j] for i, j in graph.items()]) != C.subtract([[first, pos]], gap):
        return None
    if base and (draft_stub_end(data, follow-12) != follow or data[follow:follow+4] != bytes([0x30])*4):
        return None
    if not base and data[follow:follow+2] != bytes([1, 1]):
        return None

    # A pair of adjacent entries tests the same flags. Branches
    # from the first entry bound a common block despite different placement.
    guards = [i for i in roots if data[i] == 0x18 and i+7 in graph and data[i+7] == 0x18]
    if len(guards) != 2 or guards[0]+19 != guards[1] or data[guards[0]+14] != 0x17:
        return None
    for i in guards:
        if (struct.unpack_from('<H', data, i+1)[0] != flag+2
                or struct.unpack_from('<H', data, i+8)[0] != flag+3):
            return None
    lo = struct.unpack_from('<I', data, guards[0]+10)[0] - base
    hi = struct.unpack_from('<I', data, guards[0]+3)[0] - base
    norm = normalized_draft_code(data, base, graph)
    if (norm is None or not common <= follow < guards[0] < lo < hi <= roots[-2]
            or sum(data[i] in (0x19, 0x2c) and j > i+2 for i, j in graph.items()) < 12):
        return None
    extra = [(i-guards[0], norm[i-16:i+18]) for i in graph if bytes(data[i:i+2]) in glyphs]
    if len(glyphs) > 1 or len(extra) != sum(glyphs.values()):
        return None
    signature = (flag, sorted(extra), norm[first:common], norm[lo:hi], norm[roots[-2]:pos])
    return signature, C.subtract([[start, pos]], gap)


def flag_scene_spans(retail, drafts, *, control=False):
    """Match a linked menu's continuation to a zero-based build via the second case."""
    if not drafts:
        return []
    block = scene_read_spans.SECTOR_BYTES
    headers = []
    lo = min(a for a, _ in drafts)
    hi = max(b for _, b in drafts)
    for match in re.finditer(rb'\x2b......\x2b......\x2b......\x17....',
                             retail[lo:hi], re.S):
        start = match.start()+lo
        origin = start+26-struct.unpack_from('<I', retail, start+10)[0]
        if lo <= origin <= start and not origin % block and start-origin < block:
            headers.append((origin, start-origin))
    spans = []
    for a, b in drafts:
        data = retail[a:b]
        end = draft_menu_pair(data)
        if not end:
            continue
        pos = (end+3) & ~3
        scene = flag_scene(data, DRAFT_LINK_BASE, pos)
        if not scene or any(data[end:pos]):
            continue
        signature, linked = scene
        matches = []
        for off, start in headers:
            if (off < b and off+len(data) > a) or off+len(data) > len(retail):
                continue
            relative = retail[off:off+len(data)]
            other = flag_scene(relative, 0, start)
            if other and other[0] == signature:
                matches.append((off, start, other[1]))
        if len(matches) != 1:
            continue
        off, start, peer = matches[0]
        spans.append([a+end, a+pos])
        spans.extend([a+x, a+y] for x, y in linked)
        spans.extend([off+x, off+y] for x, y in peer)
        if control:
            # Leave both selectors and the initial marker intact.
            relative = retail[off:off+len(data)]
            first = start+41+2
            last = peer[-1][1]
            for i in range(1, min(513, last-first)):
                shifted = relative[:first]+relative[first+i:last]+relative[first:first+i]+relative[last:]
                other = flag_scene(shifted, 0, start)
                if other and other[0] == signature:
                    raise ValueError('shifted flag program still matches the linked scene')
    return C.merge(spans)


def six_jump_scene(data, base):
    """Parse a word-aligned scene indexed by six consecutive jump records."""
    if len(data) < 32 or data[:30:5] != bytes([0x17])*6:
        return None
    targets = [struct.unpack_from('<I', data, i)[0]-base for i in range(1, 30, 5)]
    init, first, second, fourth, third, fifth = targets
    if not (32 == first < second < init < third < fourth < fifth < len(data)):
        return None
    marker = 0xf9 if base else 5
    roots = list(range(0, 30, 5))
    graph = script_graph(data, base, roots, draft_marks=bool(base))
    if not graph:
        return None
    # The extra program between the second jump target and initialization
    # has its own marker. The alternate image must agree on its full body.
    def after(start):
        while start in graph:
            start = graph[start]
        return (start+3) & ~3

    extra = after(second)
    if not second < extra < init or any(data[i] != marker for i in (first, second, extra, third, fourth, fifth)):
        return None
    # Each build clears flags, assigns zero and stores it into the following word.
    setup = init
    while setup in graph and data[setup] == 0x0d:
        setup = graph[setup]
    word = setup+14
    if ((word+7) & ~3 != third or setup not in graph
            or not data.startswith(struct.pack('<BBIBBBIB', 0x34, 15, 0, 0x3a, 15, 0, base+word, 1), setup)
            or any(data[word:third])):
        return None
    flags = [struct.unpack_from('<H', data, i+1)[0] for i in range(init, setup, 3)]
    if len(flags) != (2 if base else 3) or len(set(flags)) != len(flags):
        return None
    roots.append(extra)
    menus = after(fifth)
    stop = menus
    for _ in range(2 if base else 1):
        body = script_graph(data, base, [stop], draft_marks=bool(base))
        if not body:
            return None
        end = max(body.values())
        choices = [i for i, j in body.items() if data[i] == 0x19 and j == i+11]
        if (C.merge([[i, j] for i, j in body.items()]) != [[stop, end]]
                or len(choices) != 1 or data[choices[0]+1] != 2):
            return None
        if base:
            ok = end-6 in body and data.startswith(struct.pack('<BIB', 0x4c, base+end-6, 1), end-6)
        else:
            ok = end-7 in body and data.startswith(struct.pack('<BBIB', 0x2f, 0, end, 1), end-7)
        if not ok:
            return None
        roots.append(stop)
        stop = end
    graph = script_graph(data, base, roots, draft_marks=bool(base))
    if not graph or any(data[stop:]):
        return None
    intervals = C.merge([[i, j] for i, j in graph.items()]+[[word, word+4]])
    for (a, b), (c, _) in zip(intervals, intervals[1:]):
        if (b+3) & ~3 != c or any(data[b:c]):
            return None
    if intervals[-1][1] != stop or any(i % 4 for i in targets):
        return None
    norm = normalized_draft_code(data, base, graph)
    if norm is None:
        return None
    return (targets[:3], flags[:2], norm[first:init], norm[third:menus]), stop


def six_jump_spans(retail, drafts, *, control=False):
    """Pair six-jump images across different flag counts and menu endings."""
    block = scene_read_spans.SECTOR_BYTES
    variants = []
    if not drafts:
        return []
    for i in range(min(a for a, _ in drafts), max(b for _, b in drafts), block):
        if retail[i] == 0x17:
            parsed = six_jump_scene(retail[i:i+block], 0)
            if parsed:
                variants.append((i, parsed))
    spans = []
    for a, b in drafts:
        if b-a != block:
            continue
        parsed = six_jump_scene(retail[a:b], DRAFT_LINK_BASE)
        if not parsed:
            continue
        peers = [(i, n) for i, (key, n) in variants if key == parsed[0] and a != i]
        if len(peers) != 1:
            continue
        for (start, length), base in zip([(a, parsed[1]), peers[0]], [DRAFT_LINK_BASE, 0]):
            spans.append([start, start+length])
            if control:
                data = retail[start:start+block]
                for i in range(1, min(513, length-32)):
                    shifted = data[:32]+data[32+i:length]+data[32:32+i]+data[length:]
                    if six_jump_scene(shifted, base):
                        raise ValueError('rotated body still satisfies the six-jump header')
    return C.merge(spans)


def assembler_prefix(data):
    """Validate source directives up to a power-of-two cut before an eight-jump table."""
    end = data.find(b'\x17')
    if (end < 64 or end & (end-1) or end+40 > len(data)
            or data[end:end+40:5] != bytes([0x17])*8):
        return None
    targets = [struct.unpack_from('<I', data, i)[0] for i in range(end+1, end+40, 5)]
    if len(set(targets)) != 8 or not end+40 <= min(targets) <= max(targets) < len(data):
        return None
    lines = data[:end].split(b'\r\n')
    if (len(lines) != 13 or lines[0] != b'\tsection .data' or lines[8] != b'\tMODULE'
            or lines[9] != b'\tDB\t24' or lines[12] != b'\tDB'):
        return None
    include = re.fullmatch(rb'\tinclude\t([a-z]+)1\.equ', lines[1])
    export = re.fullmatch(rb'\txdef\t([a-z]_[a-z_]+)', lines[3])
    if not include or not export or lines[2] != b'\tinclude\t'+include[1]+b'2.equ':
        return None
    if len(set(lines[4:7])) != 3 or any(not re.fullmatch(rb'\txref\t[a-z_]+', line) for line in lines[4:7]):
        return None
    # The exported label names the module. After the conditional opcode,
    # the next two expressions emit the low and high bytes of its flag.
    name = export[1]
    flag = b'F'+name[1:]
    if (lines[7] != name+b':' or lines[10] != b'\tDB\t('+flag+b')&$ff'
            or lines[11] != b'\tDB\t(('+flag+b')>>$08)&$ff'):
        return None
    return end


def assembler_prefix_spans(retail, drafts, *, control=False):
    spans = []
    if not drafts:
        return []
    block = scene_read_spans.SECTOR_BYTES
    for a in range(min(x for x, _ in drafts), max(y for _, y in drafts), block):
        if not retail.startswith(b'\tsection ', a):
            continue
        data = retail[a:a+2*block]
        end = assembler_prefix(data)
        if end is None:
            continue
        if control:
            # Preserve line boundaries, directives, punctuation and jump records.
            operands = re.finditer(rb'\t(?:include|xdef|xref|DB)\t([^\r\n]+)', data[:end])
            letters = [i for item in operands for i in range(*item.span(1)) if 97 <= data[i] <= 122]
            rng = random.Random(0)
            copy = bytearray(data)
            for _ in range(512):
                for i, j in zip(letters, rng.sample(letters, len(letters))):
                    copy[i] = data[j]
                if assembler_prefix(copy):
                    raise ValueError('shuffled operands still agree with the exported symbol')
        spans.append([a, a+end])
    return spans


def eight_jump_scene(data, base, start):
    """Resolve the switch, both variable stores and all eight entry programs."""
    if start < 0 or start+40 > len(data) or data[start:start+40:5] != bytes([0x17])*8:
        return None
    roots = list(range(start, start+40, 5))
    targets = [struct.unpack_from('<I', data, i+1)[0]-base for i in roots]
    init, next_entry, *_, switch = targets
    table = switch+16
    if (len(set(targets)) != 8 or not start+40 <= min(targets) or max(targets) >= len(data)
            or not init < switch or next_entry != table+13 or data[next_entry-1] != 1):
        return None
    # Load the word stored by initialization, then use it to select one
    # of three addresses immediately following the indirect jump.
    var = struct.unpack_from('<I', data, switch+3)[0]
    if not data.startswith(struct.pack('<BBBIBBBIBB', 0x36, 1, 0, var, 0x47, 0, 1, base+table, 0x48, 0), switch):
        return None
    word = var-base
    second = (word+7) & ~3
    if not max(targets) < word < second <= len(data)-4 or any(data[word:second+4]):
        return None
    arms = [x-base for x in struct.unpack_from('<3I', data, table)]
    if len(set(arms)) != 3 or not all(start+40 <= i < init and not i % 4 for i in arms):
        return None
    def build(entries):
        return script_graph(data, base, entries, dispatch=(switch+7,), draft_marks=bool(base))

    graph = build(roots+arms)
    stores = [struct.unpack_from('<I', data, i+3)[0]-base for i in sorted(graph)
              if init <= i < switch and data[i:i+3] == bytes([0x3a, 15, 0])]
    if stores != [word, second] or switch-1 not in graph or data[switch-1] != 1:
        return None
    # One additional subroutine ends just before the initialization entry.
    helper = (max(j for j in graph.values() if j <= init)+3) & ~3
    if helper >= init or data[helper:helper+2] != bytes([0x31, 15]):
        return None
    graph = build(roots+arms+[helper])
    if not graph:
        return None
    end = max(graph.values())
    records = [[table, next_entry], [word, second+4]]
    code = C.merge([[i, j] for i, j in graph.items()])
    if (C.intersection(records, code) or end <= second+4 or data[end-1] != 0x16
            or any(data[end:])):
        return None
    holes = C.subtract([[start, end]], C.merge(code+records))
    align = [[a, b] for a, b in holes if (a+3) & ~3 == b]
    extra = C.subtract(holes, align)
    if len(extra) != int(bool(base)):
        return None
    if not base:
        return end, align, None, graph
    if any(any(data[a:b]) for a, b in align):
        return None
    # The linked image has two additional menus. They are identical after
    # replacing their addresses, including each self-addressed final call.
    a, b = extra[0]
    mid = (a+b)//2
    if (b-a) % 4 or not start+40 <= a < b <= init:
        return None
    bodies = []
    for lo, hi in ((a, mid), (mid, b)):
        menu = build([lo])
        if (hi-6 not in menu or not data.startswith(struct.pack('<BIB', 0x4c, base+hi-6, 1), hi-6)
                or C.merge([[i, j] for i, j in menu.items()]) != [[lo, hi]]
                or sum(data[i] == 0x19 and j == i+11 for i, j in menu.items()) != 1):
            return None
        norm = normalized_draft_code(data, base, menu)
        if norm is None:
            return None
        bodies.append(norm[lo:hi])
    if bodies[0] != bodies[1]:
        return None
    return end, align, (a, b), graph


def eight_jump_pair(linked, relative, prefix):
    """Rebuild the second image with the prefix inserted and the menus removed."""
    right = eight_jump_scene(relative, 0, prefix)
    if not right:
        return None
    left = eight_jump_scene(linked, DRAFT_LINK_BASE, 0)
    if not left:
        return None
    stop, align, (first, last), graph = left
    end, gaps, _, other = right

    def moved(i):
        return prefix+i-(last-first if i >= last else 0)

    if (moved(stop) != end or [[moved(a), moved(b)] for a, b in align] != gaps
            or {moved(i): moved(j) for i, j in graph.items()} != other):
        return None
    rebuilt = bytearray(linked[:stop])
    for i in graph:
        if linked[i] == 0xf9:
            rebuilt[i] = 5
    for match in re.finditer(struct.pack('<H', DRAFT_LINK_BASE >> 16), linked[:stop]):
        i = match.start()-2
        if first <= i < last:
            continue
        if i < 0:
            return None
        target = struct.unpack_from('<I', linked, i)[0]-DRAFT_LINK_BASE
        if target >= stop or first <= target < last:
            return None
        struct.pack_into('<I', rebuilt, i, moved(target))
    del rebuilt[first:last]
    spans = C.subtract([[prefix, end]], gaps)
    if any(rebuilt[a-prefix:b-prefix] != relative[a:b] for a, b in spans):
        return None
    return stop, spans, (first, last)


def eight_jump_spans(retail, drafts, sources, *, control=False):
    spans = PairedSpans()
    for a, b in drafts:
        if retail[a:a+40:5] != bytes([0x17])*8:
            continue
        linked = retail[a:b]
        for pos, start in sources:
            if pos < b and pos+len(linked) > a:
                continue
            relative = retail[pos:pos+len(linked)]
            prefix = start-pos
            pair = eight_jump_pair(linked, relative, prefix)
            if not pair:
                continue
            stop, peer, (cut, resume) = pair
            if control:
                # Keep every entry jump and the dispatch table in place.
                first = prefix+40
                init = struct.unpack_from('<I', relative, prefix+1)[0]
                for i in range(1, min(513, init-first)):
                    rotated = relative[:first]+relative[first+i:init]+relative[first:first+i]+relative[init:]
                    if eight_jump_pair(linked, rotated, prefix):
                        raise ValueError('rotated handlers still agree after relocation')
            spans.observed.append([a, a+stop])
            for x, y in peer:
                # Undo the prefix and the deletion of both menus.
                if x < prefix+cut:
                    spans.add(a+x-prefix, pos+x, min(y, prefix+cut)-x)
                if y > prefix+cut:
                    after = max(x, prefix+cut)
                    spans.add(a+after-prefix+resume-cut, pos+after, y-after)
    return spans


def scenario_draft(data):
    """Match the linked header, the flag tests and their numbered continuation records."""
    base = DRAFT_LINK_BASE
    stubs = draft_stub_end(data, 0)
    count = stubs//6-3
    first = stubs+7
    if not 3 <= count <= 16 or not data.startswith(struct.pack('<BBIB', 0x34, 16, base+first, 1), stubs):
        return None
    opening = script_graph(data, base, [first], draft_marks=True)
    if not opening:
        return None
    guards = max(opening.values())
    table = guards+7*(count-1)+5
    bodies = table+13*count
    if (bodies >= len(data) or guards-6 not in opening
            or not data.startswith(struct.pack('<BIB', 0x15, base+12, 1), guards-6)
            or not data.startswith(struct.pack('<BI', 0x17, base+table+13*(count-1)), table-5)):
        return None
    flag, = struct.unpack_from('<H', data, guards+1)
    if flag+count > 65536:
        return None
    labels = []
    for i in range(count):
        rec = table+13*i
        if i+1 < count and not data.startswith(struct.pack('<BHI', 0x2b, flag+i, base+rec), guards+7*i):
            return None
        op, reg, address, set_op, result, index, stop = struct.unpack_from('<BBIBBIB', data, rec)
        if (op, reg, set_op, result, index, stop) != (0x34, 16, 0x34, 15, i, 1):
            return None
        labels.append(address-base)
    if labels[0] != bodies or labels != sorted(set(labels)):
        return None
    graph = script_graph(data, base, [first]+labels, draft_marks=True)
    if not graph:
        return None
    end = max(graph.values())
    if C.merge([[i, j] for i, j in graph.items()]) != [[0, stubs], [first, guards], [bodies, end]]:
        return None
    # Every arm sets the corresponding flag and calls its own placeholder before parking.
    for i, stop in enumerate(labels[1:]+[end]):
        exit_ = struct.pack('<BHBIB', 0x0c, flag+i, 0x15, base+6*(i+3), 0x23)
        if stop-9 not in graph or not data.startswith(exit_, stop-9):
            return None
    return bodies, end


def scenario_draft_spans(retail, drafts, *, control=False):
    spans = []
    for a, b in drafts:
        data = retail[a:b]
        parsed = scenario_draft(data)
        if not parsed:
            continue
        bodies, end = parsed
        if control:
            for i in range(1, min(513, end-bodies)):
                shifted = data[:bodies]+data[bodies+i:end]+data[bodies:bodies+i]+data[end:]
                if scenario_draft(shifted):
                    raise ValueError('rotated scenario still fits the flag records')
        spans.append([a, a+end])
    return spans


def relinked_script_pair(linked, relative):
    """Compare independently placed scripts through the last relocated address, inclusive."""
    length = len(linked)
    if len(relative) != length or length < 128:
        return []
    # Both versions begin with two five-byte absolute jumps (vm_op_jump_absolute.c:5-9).
    for pos in (0, 5):
        if linked[pos] != 0x17 or relative[pos] != 0x17:
            return []
        offset = struct.unpack_from('<I', relative, pos + 1)[0]
        if not 10 <= offset < length or struct.unpack_from('<I', linked, pos + 1)[0] != DRAFT_LINK_BASE + offset:
            return []

    # Check every occurrence of the link page, including unaligned table words.
    adjusted = bytearray(linked)
    targets = set()
    end = 0
    page = struct.pack('<H', DRAFT_LINK_BASE >> 16)
    for match in re.finditer(page, linked):
        pos = match.start() - 2
        if pos < end:
            return []
        target = struct.unpack_from('<I', linked, pos)[0] - DRAFT_LINK_BASE
        if target >= length or struct.unpack_from('<I', relative, pos)[0] != target:
            return []
        targets.add(target)
        struct.pack_into('<I', adjusted, pos, target)
        end = pos + 4
    if len(targets) < 8 or end < 128:
        return []

    # The builds change a two-byte marker, preserving its index. Leave other
    # edits (including differences at word boundaries) with their prior status.
    differences = []
    for j in range(end):
        if adjusted[j] == relative[j]:
            continue
        if (adjusted[j] == 0xf9 and relative[j] == 5 and j + 1 < end
                and adjusted[j+1] == relative[j+1] < 64):
            continue
        differences.append([j, j+1])
    if 100 * len(differences) > 3 * end:
        return []
    return C.subtract([[0, end]], differences)


def relinked_script_spans(retail, drafts, *, control=False):
    """Require a unique, separate sector placement with the same initial jump pair."""
    block = scene_read_spans.SECTOR_BYTES
    prefixes = defaultdict(list)
    for off in range(0, len(retail) - 9, block):
        if retail[off] == retail[off+5] == 0x17:
            prefixes[bytes(retail[off:off+10])].append(off)
    spans = PairedSpans()
    for start, end in drafts:
        if retail[start] != 0x17 or retail[start+5] != 0x17:
            continue
        linked = retail[start:end]
        head = bytearray(linked[:10])
        head[3:5] = head[8:10] = bytes(2)
        candidates = [pos for pos in prefixes.get(bytes(head), []) if pos + len(linked) <= start or pos >= end]
        if len(candidates) != 1:
            continue
        peer = candidates[0]
        relative = retail[peer:peer+len(linked)]
        common = relinked_script_pair(linked, relative)
        if common and control:
            # Preserve both jump records and shift the rest independently.
            for n in range(1, min(513, len(relative) - 10)):
                shifted = relative[:10] + relative[10+n:] + relative[10:10+n]
                if relinked_script_pair(linked, shifted):
                    raise ValueError('shifted draft scene still satisfies the link and content checks')
        for a, b in common:
            spans.add(start+a, peer+a, b-a)
    return spans


def moved_script_block(linked, relative, delta, refs):
    """Check a common displacement for both pointer locations and targets."""
    matches = [(i, v) for i, v in refs if v < len(linked) and 0 <= delta+i <= len(relative)-4
               and 0 <= v+delta < len(relative)
               and struct.unpack_from('<I', relative, i+delta)[0] == v+delta]
    if len(matches) < 12 or len({v for _, v in matches}) < 8:
        return []
    # Bound both copies by the referenced bytes and the pointer operands.
    first = min(min(i, v) for i, v in matches)
    last = max(max(i+4, v+1) for i, v in matches)
    if last-first < 256:
        return []
    adjusted = bytearray(linked)
    outside = []
    end = 0
    for i, target in refs:
        if i+4 <= first or i >= last:
            continue
        if i < max(first, end) or i+4 > last:
            return []
        end = i+4
        if not first <= target < last:
            outside.append([i, end])
            continue
        if struct.unpack_from('<I', relative, i+delta)[0] != target+delta:
            return []
        struct.pack_into('<I', adjusted, i, target+delta)
    # As for the whole-image pairs, accept the changed marker only if the
    # following index is the same. Omit every other edit and external pointer.
    edits = []
    for i in range(first, last):
        if adjusted[i] != relative[i+delta] and not (
                adjusted[i] == 0xf9 and relative[i+delta] == 5 and i+1 < last
                and adjusted[i+1] == relative[i+1+delta] < 64):
            edits.append([i, i+1])
    holes = C.merge(outside + edits)
    if C.size(holes)*100 > 3*(last-first):
        return []
    return C.subtract([[first, last]], holes)


def moved_script_spans(retail, drafts, *, control=False):
    """Identify shifted sections between linked and zero-based draft images.

    A pointer at i targeting v has the same i-v in both copies. The alternate
    image base is sector aligned, so index relative words by that residue.
    """
    if not drafts:
        return PairedSpans()
    lo = min(a for a, _ in drafts)
    hi = max(b for _, b in drafts)
    block = scene_read_spans.SECTOR_BYTES
    index = defaultdict(list)
    for match in re.finditer(rb'(?=..\x00\x00)', retail[lo:hi], re.S):
        off = lo + match.start()
        value, = struct.unpack_from('<H', retail, off)
        if 0 < value <= off-lo:
            index[(off-value) % block].append((off, value))
    candidates = []
    page = struct.pack('<H', DRAFT_LINK_BASE >> 16)
    for a, b in drafts:
        data = retail[a:b]
        refs = []
        counts = Counter()
        for match in re.finditer(page, data):
            i = match.start()-2
            if i < 0:
                continue
            value, = struct.unpack_from('<H', data, i)
            refs.append((i, value))
            if value >= len(data):
                continue
            for off, other in index[(i-value) % block]:
                shift = other - value
                base = off-i-shift
                if (shift and base >= lo and 0 <= i+shift <= 0xfffc and
                        (base >= b or base+shift+len(data) <= a)):
                    counts[base, shift] += 1
        for (base, shift), n in counts.items():
            if n < 12:
                continue
            other = retail[base:min(base+65536, hi, a if base < a else hi)]
            # Some internal pointers cross the descriptor end. Admit one
            # additional sector only if a consecutive array of four such
            # pointers agrees with the independent copy, including the shift.
            addresses = {i for i, v in refs if len(data) <= v < len(data)+block
                         and 0 <= i+shift <= len(other)-4
                         and struct.unpack_from('<I', other, i+shift)[0] == v+shift}
            cross = any(all(i+4*j in addresses for j in range(4)) for i in addresses)
            extended = (cross and b+block <= hi and not any(b <= x < b+block for x, _ in drafts))
            linked = retail[a:b+block] if extended else data
            if base < a+len(linked) and base+shift+len(linked) > a:
                continue
            pointers = refs.copy()
            if extended:
                for match in re.finditer(page, linked[len(data):]):
                    i = len(data) + match.start()-2
                    pointers.append((i, struct.unpack_from('<H', linked, i)[0]))
            parts = moved_script_block(linked, other, shift, pointers)
            if not parts:
                continue
            both = [[origin+i, origin+j] for origin in (a, base+shift) for i, j in parts]
            candidates.append((C.merge(both), a, base+shift, linked, other, shift, pointers, parts))

    spans = PairedSpans()
    for idx, (both, start, peer, linked, other, shift, refs, parts) in enumerate(candidates):
        # Repetitive tables can fit more than one displacement. Neither
        # placement is evidence for an otherwise unverified edit.
        if any(C.intersection(both, entry[0]) for j, entry in enumerate(candidates) if j != idx):
            continue
        if control:
            left, right = parts[0][0]+shift, parts[-1][1]+shift
            for k in range(1, min(513, right-left)):
                rotated = other[:left] + other[left+k:right] + other[left:left+k] + other[right:]
                if moved_script_block(linked, rotated, shift, refs):
                    raise ValueError('shifted section still agrees with linked addresses')
        for x, y in parts:
            spans.add(start+x, peer+x, y-x)
    return spans


def draft_dispatch_group(data, tables, shift=0):
    """Reject a whole table if any of its handlers fails to parse."""
    roots, records, variables = [], [], set()
    count = 0
    for first, end, slot, init, targets in tables:
        values = [v+shift for v in targets]
        if any(v >= len(data) or data[v] not in (1, 5, 8, 0x18, 0x81) for v in values):
            continue
        if not script_graph(data, 0, values, extra_glyphs=Counter()):
            continue
        roots.extend(values)
        count += 1
        variables.add(slot)
        records.extend(([init, init+20], [first, end], [slot, slot+4]))
    if len(variables) < 3 or count < 4 or 5*count < 4*len(tables) or len(set(roots)) < 12:
        return []
    # Reconcile shared destinations and prevent a branch entering an operand
    # or the dispatch records. Permit only one repeated nonstandard glyph.
    glyphs = Counter()
    graph = script_graph(data, 0, roots, extra_glyphs=glyphs)
    if not graph or len(glyphs) > 1 or any(n < 3 for n in glyphs.values()):
        return []
    unique = set(map(tuple, records))
    records = C.merge(records)
    if C.size(records) != sum(b-a for a, b in unique):
        return []
    code = C.merge([[a, b] for a, b in graph.items()])
    if C.intersection(records, code):
        return []
    return C.merge(records + code)


def draft_handler_tables(retail, drafts):
    """Link selector initialization, switch tables and their relative addresses.

    Some drafts omit the immediate index of opcode 0x36. This checks their
    layout only. The seven-byte instruction remains mandatory for the VM.
    """
    if not drafts:
        return {}
    lo = min(a for a, _ in drafts)
    hi = max(b for _, b in drafts)
    # The first load, with either spelling of the index, supplies the
    # index variable of the second. The jump uses the latter's result.
    switch = re.compile(rb'\x36([\x00-\x0f])\x00?(..\x00\x00)\x47([\x00-\x0f])\1(..\x00\x00)\x48\3', re.S)
    setup = re.compile(rb'\x0d..\x0d..\x34\x0f\x00{4}\x3a\x0f\x00(..\x00\x00)\x01', re.S)
    groups = defaultdict(list)
    for match in switch.finditer(retail, lo, hi):
        table = struct.unpack('<I', match[4])[0]
        base = match.end() - table
        if base % scene_read_spans.SECTOR_BYTES or not lo <= base < match.start():
            continue
        start = match.start() - base
        word = struct.unpack('<I', match[2])[0]
        if (not table+4 <= word <= min(65532, hi-base-4)
                or any(retail[base+word:base+word+4])):
            continue
        options = [m.start()-base for m in setup.finditer(retail, max(base, match.start()-512), match.start())
                   if m[1] == match[2]]
        if len(options) != 1:
            continue
        targets = []
        pos = table
        while pos+4 <= word and len(targets) < 32:
            target, = struct.unpack_from('<I', retail, base+pos)
            if not 4 <= target < min(65536, hi-base):
                break
            targets.append(target)
            pos += 4
        if not targets or pos == word or retail[base+pos] not in (1, 0x17, 0x36):
            continue
        end = pos + (retail[base+pos] == 1)
        groups[base].append((start, end, word, options[0], targets))

    return groups


def draft_dispatch_spans(retail, drafts, *, control=False):
    """Reconcile all handlers in each sufficiently large image."""
    spans = []
    if not drafts:
        return spans
    hi = max(b for _, b in drafts)
    for base, tables in draft_handler_tables(retail, drafts).items():
        if len(tables) < 4:
            continue
        data = retail[base:min(hi, base+65536)]
        parts = draft_dispatch_group(data, tables)
        if parts and control:
            for i in range(1, 513):
                if draft_dispatch_group(data, tables, i):
                    raise ValueError('shifted handler offsets still form a dispatch group')
        spans.extend([base+a, base+b] for a, b in parts)
    return C.merge(spans)


def bounded_messages(data, origin, glyphs):
    """Fit complete messages and their word alignment between independently checked entries."""
    pos, starts, graph = 0, [], {}
    while pos < len(data):
        if pos in graph:
            pos = graph[pos]
        elif not data[pos]:
            aligned = ((origin+pos+3) & ~3)-origin
            if pos >= aligned or aligned > len(data) or any(data[pos:aligned]):
                return False
            pos = aligned
        else:
            if data[pos] not in (5, 0x0b, 0x18, 0x81) or len(starts) >= 64:
                return False
            part = script_graph(data, origin, [pos], extra_glyphs=Counter())
            if not part:
                return False
            graph.update(part)
            starts.append(pos)
    extra = Counter()
    graph = script_graph(data, origin, starts, extra_glyphs=extra)
    if not graph or extra.keys()-glyphs.keys():
        return False
    chars = 0
    for i, j in graph.items():
        op = data[i]
        if 0x80 <= op < 0xfd:
            chars += 1
        elif op not in (0, 1, 5, 8, 0x0a, 0x0b, 0x11, 0x17, 0x18, 0x19, 0xfe):
            return False
        elif (op == 5 and data[i+1] >= 64) or (op == 0x19 and j == i+2):
            return False
        elif not op and any(data[j:]):
            return False
    return (chars >= 24 and any(data[i] in (5, 0x19) for i in graph)
            and any(data[i] == 1 for i in graph))


def draft_message_spans(retail, drafts, dispatch, *, control=False):
    """Use only the starts and ends from the accepted dispatch groups."""
    spans = []
    for base, tables in draft_handler_tables(retail, drafts).items():
        if len(tables) < 4:
            continue
        data = retail[base:base+65536]
        entries, inits, words = [], set(), set()
        for start, end, word, init, targets in tables:
            if not C.subtract([[base+start, base+end]], dispatch):
                entries.extend(targets)
                inits.add(init)
                words.add(word+4)
        glyphs = Counter()
        graph = script_graph(data, 0, entries, extra_glyphs=glyphs)
        if (not graph or len(glyphs) > 1 or any(n < 3 for n in glyphs.values())
                or C.subtract(C.merge([[base+i, base+j] for i, j in graph.items()]), dispatch)):
            raise ValueError('unresolved draft dispatch boundaries')
        limits = [[base+min(graph), base+max(graph.values())]]
        for a, b in C.subtract(limits, dispatch):
            lo, hi = a-base, b-base
            part = retail[a:b]
            if ((lo+3) & ~3 == hi and not any(part)
                    and (lo in words or (lo-1 in graph and data[lo-1] in (0, 1)))
                    and (hi in inits or hi in graph)):
                spans.append([a, b])
            elif bounded_messages(part, lo, glyphs):
                spans.append([a, b])
                if control:
                    rand = random.Random(lo)
                    sample = bytearray(part)
                    for _ in range(512):
                        rand.shuffle(sample)
                        if bounded_messages(sample, lo, glyphs):
                            raise ValueError('shuffled bounded messages still parse')
    return C.merge(spans)


def draft_prompt(data, start, end, complete, *, pair):
    """Match the two option markers of an intact sibling up to its choice opcode.

    The temporary stop is a boundary probe. It consumes no input and has
    no bearing on whether the unfinished script itself can execute.
    """
    if not 0 <= start < end <= len(data):
        return False
    probe = data[start:end]+bytes([1])
    parsed = script_graph(probe, start, [0])
    sibling = script_graph(data, 0, [complete], extra_glyphs=Counter())
    menus = [i for i, j in sibling.items() if data[i] == 0x19 and j == i+11]
    if (len(menus) != 1 or len(probe)-1 not in parsed or
            C.size(C.merge([[i, j] for i, j in parsed.items()])) != len(probe)):
        return False
    targets = struct.unpack_from('<II', data, menus[0]+3)
    if len(set(targets)) != 2 or any(data[at] != 8 for at in targets):
        return False
    types = [probe[i] for i in sorted(parsed)[:-1] if not 0x80 <= probe[i] < 0xfd]
    before = [data[i] for i in sorted(sibling) if i < menus[0] and data[i] < 0x80]
    layout = [0x11, 8, 0x0b, 0x0a, 0x0b]+([0x0a] if pair else [])
    return (len(parsed)-1-len(types) >= 24 and types[-len(layout):] == before[-len(layout):] == layout
            and types.count(0x0b) == 2 and all(v in (5, 8, 10, 11, 17, 0xfe) for v in types))


def partial_menu(data, start, stop, complete, glyphs, *, pair):
    """Two stored fragments. Do not accept either form as normal VM input."""
    if not 0 <= start < stop <= len(data):
        return False
    if pair:
        # Both targets and both adjacent clear/stop arms are present.
        # The preceding choice opcodes are absent. Compare the entire
        # tail with the next intact menu, accounting for the two offsets.
        pos = start+len(data[start:stop].rstrip(b'\0'))-12
        if pos <= start or (pos+15) & ~3 != stop:
            return False
        sibling = script_graph(data, 0, [complete])
        menus = [i+3 for i, j in sibling.items() if data[i] == 0x19 and j == i+11]
        if len(menus) != 1:
            return False
        for at in (pos, menus[0]):
            tail = struct.pack('<II4B', at+10, at+8, 8, 1, 8, 1)
            if not data.startswith(tail, at):
                return False
    else:
        # Two options, just one stored address. It lands exactly at
        # the clear instruction before the single surviving response.
        choices = [m.start() for m in re.compile(rb'\x19\x02\x1a').finditer(data, start, stop)]
        if len(choices) != 1:
            return False
        pos = choices[0]
        if (pos+8 >= stop or not data.startswith(struct.pack('<IB', pos+7, 8), pos+3)
                or not bounded_messages(data[pos+8:stop], pos+8, glyphs)):
            return False
    return draft_prompt(data, start, pos, complete, pair=pair)


def interrupted_group(data, lo, hi, roots, glyphs):
    """Bound both incomplete alternatives by table addresses and checked neighbors."""
    if (not 0 <= lo < hi < len(data) or not all(lo <= i < hi for i in roots)
            or sorted(set(roots)) != roots or any(data[i] not in (5, 0x81) for i in roots)):
        return False
    if len(roots) == 3:
        first, middle, last = roots
        if not partial_menu(data, middle, last, last, glyphs, pair=True):
            return False
        # Preceding pair of complete menus calls six consecutive self-addressed stubs.
        one = (lo+3) & ~3
        if one+5 > first or any(data[lo:one]) or data[one] != 0x15:
            return False
        stub, = struct.unpack_from('<I', data, one+1)
        if not one < stub <= first-36:
            return False
        q = script_graph(data, 0, [one])
        two = max((j for j in q.values() if j <= stub), default=0)
        if not one < two < stub or data[two] != 0x15:
            return False
        full = script_graph(data, 0, [one, two])
        if (C.merge([[i, j] for i, j in full.items()]) != [[one, stub+36]]
                or any(not data.startswith(struct.pack('<BIB', 0x4c, i, 0x16), i)
                       for i in range(stub, stub+36, 6))):
            return False
        start = (stub+39) & ~3
        return (not any(data[stub+36:start]) and bounded_messages(data[start:first], start, glyphs)
                and bounded_messages(data[first:middle], first, glyphs)
                and bounded_messages(data[last:hi], last, glyphs))
    if len(roots) == 5:
        first, second, third, fourth, last = roots
        if not partial_menu(data, fourth, last, first, glyphs, pair=False):
            return False
        # An extra line immediately precedes the following checked entry.
        pos = data.rfind(bytes([1]), last, hi)+1
        if not last < pos < hi or data[hi-1] != 10 or data[hi] != 5:
            return False
        tail = script_graph(data, 0, [pos])
        if hi not in tail or any(not 0x80 <= data[i] < 0xfd for i in tail if i < hi-1):
            return False
        return (bounded_messages(data[lo:second], lo, glyphs)
                and bounded_messages(data[second:third], second, glyphs)
                and bounded_messages(data[third:fourth], third, glyphs)
                and bounded_messages(data[last:pos], last, glyphs))
    return False


def interrupted_spans(retail, drafts, dispatch, *, control=False):
    found = []
    for base, tables in draft_handler_tables(retail, drafts).items():
        if len(tables) < 4:
            continue
        data = retail[base:base+65536]
        missing, entries = [], []
        for start, end, word, init, roots in tables:
            if C.subtract([[base+start, base+end]], dispatch):
                missing.append((start, end, word, init, roots))
            else:
                entries.extend(roots)
        if (len(missing) != 2 or missing[0][2:4] != missing[1][2:4]
                or [len(t[4]) for t in missing] != [3, 5]):
            continue
        glyphs = Counter()
        graph = script_graph(data, 0, entries, extra_glyphs=glyphs)
        if not graph or len(glyphs) > 1 or any(n < 3 for n in glyphs.values()):
            raise ValueError('unresolved siblings of draft menu fragments')
        bounds = C.subtract([[base+min(graph), base+max(graph.values())]], dispatch)
        for start, end, _, _, roots in missing:
            sides = [(a-base, b-base) for a, b in bounds if a <= base+roots[0] < b]
            if len(sides) != 1 or not interrupted_group(data, *sides[0], roots, glyphs):
                raise ValueError('inconsistent draft menu fragment')
            lo, hi = sides[0]
            found.extend(([base+lo, base+hi], [base+start, base+end]))
            if control:
                for shift in range(1, 513):
                    if interrupted_group(data, lo, hi, [x+shift for x in roots], glyphs):
                        raise ValueError('shifted draft menu fragments still fit')
    if len(found) != 4:
        raise ValueError('missing paired draft menu groups')
    return C.merge(found)


def post_table_programs(data, sections, shift=0):
    """Between a dispatch's final handler address and its variable are direct jumps."""
    targets, records = [], []
    for lo, word in sections:
        if not 0 <= lo < word <= len(data)-4 or any(data[word:word+4]):
            return []
        pos = lo
        while pos < word:
            if pos+5 > word or data[pos] != 0x17:
                return []
            addr = struct.unpack_from('<I', data, pos+1)[0]+shift
            if addr % 4 or addr >= len(data) or data[addr] not in (5, 0x81):
                return []
            targets.append(addr)
            pos += 5
            if pos < word and data[pos] == 1:
                pos += 1
        records.append([lo, word])
        end = (word+7) & ~3
        if end in targets and not any(data[word+4:end]):
            records[-1][1] = end
    if len(sections) < 3 or len(targets) < 8 or len(set(targets)) != len(targets):
        return []
    graph = script_graph(data, 0, targets)
    if not graph:
        return []
    parts = []
    for target in targets:
        q = script_graph(data, 0, [target])
        end = max(q.values())
        if (len(q) < 12 or q.get(end-1) != end or data[end-1] != 1
                or C.merge([[i, j] for i, j in q.items()]) != [[target, end]]):
            return []
        parts.append([target, end])
    spans = records+parts
    if sum(y-x for x, y in spans) != C.size(C.merge(spans)):
        return []
    return C.merge(spans)


def post_table_spans(retail, drafts, dispatch, *, control=False):
    spans = []
    for base, tables in draft_handler_tables(retail, drafts).items():
        data = retail[base:base+65536]
        sections = [(end, word) for start, end, word, _, _ in tables
                    if end < word and data[end] == 0x17 and
                    not C.subtract([[base+start, base+end], [base+word, base+word+4]], dispatch)]
        parts = post_table_programs(data, sections)
        if not parts:
            continue
        spans.extend([base+x, base+y] for x, y in parts)
        if control:
            for shift in range(4, 2049, 4):
                if post_table_programs(data, sections, shift):
                    raise ValueError('shifted direct targets still parse')
    return C.merge(spans)


def draft_series(data, origin, assets, glyphs):
    """Fit a sequence ending on a word boundary. Ignore inter-entry residue."""
    if not data or (origin+len(data)) % 4:
        return []
    pos, menus, marks = 0, 0, 0
    spans = []
    while pos < len(data):
        if data[pos] not in (5, 0x81, 0x82):
            aligned = ((origin+pos+3) & ~3)-origin
            if aligned <= pos:
                return []
            pos = aligned
            continue
        # Preserve already checked text fields with embedded single-byte
        # digits. Their bytes need not be reinterpreted as VM instructions.
        stop = data.find(bytes([1]), pos)
        if (stop >= pos+32 and data[stop-1] == 0x11 and data[pos] == 0x81
                and 0x19 not in data[pos:stop] and any(48 <= v <= 57 for v in data[pos:stop])
                and not C.subtract([[origin+pos, origin+stop+1]], assets)):
            pos = stop+1
            continue
        extra = Counter()
        graph = script_graph(data, origin, [pos], extra_glyphs=extra)
        if not graph:
            return []
        end = max(graph.values())
        if (len(graph) < 12 or sum(0x80 <= data[i] < 0xfd for i in graph) < 8
                or extra.keys()-glyphs.keys() or graph.get(end-1) != end or data[end-1] != 1):
            return []
        code = C.merge([[i, j] for i, j in graph.items()])
        for x, y in C.subtract([[pos, end]], code):
            # An unconditional jump can skip an extra message stop in
            # an independently verified field. Count only the graph.
            if (y != x+1 or data[x] != 1 or graph.get(x-5) != x or data[x-5] != 0x17
                    or C.subtract([[origin+x, origin+y]], assets)):
                return []
        for i, j in graph.items():
            op = data[i]
            if op == 5:
                if data[i+1] >= 64:
                    return []
                marks += 1
            elif op == 0x19:
                if j == i+2:
                    return []
                addresses = struct.unpack_from(f'<{data[i+1]}I', data, i+3)
                if any(data[t-origin] != 8 for t in addresses):
                    return []
                menus += 1
            elif not 0x80 <= op < 0xfd and op not in (1, 8, 10, 11, 17, 0x17, 0x18, 0xfe):
                return []
        spans.extend([origin+x, origin+y] for x, y in code)
        pos = end
    if not ((menus and C.size(spans) >= 128) or (len(spans) >= 2 and marks >= 2)):
        return []
    return spans


def draft_series_spans(retail, drafts, dispatch, assets, *, control=False):
    """Pair the unindexed initializers with their own variables and neighboring code."""
    spans = []
    setup = re.compile(rb'\x0d..\x0d..\x34\x0f\x00{4}\x3a\x0f\x00(..\x00\x00)\x01', re.S)
    for base, tables in draft_handler_tables(retail, drafts).items():
        if len(tables) < 4 or any(C.subtract([[base+i, base+j]], dispatch) for i, j, *_ in tables):
            continue
        data = retail[base:base+65536]
        targets = [x for *_, roots in tables for x in roots]
        glyphs = Counter()
        graph = script_graph(data, 0, targets, extra_glyphs=glyphs)
        if not graph or len(glyphs) > 1 or any(n < 3 for n in glyphs.values()):
            continue
        first, limit = min(graph), max(graph.values())
        local = [[i-base, j-base] for i, j in C.intersection([[base+first, base+limit]], assets)]
        holes = C.subtract([[base+first, base+limit]], dispatch)
        ranges, records, required = [], [], set()
        for a, b in holes:
            lo, hi = a-base, b-base
            cuts = [m for m in setup.finditer(data, lo, hi)
                    if struct.unpack('<I', m[1])[0] == m.end()]
            if cuts:
                if len(cuts) != 1:
                    raise ValueError('multiple draft variables between handlers')
                start, word = cuts[0].span()
                tail = (word+7) & ~3
                common = {t[3] for t in tables if data[t[3]:t[3]+15] == data[start:start+15]}
                if len(common) < 2 or tail >= hi or any(data[word:tail]):
                    raise ValueError('bad standalone draft variable')
                records.append([start, tail])
                required.add(tail)
                prior = (lo+3) & ~3
                if prior < start and not start % 4:
                    ranges.append((prior, start))
                # One dispatch sets two more flags before writing the
                # variable. Its initial flag pair matches this initializer.
                if (hi in {t[3] for t in tables} and hi-6 > tail and
                        data[hi-6:hi] == data[start:start+6] and not (hi-6) % 4):
                    records.append([hi-6, hi])
                    hi -= 6
                ranges.append((tail, hi))
            elif (hi in targets and lo-1 in graph and data[lo-1] == 1 and data[lo] == 5
                  and b-a >= 128 and b % 4 == 0):
                ranges.append((lo, hi))
        if len(required) < 2:
            continue
        for lo, hi in ranges:
            block = data[lo:hi]
            parts = draft_series(block, lo, local, glyphs)
            if not parts:
                continue
            required.discard(lo)
            spans.extend([base+i, base+j] for i, j in parts)
            if control:
                rand = random.Random(lo)
                sample = bytearray(block)
                for _ in range(512):
                    rand.shuffle(sample)
                    if draft_series(sample, lo, local, glyphs):
                        raise ValueError('shuffled draft series still fits')
        if required:
            raise ValueError('unresolved messages after standalone variable')
        spans.extend([base+i, base+j] for i, j in records)
    return C.merge(spans)


def draft_jump_rows(page):
    """Group consecutive five-byte jumps. Keep inter-row bytes separate."""
    rows = []
    pos = 0
    while pos < len(page):
        start, targets = pos, []
        while pos+5 <= len(page) and page[pos] == 0x17:
            targets.append(struct.unpack_from('<I', page, pos+1)[0])
            pos += 5
        if not targets or targets[0] % 4 or len(targets) > 16:
            return []
        rows.append((start, pos, targets))
        if not any(page[pos:]):
            break
        # Every entry block is word-aligned, with exactly three
        # intervening bytes after its zero-filled reserved space.
        end = pos
        while end < len(page) and not page[end]:
            end += 1
        pos = end+3
        if end <= rows[-1][1] or pos % 4 or pos >= len(page):
            return []
    starts = [targets[0] for _, _, targets in rows]
    all_targets = [x for _, _, targets in rows for x in targets]
    if (len(rows) < 8 or starts != sorted(set(starts)) or len(all_targets) < 24
            or len(set(all_targets)) != len(all_targets)):
        return []
    return rows


def bind_jump_rows(data, rows, tables, direct, series, shift=0):
    """Reconcile row starts, initializer prefixes and named jumps in the preceding image."""
    starts = {t[0] for t in tables}
    inits = {t[3] for t in tables}
    jumps = set()
    for _, end, word, _, _ in tables:
        if not 0 <= end <= word <= len(data)-4:
            return None
        pos = end
        while pos+5 <= word and data[pos] == 0x17:
            if not C.subtract([[pos, pos+5]], direct):
                jumps.add(pos)
            pos += 5
            if pos < word and data[pos] == 1:
                pos += 1
    parts, linked = [], set()
    for index, (_, _, roots) in enumerate(rows):
        first = roots[0]+shift
        limit = rows[index+1][2][0]+shift if index+1 < len(rows) else len(data)
        if not 0 <= first < limit <= len(data):
            return None
        for root in roots:
            i = root+shift
            if not first <= i < limit:
                return None
            if i in starts or i in jumps:
                if i == first:
                    return None
                continue
            if i != first:
                if i+3 in starts and data[i+2] == 8:
                    # One glyph and CLEAR before the indexed load.
                    if (not 0x80 <= data[i] < 0xfd
                            or script_graph(data[i:i+3]+bytes([1]), 0, [0]) != {0: 2, 2: 3, 3: 4}):
                        return None
                    parts.append([i, i+3])
                    continue
                if (data[i] != 5 or i != (first+28) & ~3 or data[first] != 1
                        or C.subtract([[i, i+2]], series)):
                    return None
                continue
            if data[i] == 0x81 and any(x == i for x, _ in series):
                continue
            if data[i] == 1:
                if C.subtract([[i+1, i+21]], series):
                    return None
                parts.append([i, i+1])
                i += 1
            if (data[i:i+1] == bytes([0x0d]) and i+20 <= limit and
                    not C.subtract([[i, i+20]], series) and
                    struct.unpack_from('<I', data, i+15)[0] == i+20):
                continue
            prefix = []
            while i not in inits and i+3 <= limit and data[i] == 0x0d:
                prefix.append(tuple(data[i+1:i+3]))
                i += 3
            if i not in inits:
                return None
            linked.add(i)
            if prefix:
                # A common pair already checked with its standalone setup,
                # or eight consecutive flag clear instructions.
                if (C.subtract([[first, i]], series)
                        and prefix != [(k, 0) for k in range(2, 10)]):
                    return None
                parts.append([first, i])
    return parts if linked == inits else None


def jump_directory(retail, drafts, dispatch, direct, series, *, control=False):
    block = scene_read_spans.SECTOR_BYTES
    lo, hi = min(a for a, _ in drafts), max(b for _, b in drafts)
    tables = draft_handler_tables(retail, drafts)
    matches = []
    for a in range(lo, hi, block):
        rows = draft_jump_rows(retail[a:a+block])
        if not rows:
            continue
        for base, group in tables.items():
            if (not base < a <= base+65536 or len(group) < 4 or
                    any(C.subtract([[base+i, base+j]], dispatch) for i, j, *_ in group)):
                continue
            data = retail[base:a]
            def local(spans):
                return [[x-base, y-base] for x, y in C.intersection(spans, [[base, a]])]

            args = data, rows, group, local(direct), local(series)
            parts = bind_jump_rows(*args)
            if parts is None:
                continue
            if control and any(bind_jump_rows(*args, shift) is not None for shift in range(1, 513)):
                raise ValueError('shifted jump directory still resolves')
            spans = [[a+i, a+j] for i, j, _ in rows]+[[base+i, base+j] for i, j in parts]
            matches.append((C.merge(spans), base, a, rows))
    if len(matches) != 1:
        raise ValueError('unresolved draft jump directory')
    return matches[0]


def jump_directory_copies(retail, directory, verified, *, control=False, structural=None):
    """Rebuild every three-byte gap from the same positions in one checked sector."""
    _, base, at, rows = directory
    block = scene_read_spans.SECTOR_BYTES
    holes = [(i-3, i) for i, _, _ in rows[1:]]
    if len(holes) != 8 or len({bytes(retail[at+x:at+y]) for x, y in holes}) != len(holes):
        return []

    def matches(pos):
        return all(retail[pos+x:pos+y] == retail[at+x:at+y] for x, y in holes)

    sources = [pos for pos in range(base, at, block) if matches(pos)]
    if len(sources) != 1:
        return []
    source = sources[0]
    if control and any(matches(source+shift) for shift in range(1, 513)):
        raise ValueError('shifted source still reproduces directory gaps')
    spans = []
    for x, y in holes:
        if not C.subtract([[source+x, source+y]], verified):
            spans.append([at+x, at+y])
        elif structural is not None:
            structural.append([at+x, at+y])
    return spans


def devkit_program(root, retail, rows, drafts):
    """The scene-index reader, caller and row loader share one registered draft."""
    names = name_inputs.table(root / 'config/names.tsv')
    callers = ('select_flag_row_and_load_scene_data', 'load_scene_data_block', 'invoke_indexed_runtime_operation')
    ends = [devkit_scene_reader(retail, rows, names, k) for k in callers]
    delta = ends[0][1]
    images = [(a, b) for a, b in drafts if a == DRAFT_LINK_BASE+delta]
    if len(images) != 1 or any(d != delta for _, d in ends):
        raise ValueError('inconsistent devkit scene reader addresses')
    a, b = images[0]
    data = retail[a:b]
    def address(name):
        return int(names[name].split('_', 1)[1], 16) - DRAFT_LINK_BASE

    # src/town/devkit/select_flag_row_and_load_scene_data.c:17-23 passes the selection
    # to both routines. Check the JAL targets in that order.
    entry = address(callers[0])
    for pos, name in zip((entry+0x64, entry+0x74), callers[1:]):
        target = (DRAFT_LINK_BASE+address(name)) >> 2 & 0x3ffffff
        if struct.unpack_from('<I', data, pos)[0] != 0xc000000 | target:
            raise ValueError('bad selection callback')
    return a, data, address


def scene_entry_files(data, table, indices, count):
    """Each eight-byte descriptor points at a reverse-ordered numbered path."""
    if (count < 6 or not 0 <= table < indices <= len(data)-count
            or table+count*8 != indices or max(data[indices:indices+count]) >= count):
        return None
    prefix = None
    paths = []
    for i in range(count):
        packed, ptr = struct.unpack_from('<II', data, table+i*8)
        start = ptr-DRAFT_LINK_BASE
        if not 0 <= start < table or start % 4:
            return None
        end = data.find(b'\0', start, min(table, start+128))
        if end < 0 or (end+1) % 4 or (paths and end+1 != paths[-1][0]):
            return None
        path = data[start:end]
        suffix = f'{i:02}.BIN'.encode()
        if not path.endswith(suffix) or not re.fullmatch(rb'(?:\\[a-z0-9]+)+\\[A-Z]+', path[:-len(suffix)]):
            return None
        if prefix is None:
            prefix = path[:-len(suffix)]
        if prefix+suffix != path:
            return None
        paths.append((start, packed))
    first, packed = paths[-1]
    if (not 4 <= first < table or any(x != packed for _, x in paths)
            or packed >> 23 != 1 or packed & 0x7fffff != (DRAFT_LINK_BASE+first-4) & 0x7fffff):
        return None
    end = indices+count
    if (end+3) & ~3 > len(data) or any(data[end:(end+3) & ~3]):
        return None
    return [[first, paths[0][0]+len(prefix)+len(suffix)+1], [table, (end+3) & ~3]]


def devkit_scene_files(program, *, control=False):
    a, data, address = program
    # src/town/devkit/invoke_indexed_runtime_operation.c uses LBU
    # and scales by eight. Bound its indices by the parallel row pointers.
    table, indices = address('devkit_runtime_scene_entries'), address('devkit_runtime_scene_entry_indices')
    reader = address('invoke_indexed_runtime_operation')
    if (struct.unpack_from('<H', data, reader+8)[0] != table
            or struct.unpack_from('<H', data, reader+24)[0] != indices):
        raise ValueError('moved devkit scene descriptors')
    lists = address('devkit_block_scene_row_tables')
    stop = address('devkit_block_list_busy_flag')
    words = [v for v, in struct.iter_unpack('<I', data[lists:stop])]
    if not words or words[-1] or not all(words[:-1]):
        raise ValueError('bad number of scene lists')
    count = len(words)-1
    first_row = words[0]-DRAFT_LINK_BASE
    if (not 0 < first_row <= len(data)-20
            or struct.unpack_from('<I', data, first_row+8)[0] != DRAFT_LINK_BASE+((indices+count+3) & ~3)):
        raise ValueError('scene files do not abut the first row target')
    spans = scene_entry_files(data, table, indices, count)
    if not spans:
        raise ValueError('invalid numbered devkit scene files')
    if control:
        rng = random.Random(0)
        records = [data[i:i+8] for i in range(table, indices, 8)]
        for _ in range(512):
            permuted = data[:table]+b''.join(rng.sample(records, count))+data[indices:]
            if scene_entry_files(permuted, table, indices, count):
                raise ValueError('shuffled scene files still match their indices')
    return [[a+x, a+y] for x, y in spans]


def scene_row_correspondence(left, right):
    """Match complete 20-byte lists and require a one-to-one change of addresses."""
    if len(left) != len(right) or len(left) % 20:
        return None
    links = {}
    lengths = []
    count = 0
    for i in range(0, len(left), 20):
        x, y = left[i:i+20], right[i:i+20]
        if x[:8] != y[:8] or x[12:] != y[12:]:
            return None
        if x[1] == DEVKIT_SCENE_ROW_END:
            if not count or x != y or x != bytes([0, 0x80])+bytes(18):
                return None
            lengths.append(count)
            count = 0
            continue
        ptr = struct.unpack_from('<I', x, 8)[0]-DRAFT_LINK_BASE
        offset = struct.unpack_from('<I', y, 8)[0]
        if ptr < 0 or not offset or links.setdefault(ptr, offset) != offset:
            return None
        count += 1
    if count or len(lengths) != 4 or len(set(links.values())) != len(links):
        return None
    return links


def scene_row_code(data, base, link, targets, functions):
    """Verify nine jumps to native call records, a default message and a looping event."""
    if len(targets) != 12:
        return None
    jumps, default, event = targets[:9], targets[9], targets[10]
    if not (jumps == list(range(jumps[0], jumps[0]+45, 5))
            and 12 <= jumps[0] and jumps[-1]+10 == default < len(data)
            and 0 < event <= len(data)-11):
        return None
    handlers = []
    for i in jumps:
        if data[i] != 0x17:
            return None
        handler = struct.unpack_from('<I', data, i+1)[0]-link
        if not 8 <= handler <= len(data)-8:
            return None
        op, ptr, jump, reg, stop = struct.unpack_from('<BIBBB', data, handler)
        if (op, jump, reg, stop) != (0x4c, 0x48, 15, 1) or base+ptr-link not in functions:
            return None
        handlers.append(handler)
    first = min(handlers)
    if (sorted(handlers) != list(range(first, first+72, 8))
            or not data.startswith(struct.pack('<BI', 0x17, link+default), default-5)):
        return None
    # The tenth record, immediately before the nine, invokes the initializer.
    lead = first-8
    if (data[lead:lead+3] != bytes([0x2e, 22, 0x4c]) or data[lead+7] != 1
            or base+struct.unpack_from('<I', data, lead+3)[0]-link not in functions):
        return None
    if (data[event] != 0x4c or base+struct.unpack_from('<I', data, event+1)[0]-link not in functions
            or not data.startswith(struct.pack('<BBI', 0x3e, 15, link+event), event+5)):
        return None
    graph = script_graph(data, link, [default, event])
    pieces = C.merge([[i, j] for i, j in graph.items()])
    if len(pieces) != 2 or any(data[b-1] != 1 for a, b in pieces):
        return None
    stops = dict(pieces)
    if default not in stops or event not in stops:
        return None
    return ([i-first for i in handlers], data[default:stops[default]], data[event+11:stops[event]], lead)


def devkit_full_rows(retail, program, rows, drafts, *, control=False):
    """Match a second compilation by the physical row table and its relative pointers."""
    a, data, address = program
    functions = {row['foff'] for row in rows if row['container'] == 'town'
                 and row.get('foff') is not None and (row.get('true_name') or '').startswith('func_')}
    table = address('devkit_block_scene_row_tables')
    limit = address('devkit_block_list_busy_flag')
    pointers = [x-DRAFT_LINK_BASE for x, in struct.iter_unpack('<I', data[table:limit-4])]
    first = min(pointers)
    left = data[first:table]
    matches = []
    block = scene_read_spans.SECTOR_BYTES
    lo = min(i for i, _ in drafts)
    hi = max(j for _, j in drafts)
    for match in re.finditer(re.escape(left[:8]), retail[lo:hi]):
        pos = lo+match.start()
        end = pos+len(left)
        if end+limit-table > hi or a <= pos < a+len(data):
            continue
        values = [x for x, in struct.iter_unpack('<I', retail[end:end+limit-table-4])]
        b = pos-min(values)
        if (b < lo or b % block or b == a or end-b > 65536
                or values != [pos-b+x-first for x in pointers]
                or any(retail[end+limit-table-4:end+limit-table])):
            continue
        right = retail[pos:end]
        links = scene_row_correspondence(left, right)
        if not links or len(links) != 12:
            continue
        x = sorted(links)
        y = [links[k] for k in x]
        linked = scene_row_code(data, a, DRAFT_LINK_BASE, x, functions)
        peer = retail[b:end]
        relative = scene_row_code(peer, b, 0, y, functions)
        if not linked or not relative or linked[:3] != relative[:3]:
            continue
        # The common row target ends exactly at the list. The other
        # layout inserts two zero words before the final field.
        if (x[-1]+20 != first or b+y[-1]+28 != pos
                or data[x[-1]:first] != peer[y[-1]:y[-1]+16]+peer[y[-1]+24:y[-1]+28]
                or any(peer[y[-1]+16:y[-1]+24])):
            continue
        if (x[0] != 12 or data[4:12] != data[linked[3]:linked[3]+8]
                or struct.unpack_from('<I', data)[0] != DRAFT_LINK_BASE+address('dev_copy_overlay_work_and_trace_47')
                or a+address('dev_copy_overlay_work_and_trace_47') not in functions
                or not peer.startswith(struct.pack('<BI', 0x17, relative[3]), y[0]-5)
                or b+struct.unpack_from('<I', peer, y[0]-9)[0] not in functions):
            continue
        stop = x[9]+len(linked[1])
        if any(data[stop:(stop+3) & ~3]):
            continue
        matches.append((x[-1], (stop+3) & ~3, right, b+relative[3], b, pos, a+linked[3]))
    if len(matches) != 1:
        raise ValueError('no unique match for the devkit scene rows and callbacks')
    header, stop, right, lead, peer_base, peer_rows, linked_lead = matches[0]
    if control:
        rng = random.Random(0)
        entries = [right[i:i+20] for i in range(0, len(right), 20)]
        for _ in range(512):
            rng.shuffle(entries)
            if scene_row_correspondence(left, b''.join(entries)):
                raise ValueError('shuffled scene rows still agree on the target mapping')
    spans = PairedSpans()
    spans.observed.extend([[a, a+stop], [a+header, a+table]])
    spans.add(a+first, peer_rows, len(left))
    spans.add(linked_lead, lead, 80)
    return spans, peer_base, stop


def devkit_script_body(data, address, linked):
    """The numbered files contain one or two contiguous programs ending in END_MESSAGE."""
    if not data or data[-1] != 1:
        return None
    roots = [0]
    for _ in range(2):
        glyphs = Counter()
        graph = script_graph(data, address, roots, draft_marks=linked, extra_glyphs=glyphs)
        if not graph or sum(glyphs.values()) > 1:
            return None
        intervals = C.merge([[i, j] for i, j in graph.items()])
        if len(intervals) != 1 or intervals[0][0] != 0:
            return None
        end = intervals[0][1]
        if data[end-1] != 1:
            return None
        if end == len(data):
            norm = normalized_draft_code(data, address, graph)
            if norm is not None:
                return graph, norm, glyphs
            return None
        roots.append(end)
    return None


def numbered_script_pair(parsed, length, starts, peer):
    """Resolve a unique counterpart using the addresses from both scene tables."""
    if not parsed:
        return None
    candidates = []
    for start in set(starts):
        if not 0 <= start <= len(peer)-length:
            continue
        other = devkit_script_body(peer[start:start+length], start, False)
        if other == parsed:
            candidates.append(start)
    if len(candidates) == 1:
        return candidates[0]
    return None


def numbered_script_spans(retail, program, peer_base, *, control=False):
    """Each one-sector file links to the same destination after the main image."""
    a, data, address = program
    block = scene_read_spans.SECTOR_BYTES
    table = address('devkit_runtime_scene_entries')
    count = (address('devkit_runtime_scene_entry_indices')-table)//8
    packed, = struct.unpack_from('<I', data, table)
    buffer = (packed & 0x7fffff) - (DRAFT_LINK_BASE & 0x7fffff)
    number, = struct.unpack_from('<I', data, buffer)
    if (number*block != len(data) or packed >> 23 != 1
            or a+len(data)+count*block > len(retail)):
        raise ValueError('bad initial page number or file size')
    target = DRAFT_LINK_BASE+buffer+4
    peer = retail[peer_base:peer_base+65536]
    # Locate the parallel 32-byte records by their flag links. Keep
    # all candidate addresses for the matching buffer in the same row.
    steps = address('row_entry_step_bits')
    flags = data[address('row_flag_and_list_links'):steps]
    if len(flags) < count*4 or peer.count(flags) != 1:
        raise ValueError('ambiguous scene flag links')
    relative = peer.index(flags)+len(flags)
    spans = PairedSpans()
    for index in range(count):
        pos = a+(number+index)*block
        page = retail[pos:pos+block]
        if struct.unpack_from('<I', page)[0] != number+index+1:
            raise ValueError('out-of-order scene page')
        body = page[4:].rstrip(b'\0')
        spans.observed.append([pos, pos+4])
        if not body:
            continue
        starts = []
        for i in range(0, 24, 8):
            slot = 32*index+i
            bit, ptr = struct.unpack_from('<II', data, steps+slot)
            other, offset = struct.unpack_from('<II', peer, relative+slot)
            if bit != other or bit > 1:
                raise ValueError('mismatched scene file flags')
            if ptr == target:
                starts.append(offset)
        parsed = devkit_script_body(body, target, True)
        start = numbered_script_pair(parsed, len(body), starts, peer)
        if start is None:
            raise ValueError('unresolved numbered scene script')
        spans.add(pos+4, peer_base+start, len(body))
        if control:
            for shift in range(1, 513):
                if numbered_script_pair(parsed, len(body), [i+shift for i in starts], peer) is not None:
                    raise ValueError('shifted scene file address still fits')
    return spans


def local_scene_code(data, first, end, shift):
    """Rebuild the relocated local programs ending at a word and its alignment."""
    if not 0 <= first < end <= len(data) or end % 4 or data[first] != 0xf9:
        return None
    # Enter each adjacent program only once. Reconcile all paths afterwards
    # so a separately found root can never enter an operand.
    roots, seen = [], {}
    pos = first
    while pos < end:
        if pos in seen:
            pos = seen[pos]
        elif not data[pos]:
            pos += 1
        else:
            if data[pos] in (1, 0x16, 0x23):
                return None
            part = script_graph(data[:end], DRAFT_LINK_BASE, [pos], draft_marks=True)
            if not part or len(roots) >= 64:
                return None
            roots.append(pos)
            seen.update(part)
    graph = script_graph(data[:end], DRAFT_LINK_BASE, roots, draft_marks=True)
    if not graph or min(graph) != first:
        return None
    word = max(graph.values())
    if (word+7) & ~3 != end or any(data[word:end]):
        return None
    loads = [i for i in graph if data[i] == 0x36]
    if len(loads) != 1 or not data.startswith(struct.pack('<BBBI', 0x36, 0, 0, DRAFT_LINK_BASE+word), loads[0]):
        return None
    # Include instructions and the aligned terminal word in the peer. Its
    # inter-program alignment can retain other bytes, even at a text return.
    code = C.merge([[i, j] for i, j in graph.items() if data[i] != 0])
    for a, b in C.subtract([[first, word]], code):
        if (a+3) & ~3 != b or any(data[a:b]):
            return None
    rebuilt = bytearray(data[:end])
    for i in graph:
        if data[i] == 0xf9:
            rebuilt[i] = 5
    for match in re.finditer(struct.pack('<H', DRAFT_LINK_BASE >> 16), data[first:end]):
        i = first+match.start()-2
        if i < first:
            return None
        target = struct.unpack_from('<I', data, i)[0]-DRAFT_LINK_BASE
        if (target != word and target not in graph) or not 0 <= target+shift < 65536:
            return None
        struct.pack_into('<I', rebuilt, i, target+shift)
    return rebuilt, code+[[word, end]]


def local_scene_spans(retail, program, peer_base, first, *, control=False):
    a, data, address = program
    peer = retail[peer_base:peer_base+65536]
    start = data[4:12]
    end = data.find(start, first)
    if end < 0 or data.count(start) != 2:
        raise ValueError('missing duplicate scene initializer')
    slots = address('row_entry_step_bits')
    flags = data[address('row_flag_and_list_links'):slots]
    relative = peer.index(flags)+len(flags)
    moved = struct.unpack_from('<I', peer, relative+4)[0]
    target = struct.unpack_from('<I', data, slots+4)[0]-DRAFT_LINK_BASE
    shift = moved-target
    parsed = local_scene_code(data, first, end, shift)
    if not parsed or not first < target < end or not 0 <= first+shift < end+shift <= len(peer):
        raise ValueError('invalid local scene code')
    rebuilt, code = parsed
    def matches(offset):
        return all(rebuilt[x:y] == peer[x+offset:y+offset] for x, y in code)

    if not matches(shift):
        raise ValueError('scene program differs after relocation')
    if control and any(matches(shift+i) for i in range(1, 513)):
        raise ValueError('shifted scene code still matches')
    spans = PairedSpans()
    spans.observed.append([a+first, a+end])
    for x, y in code:
        spans.add(a+x, peer_base+x+shift, y-x)
    return spans


def fixed_scene_flags(data, origin, cursor, header, dummy, functions):
    """Four consecutive flags, list pointers, then one flag per program."""
    if (not 0 <= cursor < cursor+24 <= header <= len(data) or any(data[cursor:cursor+8])):
        return None
    flags = struct.unpack_from('<4H', data, cursor+8)
    if flags != tuple(range(flags[0], flags[0]+4)):
        return None
    start = cursor+16
    lists = []
    while start+4*(len(lists)+1) <= header and len(lists) < 4:
        lists.append(struct.unpack_from('<I', data, start+4*len(lists))[0])
        if data.startswith(struct.pack('<I', origin+start), start+4*len(lists)):
            break
    if not lists or lists[0] != 0 or any(not flags[-1] < x < 65536 for x in lists[1:]):
        return None
    pos = start+4*len(lists)
    for i in range(len(lists)):
        if not data.startswith(struct.pack('<I', origin+start+4*i), pos):
            return None
        pos += 4
    keys = []
    while pos+4 <= header:
        key, index = struct.unpack_from('<HH', data, pos)
        if key == index == 0:
            break
        if key != flags[-1]+2+len(keys) or index >= len(lists):
            return None
        keys.append(index)
        pos += 4
    if len(keys) < 3 or set(keys) != set(range(len(lists))):
        return None
    # Find the first program pointer, with only zero words after the sentinel.
    first = origin+(28 if origin else 0)
    while pos < header and data[pos:pos+4] == bytes(4) and origin:
        pos += 4
    if not origin:
        # In the relative image the first target is zero itself.
        while pos+8 <= header and data[pos:pos+8] == bytes(8):
            pos += 4
    if pos+8 > header or not data.startswith(struct.pack('<II', first, 1), pos):
        return None
    targets = []
    for i in range(len(keys)):
        if pos+8 > header or (i and any(data[pos-8:pos])):
            return None
        address, one = struct.unpack_from('<II', data, pos)
        if one != 1 or not origin <= address < origin+cursor:
            return None
        targets.append(address-first)
        pos += 16
    if sorted(set(targets)) != targets:
        return None
    pos -= 8
    extra = pos != header
    if extra:
        if pos+36 != header:
            return None
        x, y, ptr, zero, call, other, nil, scale, tail = struct.unpack_from('<9I', data, pos)
        if (x or y or ptr != origin+dummy or zero or nil or scale != 256 or tail & 65535
                or call-origin not in functions or other-origin not in functions or call == other):
            return None
    return (flags, lists, keys, targets, extra)


def fixed_scene_signature(data, origin, cursor, header, first_row, functions):
    """Reconcile the callback, target lists and scene position records."""
    if (not 0 <= header < first_row <= len(data)-60 or first_row-header != (20 if origin else 28)
            or data[first_row+40:first_row+60] != bytes([0, 128])+bytes(18)):
        return None
    position, actor = (data[i:i+20] for i in (first_row, first_row+20))
    if (position[1] != 0x40 or actor[1] != 0x40
            or struct.unpack_from('<I', position, 8)[0] != origin+header):
        return None
    callback = struct.unpack_from('<I', actor, 8)[0]-origin
    if not 12 <= callback <= len(data)-16 or (origin and callback != 12):
        return None
    record, invoke, op, entry, stop, call, tail = struct.unpack_from('<IHBIBBI', data, callback-12)
    if ((invoke, op, stop, call) != (0x162e, 0x4c, 1, 0x4c)
            or any(ptr-origin not in functions for ptr in (record, entry, tail))
            or data[callback+5:callback+8] != bytes([0x48, 15, 1])):
        return None
    parts = fixed_scene_flags(data, origin, cursor, header, callback+8, functions)
    if not parts:
        return None
    roots = [t+(28 if origin else 0) for t in parts[3]]
    graph = script_graph(data, origin, roots, draft_marks=bool(origin))
    if not graph or max(graph.values()) > (cursor if origin else callback-12):
        return None
    norm = normalized_draft_code(data, origin, graph)
    if norm is None:
        return None
    programs = [(i-roots[0], norm[i:j]) for i, j in sorted(graph.items())]
    if any(data[header+16:first_row-4]) or data[first_row-4:first_row] != struct.pack('<I', 1):
        return None
    return (parts, programs, position, actor, data[header:header+16], data[callback+8:callback+15])


def fixed_scene_spans(root, retail, rows, *, control=False):
    """The list loaders have the same row stride in both link layouts."""
    names = name_inputs.table(root / 'config/names.tsv')
    funcs = {row['foff']: C.extent(row)[1] for row in rows if row['container'] == 'town'
             and row.get('foff') is not None and (row.get('true_name') or '').startswith('func_')}

    def view(reader, link):
        end, delta = devkit_scene_reader(retail, rows, names, reader)
        base = delta+(link or 0x80000000)
        start = end-DEVKIT_SCENE_READERS[reader][0]
        row = struct.unpack_from('<H', retail, start+0x78)[0]
        guard = struct.unpack_from('<H', retail, start+4)[0]
        if (base % scene_read_spans.SECTOR_BYTES or not 28 < row or guard != row+60
                or not 0 <= base < start < end <= len(retail) or base+guard > len(retail)):
            raise ValueError('invalid fixed scene placement')
        data = retail[base:max(end, base+guard)]
        positions = {i-base: j-base for i, j in funcs.items() if base <= i < base+len(data)}
        return base, data, positions, row

    spans = PairedSpans()
    for linked, relative in (('mark_devkit_list_busy_and_remap_callbacks', 'bind_setup_scene_rows_and_remap_ids'),
                             ('redraw_devkit_list_and_rekey_rows', 'load_fixed_record_list')):
        a, left, calls, row = view(linked, DRAFT_LINK_BASE)
        b, right, other, peer = view(relative, 0)
        c = max(other.values())
        start = left.find(right[c:c+16], 28, row)
        first = fixed_scene_signature(left, DRAFT_LINK_BASE, start, row-20, row, calls)
        second = fixed_scene_signature(right, 0, c, peer-28, peer, other)
        if not first or not second or first[:2] != second[:2] or first[4:] != second[4:]:
            raise ValueError('inconsistent fixed scene targets or layout')
        for x, y in zip(first[2:4], second[2:4]):
            if x[:8] != y[:8] or x[12:] != y[12:]:
                raise ValueError('mismatched scene position records')
        # Leave an unmatched trailing halfword outside the extended list.
        for base, cursor, header, entries in ((a, start, row-20, row), (b, c, peer-28, peer)):
            stop = header-2 if first[0][-1] else header
            spans.observed.extend([[base+cursor, base+stop], [base+header, base+entries+60]])
        # The second header inserts eight bytes. Pair the rows at their
        # own starts and only align flag lists of identical length.
        if row-20-start == peer-28-c:
            spans.add(a+start, b+c, row-20-start-(2 if first[0][-1] else 0))
        spans.add(a+row-20, b+peer-28, 16)
        spans.add(a+row-4, b+peer-4, 64)
        if control:
            rng = random.Random(0)
            metadata = bytearray(right[c+8:peer-28])
            for i in range(1, min(513, c)):
                moved = right[i:c]+right[:i]+right[c:]
                if fixed_scene_signature(moved, 0, c, peer-28, peer, other):
                    raise ValueError('rotated code still fits fixed scene targets')
                rng.shuffle(metadata)
                shuffled = right[:c+8]+metadata+right[peer-28:]
                if fixed_scene_signature(shuffled, 0, c, peer-28, peer, other):
                    raise ValueError('shuffled flags and links still match a fixed scene')
    return spans


def scene_reporter_copy(retail, messages, start, candidates, verified):
    """The same diagnostic fields sit immediately before two relocated reporters."""
    if len(messages) != 6 or sorted(set(messages)) != messages or not 0 <= messages[0] < messages[-1] < start:
        raise ValueError('invalid scene message limits')
    fields = []
    for i, j in zip(messages, messages[1:]+[start]):
        stop = retail.find(b'\0', i, j)
        if stop <= i or (stop+4) & ~3 != j or any(retail[stop:j]):
            raise ValueError('misaligned scene message')
        fields.append(bytes(retail[i:stop]))
    formats = fields[0], fields[4]
    if (any(re.findall(rb'%.', fmt) != [b'%s', b'%d'] or not fmt.endswith(b'\n') for fmt in formats)
            or not all(re.fullmatch(rb'[a-z]+', tag) for tag in fields[1:4])
            or len(set(fields[1:4])) != 3 or not re.fullmatch(rb'[a-z]+\.c', fields[-1])):
        raise ValueError('invalid scene diagnostic arguments')
    first = messages[0]
    length = start-first
    copies = [j for j in candidates if (j <= first or j-length >= start) and j >= length
              and retail[j-length:j] == retail[first:start]
              and not C.subtract([[j-length, j]], verified)]
    if len(copies) != 1:
        raise ValueError('missing verified scene reporter copy')
    return [[first, start]]


def scene_diagnostic_spans(root, retail, rows, verified):
    # src/town/devkit/dev_report_kind_mode_sno.c:8-13
    # src/town/devkit/mark_devkit_list_busy_and_remap_callbacks.c:12-15
    names = name_inputs.table(root / 'config/names.tsv')
    label = 'dev_report_kind_mode_sno_alt'
    end, delta = devkit_scene_reader(retail, rows, names, label)
    check, other = devkit_scene_reader(retail, rows, names, 'redraw_devkit_list_and_rekey_rows')
    length = DEVKIT_SCENE_READERS[label][0]
    start = end-length
    checks = check-DEVKIT_SCENE_READERS['redraw_devkit_list_and_rekey_rows'][0]
    if delta != other:
        raise ValueError('different diagnostic image origins')
    messages = [int(names[key].removeprefix('D_'), 16)+delta for key in (
        'devkit_report_key_value_format', 'devkit_report_kind_label', 'devkit_report_mode_label',
        'devkit_report_scene_number_label', 'devkit_rekey_assert_format', 'devkit_rekey_assert_filename')]
    sites = [start+i for i in (0x10, 0x28, 0x4c, 0x70)]+[checks+0x18, checks+0x28]
    for addr, site in zip(messages, sites):
        if (addr-delta) & 65535 != struct.unpack_from('<H', retail, site)[0]:
            raise ValueError('moved diagnostic source operand')
    def instructions(i):
        return [word >> 16 for word, in struct.iter_unpack('<I', retail[i:i+length])]

    signature = instructions(start)
    candidates = [entry['foff'] for entry in rows if entry['container'] == 'town' and entry.get('foff')
                  and entry.get('size') == length and (entry.get('true_name') or '').startswith('func_')
                  and instructions(entry['foff']) == signature]
    return scene_reporter_copy(retail, messages, start, candidates, C.merge(verified))


def early_page_origin(pages):
    """At least one arm of every two-way choice starts just after its operands."""
    common = None
    for page in pages:
        choices = [m.end() for m in re.finditer(rb'\x19\x02\x1a', page)]
        if not choices:
            return None
        for pos in choices:
            if pos+8 > len(page):
                return None
            offsets = {v-pos-8 for v in struct.unpack_from('<II', page, pos)}
            common = offsets if common is None else common & offsets
    if common and len(common) == 1:
        origin = common.pop()
        if not origin % 4 and 0x80010000 <= origin < 0x80020000:
            return origin
    return None


def early_page_parts(body, origin, peer, offset, *, control=False):
    """Prove the exact end of each entry. Leave any intervening bytes alone."""
    pos, parts = 0, []
    while pos < len(body):
        graph = script_graph(body, origin, [pos], draft_marks=True, extra_glyphs=Counter())
        spans = C.merge([[i, j] for i, j in graph.items()])
        if len(spans) != 1 or spans[0][0] != pos or len(parts) == 2:
            return []
        stop = spans[0][1]
        parsed = devkit_script_body(body[pos:stop], origin+pos, True)
        if numbered_script_pair(parsed, stop-pos, [offset+pos], peer) is None:
            return []
        if control:
            for shift in range(1, 513):
                if numbered_script_pair(parsed, stop-pos, [offset+pos+shift], peer) is not None:
                    raise ValueError('shifted early scene entry still agrees')
        parts.append([pos, stop])
        pos = (stop+3) & ~3
    return parts if parts and parts[-1][1] == len(body) else []


def early_scene_pages(retail, drafts, *, control=False):
    """Reconcile three pages with the beginning and two direct jumps of one draft."""
    block = scene_read_spans.SECTOR_BYTES
    lo, hi = min(a for a, _ in drafts), max(b for _, b in drafts)
    candidates = []
    for a in range(0, lo-4*block+1, block):
        number, = struct.unpack_from('<I', retail, a)
        if 8 <= number < 64 and all(struct.unpack_from('<I', retail, a+i*block)[0] == number+i
                                     for i in range(1, 4)):
            candidates.append(a)
    if len(candidates) != 1:
        raise ValueError('ambiguous early scene sequence')
    start = candidates[0]
    pages = [retail[start+i*block:start+(i+1)*block] for i in range(4)]
    origin = early_page_origin([pages[i] for i in (0, 2, 3)])
    if origin is None:
        raise ValueError('no common link address for the early choices')
    matches = []
    for base in range(lo, hi, block):
        if retail[base] != 5 or retail[base+1:base+12] != pages[0][5:16]:
            continue
        peer = retail[base:min(base+65536, hi)]
        targets = {v for m in re.finditer(rb'\x01\x17(..\x00\x00)', peer, re.S)
                   for v, in [struct.unpack('<I', m[1])] if v and v < len(peer)}
        parts = PairedSpans()
        for i in (0, 1, 3):
            body = pages[i][4:].rstrip(b'\0')
            placements = []
            for offset in ([0] if not i else sorted(targets)):
                if peer[offset+1:offset+12] != body[1:12]:
                    continue
                spans = early_page_parts(body, origin+4, peer, offset, control=control)
                if spans:
                    placements.append((offset, spans))
            if len(placements) != 1:
                break
            offset, spans = placements[0]
            pos = start+i*block
            parts.observed.append([pos, pos+4])
            for x, y in spans:
                parts.add(pos+4+x, base+offset+x, y-x)
        else:
            if C.size(parts.observed) == sum(y-x for x, y in parts.observed):
                matches.append((parts, start, origin, base, peer))
    if len(matches) != 1:
        raise ValueError('unresolved early scene counterparts')
    return matches[0]


def early_handler_entry(data, origin, pos, helpers):
    """One entry can call a shared helper but cannot branch into another body."""
    graph = script_graph(data, origin, [pos], draft_marks=bool(origin))
    if not graph:
        return None
    own = {i: j for i, j in graph.items() if i >= pos}
    end = max(own.values())
    if (C.merge([[i, j] for i, j in own.items()]) != [[pos, end]]
            or own.get(end-1) != end or data[end-1] != (1 if helpers else 0x16)):
        return None
    rebuilt = normalized_draft_code(data[:end], origin, graph)
    if rebuilt is None:
        return None
    calls = []
    for i, j in own.items():
        if data[i] == 0x15:
            dst = struct.unpack_from('<I', data, j-4)[0]-origin
            if dst not in helpers:
                return None
            # Each shared routine has moved by a different amount from the caller.
            calls.append(list(helpers).index(dst))
            struct.pack_into('<I', rebuilt, j-4, calls[-1])
    if {i for i in graph if i < pos} != {i for k in calls for i in list(helpers.values())[k]}:
        return None
    return end, rebuilt[pos:end], own, calls


def early_handlers(page, origin, peer, first, targets):
    """Compare both shared routines and all seven dispatch alternatives."""
    if (len(targets) != 7 or sorted(set(targets)) != list(targets)
            or not 0 <= targets[0] <= targets[-1] < len(peer)-1):
        return []
    results = []
    short_length = None
    for data, link, start in ((page, origin, 4), (peer, 0, first)):
        body, entries, spans, calls = [], [], [], []
        helpers = {}
        pos = start
        for i in range(2):
            result = early_handler_entry(data, link, pos, {})
            if not result or data[pos] != 0x34:
                return []
            end, part, graph, _ = result
            helpers[pos] = graph
            entries.append(pos)
            spans.append([pos, end])
            body.append(part)
            pos = end
        pos = (pos+3) & ~3 if link else targets[0]
        # Only the sector has an extra message immediately before the first
        # dispatch entry. Require the same marker and an exact terminator.
        for i in range(-1 if link else 0, len(targets)):
            if (not link and pos != targets[i]) or not 0 <= pos < len(data)-2:
                return []
            if data[pos] != (0xf9 if link else 5) or data[pos+1] != peer[targets[0]+1]:
                return []
            result = early_handler_entry(data, link, pos, helpers)
            if not result:
                return []
            end, part, graph, used = result
            if i == 0:
                if link:
                    short_length = len(part)-1
                elif pos+short_length not in graph:
                    return []
            calls.extend(used)
            entries.append(pos)
            spans.append([pos, end])
            if i >= 0:
                body.append(part)
                pos = (end+3) & ~3
            else:
                if len(part) < 16 or used:
                    return []
                pos = end
        if (sorted(calls) != [0, 1] or (link and end != len(page)) or
                not script_graph(data, link, entries, draft_marks=bool(link))):
            return []
        results.append((body, spans))
    (old, spans), (new, _) = results
    if (old[:2] != new[:2] or len(old[2]) < 16 or len(old[2]) >= len(new[2])
            or not new[2].startswith(old[2][:-1]) or old[3:] != new[3:]):
        return []
    return [[0, 4]]+spans


def early_handler_spans(retail, early, dispatch, *, control=False):
    _, start, origin, base, peer = early
    block = scene_read_spans.SECTOR_BYTES
    pos = start+2*block
    page = retail[pos:pos+block].rstrip(b'\0')
    last = retail[pos+block+4:pos+2*block].rstrip(b'\0')
    # The exact counterpart of the fourth page ends at the first helper.
    addresses = []
    for m in re.finditer(rb'\x01\x17(..\x00\x00)', peer, re.S):
        dest, = struct.unpack('<I', m[1])
        if (dest and early_page_parts(last, origin+4, peer, dest)
                and m.start() >= 28 and m.end()+4 <= len(peer)):
            addresses.append((dest+len(last), m.start()-28, m.end()))
    if len(addresses) != 1:
        raise ValueError('ambiguous early scene helper address')
    first, table, slot = addresses[0]
    roots = struct.unpack_from('<7I', peer, table)
    if (any(i < slot+4 or i >= len(peer)-1 for i in roots)
            or roots[0] != (slot+7) & ~3 or any(peer[slot:roots[0]])
            or C.subtract([[base+table, base+table+29], [base+slot, base+slot+4]], dispatch)):
        raise ValueError('early scene dispatch mismatch')
    parts = early_handlers(page, origin, peer, first, roots)
    if not parts:
        raise ValueError('early page routines differ')
    if control:
        for k in range(1, min(513, len(page)-4)):
            shifted = page[:4]+page[4+k:]+page[4:4+k]
            if early_handlers(shifted, origin, peer, first, roots):
                raise ValueError('rotated scene routines still agree')
    return C.merge([[pos+x, pos+y] for x, y in parts]+[[base+table+29, base+roots[0]]])


def devkit_scene_row_fields(retail, start, end):
    if not 0 <= start < end <= len(retail) or (end - start) % DEVKIT_SCENE_ROW_SIZE:
        raise ValueError('Town devkit scene lists do not align to row boundaries')
    terminal = end - DEVKIT_SCENE_ROW_SIZE + 1
    fields = []
    for row in range(start + 1, end, DEVKIT_SCENE_ROW_SIZE):
        if (retail[row] == DEVKIT_SCENE_ROW_END) != (row == terminal):
            raise ValueError('Town devkit scene row terminator is outside its expected record')
        fields.append([row, row + 1])
        if row != terminal:
            fields.append([row + 11, row + 15])
    return fields


def devkit_scene_fields(retail, reader_end, override, table, table_end, file_delta):
    """Return the physical fields read by load_scene_data_block."""
    if not 0 <= reader_end <= override < table < table_end <= len(retail) or (table_end - table) % 4:
        raise ValueError('Town devkit scene row table is outside its expected extent')
    lists = {override}
    fields = []
    for slot in range(table, table_end, 4):
        pointer, = struct.unpack_from('<I', retail, slot)
        if pointer:
            start = pointer + file_delta
            if not reader_end <= start <= override:
                raise ValueError('Town devkit scene row pointer is outside the lists')
            lists.add(start)
            fields.append([slot, slot + 4])

    starts = sorted(lists)
    for start, end in zip(starts, [*starts[1:], table], strict=True):
        fields.extend(devkit_scene_row_fields(retail, start, end))
    return C.merge(fields)


def devkit_scene_reader(retail, rows, names, reader_name):
    """Check the reader and derive its end and file-to-link relation."""
    reader_symbol = names.get(reader_name)
    readers = [row for row in rows if row['container'] == 'town' and row.get('true_name') == reader_symbol]
    if reader_symbol is None or len(readers) != 1:
        raise ValueError(f'Town devkit scene reader {reader_name} has no unique file placement')
    start, end = C.extent(readers[0])
    scene_read_spans.check_reader(retail[start:end], *DEVKIT_SCENE_READERS[reader_name], reader_name)
    return end, start - int(reader_symbol.removeprefix('func_'), 16)


def checked_devkit_scene_fields(root, retail, rows):
    """Resolve the data symbols using their readers' own file-to-link relations."""
    names = name_inputs.table(root / 'config/names.tsv')

    def file_offset(label, delta):
        return int(names[label].removeprefix('D_'), 16) + delta

    end, delta = devkit_scene_reader(retail, rows, names, 'load_scene_data_block')
    fields = devkit_scene_fields(retail, end, file_offset('devkit_block_override_scene_rows', delta),
                                 file_offset('devkit_block_scene_row_tables', delta),
                                 file_offset('devkit_block_list_busy_flag', delta), delta)
    _, delta = devkit_scene_reader(retail, rows, names, 'redraw_devkit_list_and_rekey_rows')
    fields.extend(devkit_scene_row_fields(retail, file_offset('devkit_rekey_scene_list_rows', delta),
                                          file_offset('devkit_rekey_list_busy_flag', delta)))
    return C.merge(fields)


def derive_streams(container, retail, unknown):
    """Derive one container's compressed stream records from the unclassed bytes.

    Candidates: streams that an image command list at a sector start names (listed_streams), and the earliest start
    of each end of the offset scan (stream_groups) that scanned_stream_ok accepts and whose input is at least
    SCANNED_STREAM_MIN_SIZE bytes. A candidate is kept when its input touches unclassed bytes and is at least sixteen
    bytes long; where two overlap, a listed stream is kept before a scanned one, then the longer input.
    """
    unknown = C.merge(unknown)
    lows = [low for low, _ in unknown]

    def touches(start, end):
        index = bisect.bisect_right(lows, start) - 1
        return any(low < end and start < high for low, high in unknown[max(index, 0):index + 2])

    candidates = []
    for start, decoded_size in listed_streams(retail).items():
        size = decode(retail[start:start + decoded_size + decoded_size // 8 + 4], decoded_size)[1]
        if size >= MIN_EXTENT and touches(start, start + size):
            candidates.append((0, start, size, decoded_size))
    for end, (start, decoded_size) in stream_groups(retail).items():
        size = end - start
        if (size >= SCANNED_STREAM_MIN_SIZE and touches(start, end)
                and scanned_stream_ok(retail, start, end, decoded_size)):
            candidates.append((1, start, size, decoded_size))
    kept = []
    for _, start, size, decoded_size in sorted(candidates, key=lambda row: (row[0], -row[2], row[1])):
        if not any(other < start + size and start < other + other_size for other, other_size, _ in kept):
            kept.append((start, size, decoded_size))
    records = []
    for start, size, decoded_size in sorted(kept):
        decoded, consumed = decode(retail[start:start + size], decoded_size)
        if consumed != size or len(decoded) != decoded_size:
            raise ValueError(f'{container} +0x{start:X}: stream scan and decoder disagree')
        records.append(dict(container=container, foff=start, size=size, decoded_size=decoded_size,
                            decoded_sha256=hashlib.sha256(decoded).hexdigest()))
    return records


def reproduced_stream_spans(retail, known, unknown):
    """Reproduce encoded input from sector boundaries and gaps between checked streams.

    stream_groups keeps only the earliest start per terminator and the manifest excludes
    overlaps. An independently aligned start can still reproduce its entire encoded input.
    """
    starts = {a for a, _ in known}
    after = {(b + 3) & ~3 for _, b in known if not any(retail[b:(b + 3) & ~3])}
    sector = scene_read_spans.SECTOR_BYTES
    candidates = set(range(0, len(retail), sector)) | after
    # Probe only where the first word would add coverage.
    pending = sorted(candidates - starts)
    spans = []
    for a, b in unknown:
        low = bisect.bisect_right(pending, a - 4)
        for start in pending[low:bisect.bisect_left(pending, b)]:
            # Bound both the search and the output before trying the more expensive encoder.
            try:
                decoded, consumed = decode(retail[start:start + 65536], 131072)
            except ValueError:
                continue
            end = start + consumed
            if consumed < SCANNED_STREAM_MIN_SIZE or not scanned_stream_ok(retail, start, end, len(decoded)):
                continue
            aligned = (end + 3) & ~3
            if start % sector and (aligned not in starts or any(retail[end:aligned])):
                continue
            if encode(decoded) == retail[start:end]:
                spans.append([start, end])
    return C.merge(spans)


def verified_copy_spans(records, sizes, read_extent):
    """Compare recorded copies in full and return their physical extents."""
    if not isinstance(records, list):
        raise ValueError('repeated extent manifest must contain a list')
    spans = defaultdict(list)
    names = set()
    for record in records:
        name, size, copies = (record[key] for key in ('id', 'size', 'copies'))
        if not isinstance(name, str) or not name or name in names:
            raise ValueError('repeated extent must have a distinct name')
        names.add(name)
        if type(size) is not int or size < 16 or not isinstance(copies, list) or len(copies) < 2:
            raise ValueError(f'{name}: repeated extent needs at least two copies of 16 or more bytes')
        group = defaultdict(list)
        reference = None
        for copy in copies:
            container, start = copy['container'], copy['foff']
            if (container not in sizes or type(start) is not int
                    or not 0 <= start < start + size <= sizes[container]):
                raise ValueError(f'{name}: copy exceeds its physical container')
            end = start + size
            if any(low < end and start < high for low, high in group[container]):
                raise ValueError(f'{name}: copies overlap within one group')
            data = read_extent(container, start, size)
            if len(data) != size:
                raise ValueError(f'{name}: short copy at {container} +0x{start:X}')
            if reference is None:
                reference = data
            elif reference != data:
                raise ValueError(f'{name}: bytes differ at {container} +0x{start:X}')
            group[container].append([start, end])
            spans[container].append([start, end])
    return {container: C.merge(extents) for container, extents in spans.items()}


def fill_affine(count):
    """The affine map (multiplier, increment) that advances the fill state by count steps (negative: back)."""
    if count < 0:
        multiplier, increment = fill_affine(-count)
        inverse = pow(multiplier, -1, FILL_MASK + 1)
        return inverse, (-increment * inverse) & FILL_MASK
    result, power = (1, 0), (FILL_MULTIPLIER, FILL_INCREMENT)
    while count:
        if count & 1:
            result = ((power[0] * result[0]) & FILL_MASK, (power[0] * result[1] + power[1]) & FILL_MASK)
        power = ((power[0] * power[0]) & FILL_MASK, (power[0] * power[1] + power[1]) & FILL_MASK)
        count >>= 1
    return result


def fill_advance(state, count):
    multiplier, increment = fill_affine(count)
    return (multiplier * state + increment) & FILL_MASK


def fill_bytes(state, size):
    """The size output bytes that follow state."""
    out = bytearray(size)
    for index in range(size):
        state = (state * FILL_MULTIPLIER + FILL_INCREMENT) & FILL_MASK
        out[index] = state >> 16
    return bytes(out)


_FILL_LOW = []


def fill_states(window):
    """Every state whose output bytes begin with window (at least sixteen bytes)."""
    if len(window) < MIN_EXTENT:
        raise ValueError('a fill window needs sixteen bytes')
    if not _FILL_LOW:
        _FILL_LOW.extend((FILL_MULTIPLIER * low + FILL_INCREMENT) & FILL_MASK for low in range(1 << 16))
    high = window[0] << 16
    step = (FILL_MULTIPLIER * high) & FILL_MASK
    second = window[1]
    found = []
    for low, advanced in enumerate(_FILL_LOW):
        if ((step + advanced) >> 16) & 0xFF == second:
            first = high | low
            if fill_bytes(first, len(window) - 1) == window[1:]:
                found.append(fill_advance(first, -1))
    return found


def generated_fill_spans(streams, container, retail):
    """Regenerate every run of each fill stream of one container and return the runs."""
    spans = []
    for stream in streams:
        runs = stream.get('runs')
        if stream.get('container') != container or not isinstance(runs, list) or not runs:
            raise ValueError('generated fill stream needs a container and runs')
        if any(not isinstance(run, list) or len(run) != 2 or any(type(v) is not int for v in run) for run in runs):
            raise ValueError(f'{container}: invalid generated fill run')
        runs = sorted(runs)
        if any(size < MIN_EXTENT or not 0 <= start < start + size <= len(retail) for start, size in runs):
            raise ValueError(f'{container}: generated fill run is short or exceeds the container')
        if any(start < previous + size for (previous, size), (start, _) in zip(runs, runs[1:])):
            raise ValueError(f'{container}: generated fill runs overlap')
        first = runs[0][0]
        states = fill_states(retail[first:first + MIN_EXTENT])
        if len(states) != 1:
            raise ValueError(f'{container} +0x{first:X}: no single fill state reproduces the stream start')
        for start, size in runs:
            if fill_bytes(fill_advance(states[0], start - first), size) != retail[start:start + size]:
                raise ValueError(f'{container} +0x{start:X}: generated fill differs from the disc')
            spans.append([start, start + size])
    if C.size(spans) != sum(end - start for start, end in spans):
        raise ValueError(f'{container}: generated fill streams overlap')
    return C.merge(spans)


def matching_runs(expected, actual, offset):
    """Maximal runs of at least MIN_EXTENT equal bytes, as [start, size] at offset."""
    runs, start = [], None
    for index in range(len(actual) + 1):
        equal = index < len(actual) and expected[index] == actual[index]
        if equal and start is None:
            start = index
        elif not equal and start is not None:
            if index - start >= MIN_EXTENT:
                runs.append([offset + start, index - start])
            start = None
    return runs


def derive_fill(container, retail, unknown, probe_step=256):
    """Derive one container's fill streams: probe unclassed extents, recover states, keep matching runs."""
    streams = []   # [state before offset 0, runs]
    for low, high in unknown:
        pending = [[low, high]]
        while pending:
            start, end = pending.pop(0)
            if end - start < MIN_EXTENT:
                continue
            hit = None
            for probe in range(start, end - MIN_EXTENT + 1, probe_step):
                window = retail[probe:probe + MIN_EXTENT]
                for stream in streams:
                    if fill_bytes(fill_advance(stream[0], probe), MIN_EXTENT) == window:
                        hit = stream
                        break
                if hit is None and end - start >= 2 * probe_step:
                    states = fill_states(window)
                    if len(states) == 1:
                        hit = [fill_advance(states[0], -probe), []]
                        streams.append(hit)
                if hit is not None:
                    break
            if hit is None:
                continue
            runs = matching_runs(fill_bytes(fill_advance(hit[0], start), end - start), retail[start:end], start)
            hit[1].extend(runs)
            for run_start, size in runs:
                if run_start > start:
                    pending.append([start, run_start])
                start = run_start + size
            if runs and start < end:
                pending.append([start, end])
    return [dict(container=container, runs=sorted(runs)) for _, runs in streams if runs]


def same_offset_copies(data, statuses):
    """Exact subranges at the same file offset in two different containers.

    Require at least two copy windows of identity in a sector and a diverse
    window inside it. A source may cross checked ownership boundaries, never
    a declaration, another copy or any unclassified byte.
    """
    block = scene_read_spans.SECTOR_BYTES
    spans = defaultdict(list)
    for source, blob in data.items():
        checked = C.merge([[a, b] for a, b, kind in statuses[source] if kind in ('content', 'extent')])
        for target, other in data.items():
            if source == target:
                continue
            unknown = [[a, b] for a, b, kind in statuses[target] if kind == 'unclassed']
            sectors = {pos for a, b in C.intersection(unknown, checked)
                       for pos in range(a // block * block, b, block)}
            windows = [[s, min(s+block, len(other))] for s in sorted(sectors)]
            for low, high in C.intersection(windows, checked):
                while low < high:
                    end = min((low // block + 1)*block, high)
                    start = low
                    for i in range(low, end+1):
                        if i < end and blob[i] == other[i]:
                            continue
                        if (i-start >= 2*COPY_WINDOW and
                                any(len(set(blob[p:p+COPY_WINDOW])) >= 12
                                    for p in range(start, i-COPY_WINDOW+1, COPY_WINDOW))):
                            spans[target].append([start, i])
                        start = i+1
                    low = end
    return {name: C.merge(parts) for name, parts in spans.items()}


def checked_sector_copies(data, statuses):
    """Require a whole, varied sector with independent ownership before copies.

    Index only sectors with some unowned bytes. No copy, declaration or
    subsequent check can establish a source. Same-file sources come first.
    """
    size = scene_read_spans.SECTOR_BYTES
    wanted = defaultdict(list)
    for name, blob in data.items():
        offsets = {pos for low, high, status in statuses[name] if status == 'unclassed'
                   for pos in range(low // size * size, high, size) if pos+size <= len(blob)}
        for pos in sorted(offsets):
            block = blob[pos:pos+size]
            if len(set(block)) >= 12:
                wanted[block].append((name, pos))

    spans = defaultdict(list)
    for source, blob in data.items():
        checked = C.merge([[a, b] for a, b, status in statuses[source] if status in ('content', 'extent')])
        for low, high in checked:
            for pos in range((low+size-1) // size * size, high-size+1, size):
                for name, off in wanted.get(blob[pos:pos+size], ()):
                    if source != name or pos < off:
                        spans[name].append([off, off+size])
    return {name: C.merge(parts) for name, parts in spans.items()}


def copy_order(containers):
    """The fixed order that decides which of two equal extents is the earlier one."""
    return {name: index for index, name in enumerate(sorted(containers))}


def checked_copies(records, data):
    """Compare every copy record in full and return (container, start, end, source, source start) rows.

    A source must not overlap its target and must not itself be a copy target, so every chain ends at a range
    that is not a copy. A source in the same container must precede its target. A source in a later container
    is allowed here; copy_classes then requires it to be checked (a later instance of unclassed bytes is never
    the copy).
    """
    if not isinstance(records, list):
        raise ValueError('copy manifest must contain a list')
    order = copy_order(data)
    rows, targets = [], defaultdict(list)
    for record in records:
        container, start, size = record.get('container'), record.get('foff'), record.get('size')
        source = record.get('source') or {}
        source_container, source_start = source.get('container'), source.get('foff')
        if (container not in data or source_container not in data
                or any(type(value) is not int for value in (start, size, source_start))):
            raise ValueError('copy record names an unknown container or invalid bounds')
        if size < MIN_EXTENT:
            raise ValueError(f'{container} +0x{start:X}: copy is shorter than {MIN_EXTENT} bytes')
        if (not 0 <= start < start + size <= len(data[container])
                or not 0 <= source_start < source_start + size <= len(data[source_container])):
            raise ValueError(f'{container} +0x{start:X}: copy exceeds its physical container')
        if source_container == container and source_start >= start:
            raise ValueError(f'{container} +0x{start:X}: copy source must precede its target')
        if source_container == container and source_start + size > start:
            raise ValueError(f'{container} +0x{start:X}: copy source overlaps its target')
        block = data[source_container][source_start:source_start + size]
        if data[container][start:start + size] != block:
            raise ValueError(f'{container} +0x{start:X}: copy bytes differ from the source')
        if hashlib.sha256(block).hexdigest() != record.get('sha256'):
            raise ValueError(f'{container} +0x{start:X}: copy SHA-256 differs')
        targets[container].append([start, start + size])
        rows.append((container, start, start + size, source_container, source_start))
    for container, extents in targets.items():
        if C.size(extents) != sum(end - start for start, end in extents):
            raise ValueError(f'{container}: copy targets overlap')
    for container, start, end, source_container, source_start in rows:
        if C.intersection([[source_start, source_start + end - start]], targets.get(source_container, [])):
            raise ValueError(f'{container} +0x{start:X}: copy source is itself a copy target')
    return rows


def owner_status(label):
    if label is None:
        return 'unclassed'
    if label in CONTENT_CLASSES:
        return 'content'
    if label in CHECKED_CLASSES and label not in (*COPY_CLASSES, *PAIRED_CLASSES, SECTOR_COPY, SAME_OFFSET_COPY):
        return 'extent'
    return 'declared'


def status_map(owned, unknown):
    """Sorted (start, end, status) rows covering one container."""
    rows = [(low, high, owner_status(label)) for label, spans in owned.items() for low, high in spans]
    rows += [(low, high, 'unclassed') for low, high in unknown]
    return sorted(rows)


def source_statuses(statuses, start, end):
    """Split [start, end) of one container by owner status."""
    pieces, index = [], 0
    starts = [row[0] for row in statuses]
    import bisect
    index = max(0, bisect.bisect_right(starts, start) - 1)
    while index < len(statuses) and statuses[index][0] < end:
        low, high, status = statuses[index]
        low, high = max(low, start), min(high, end)
        if low < high:
            if pieces and pieces[-1][2] == status and pieces[-1][1] == low:
                pieces[-1][1] = high
            else:
                pieces.append([low, high, status])
        index += 1
    return pieces


COPY_CLASS_BY_STATUS = {'content': COPY_OF_CONTENT, 'extent': COPY_OF_EXTENT, 'unclassed': REPEATED_BLOCK}


def copy_classes(rows, statuses):
    """Class each checked copy by its source's owner, and return the classes and the first instances.

    A source that does not precede its target in the container order must be checked (content or extent).
    """
    classes, first = defaultdict(lambda: defaultdict(list)), defaultdict(list)
    order = copy_order(statuses)
    for container, start, end, source_container, source_start in rows:
        pieces = source_statuses(statuses[source_container], source_start, source_start + end - start)
        kinds = {status for _, _, status in pieces}
        if len(kinds) != 1 or not kinds <= COPY_CLASS_BY_STATUS.keys():
            raise ValueError(f'{container} +0x{start:X}: copy source spans owners or has a declared owner')
        if (order[source_container], source_start) >= (order[container], start) and kinds == {'unclassed'}:
            raise ValueError(f'{container} +0x{start:X}: a source after its target must be checked')
        label = COPY_CLASS_BY_STATUS[kinds.pop()]
        classes[container][label].append([start, end])
        if label == REPEATED_BLOCK:
            first[source_container].append([source_start, source_start + end - start])
    return classes, {container: C.merge(spans) for container, spans in first.items()}


def find_copies(data, unknown, window=COPY_WINDOW, distinct=12, fanout=6, later=False):
    """Find extents of unclassed bytes equal to an earlier range of the containers.

    Index windows at a fixed stride (windows of few distinct values are left out: fill matches
    anywhere), probe every unclassed offset, extend each hit in both directions and keep the
    longest hit whose source precedes the target and does not overlap it. With later, only sources in
    another container that comes after the target's are taken (the caller keeps the checked pieces).
    """
    order = copy_order(data)
    names = sorted(data, key=order.get)
    index = {}
    for name in names:
        blob = data[name]
        for offset in range(0, len(blob) - window + 1, window):
            key = blob[offset:offset + window]
            if len(set(key)) < distinct:
                continue
            hits = index.setdefault(key, [])
            if len(hits) < fanout:
                hits.append((name, offset))
    found = []
    for name in names:
        blob = data[name]
        for low, high in unknown.get(name, []):
            probe = floor = low
            while probe + window <= high:
                best = None
                for source, offset in index.get(blob[probe:probe + window], ()):
                    # Decide the order before extending: a later source never qualifies unless asked for.
                    if (order[source] <= order[name]) if later else (
                            order[source] > order[name] or (source == name and offset >= probe)):
                        continue
                    other = data[source]
                    start, source_start = probe, offset
                    while start > floor and source_start > 0 and blob[start - 1] == other[source_start - 1]:
                        start -= 1
                        source_start -= 1
                    if not later and (order[source], source_start) >= (order[name], start):
                        continue
                    end, source_end = probe, offset
                    limit = high if source != name else min(high, start + (start - source_start))
                    while end < limit and source_end < len(other):
                        step = min(4096, limit - end, len(other) - source_end)
                        if blob[end:end + step] == other[source_end:source_end + step]:
                            end += step
                            source_end += step
                            continue
                        while end < limit and source_end < len(other) and blob[end] == other[source_end]:
                            end += 1
                            source_end += 1
                        break
                    if end - start >= window and (best is None or end - start > best[1] - best[0]):
                        best = (start, end, source, source_start)
                if best:
                    found.append((name, *best))
                    probe = floor = best[1]
                else:
                    probe += 1
    return found


def resolve_copy_chains(found):
    """Map every source that lies inside an earlier target to that target's own source."""
    targets = defaultdict(list)
    for name, start, end, source, source_start in found:
        targets[name].append((start, end, source, source_start))
    for spans in targets.values():
        spans.sort()

    def pieces(source, start, end):
        out, position = [], start
        for low, high, inner, inner_start in targets.get(source, ()):
            if high <= position or low >= end:
                continue
            if low > position:
                out.append((position, source, position))
            cut_low, cut_high = max(low, position), min(high, end)
            for offset, mapped, mapped_start in pieces(inner, inner_start + cut_low - low, inner_start + cut_high - low):
                out.append((offset - (inner_start - low), mapped, mapped_start))
            position = cut_high
        if position < end:
            out.append((position, source, position))
        return out

    resolved = []
    for name, start, end, source, source_start in found:
        cuts = pieces(source, source_start, source_start + end - start)
        for index, (offset, mapped, mapped_start) in enumerate(cuts):
            next_offset = cuts[index + 1][0] if index + 1 < len(cuts) else source_start + end - start
            resolved.append((name, start + offset - source_start, start + next_offset - source_start,
                             mapped, mapped_start))
    return resolved


def copy_record(container, start, source, source_start, source_bytes):
    return dict(container=container, foff=start, size=len(source_bytes),
                source=dict(container=source, foff=source_start),
                sha256=hashlib.sha256(source_bytes).hexdigest())


def copy_records(data, unknown, statuses):
    """Derive the copy manifest: chains resolved, sources split by owner status, short pieces dropped.

    Ranges equal to checked bytes in a later container are found first; the order-bound search then takes the rest
    of the unclassed bytes, and chains through the first kind end at their checked source.
    """
    later = []
    for name, start, end, source, source_start in find_copies(data, unknown, later=True):
        for low, high, status in source_statuses(statuses[source], source_start, source_start + end - start):
            if status in ('content', 'extent') and high - low >= MIN_EXTENT:
                later.append((name, start + low - source_start, start + high - source_start, source, low))
    taken = defaultdict(list)
    for name, start, end, _, _ in later:
        taken[name].append([start, end])
    rest = {name: C.subtract(C.merge(spans), C.merge(taken[name])) for name, spans in unknown.items()}
    records = []
    for name, start, end, source, source_start in resolve_copy_chains(later + find_copies(data, rest)):
        for low, high, status in source_statuses(statuses[source], source_start, source_start + end - start):
            if status == 'declared' or high - low < MIN_EXTENT:
                continue
            target = start + low - source_start
            records.append(copy_record(name, target, source, low, data[source][low:high]))
    records.sort(key=lambda record: (record['container'], record['foff']))
    return records


def short_padding_gap_copies(container, retail, unknown, padding, copies):
    """Find exact whole-gap repeats too short for the ordinary 32-byte copy search."""
    reserved = []
    for record in copies:
        source = record['source']
        if record['container'] == container:
            reserved.append(C.extent(record))
        if source['container'] == container:
            reserved.append([source['foff'], source['foff'] + record['size']])
    padding_starts = {start for start, _ in padding}
    padding_ends = {end for _, end in padding}
    first = {}
    matches = []
    for start, end in C.subtract(unknown, reserved):
        if not (MIN_EXTENT <= end - start < COPY_WINDOW and start in padding_ends and end in padding_starts):
            continue
        block = retail[start:end]
        source = first.setdefault(block, start)
        if source != start:
            matches.append(copy_record(container, start, container, source, block))
    return matches


def library_data_spans(container, records, retail, owned):
    """Extents of the sdk_data records: the strings, tables and variables of a Sony library object that an overlay holds.

    The executable's own are library data by their linker input (slus_spans); an overlay has none, so each record is held against
    the disc by its digest and says in words how the data was known.  owned: what C text or a library routine takes."""
    spans = []
    for record in records:
        start, end = span = C.extent(record)
        where = f'{container} +0x{start:X}: library data'
        if not (str(record.get('evidence') or '').strip() and str(record.get('basis') or '').strip()):
            raise ValueError(f'{where} has no evidence')
        if not 0 <= start < end <= len(retail) or hashlib.sha256(retail[start:end]).hexdigest() != record.get('retail_sha256'):
            raise ValueError(f'{where} has another digest than the disc')
        if C.intersection([span], owned + spans):
            raise ValueError(f'{where} overlaps another owner')
        spans.append(span)
    return spans


def partition(size, classes):
    """Classify in specificity order and require each byte to contribute once."""
    occupied, classes_out = [], {}
    for label in CLASSES:
        candidates = classes.get(label, [])
        if any(not 0 <= low < high <= size for low, high in candidates):
            raise ValueError(f'{label}: extent outside its physical container')
        own = C.subtract(candidates, occupied)
        if (label in (UNTYPED_HOLE, COMPRESSED_CODE, OLDER_MENU)
                and C.size(own) != sum(b - a for a, b in candidates)):
            raise ValueError(f'{label}: an extent overlaps another owner')
        classes_out[label] = own
        occupied = C.merge(occupied + own)
    return classes_out, C.subtract([[0, size]], occupied)


def name_record_id_fields(retail, verified_maps, unknown):
    """Read unowned four-byte words just before hash-verified text slices in a 36-byte record."""
    unknown_starts = [start for start, _ in unknown]
    fields = {}
    for entry in verified_maps:
        if (not entry.get('sha256') or not entry.get('extractor')
                or entry.get('format') not in NAME_SLICE_FORMATS):
            continue
        name_start, name_end = C.extent(entry)
        start = name_start - NAME_RECORD_ID_WORD.size
        if not (0 <= start < name_start < name_end <= start + NAME_RECORD_STRIDE <= len(retail)):
            continue
        index = bisect.bisect_right(unknown_starts, start) - 1
        if index >= 0 and name_start <= unknown[index][1]:
            fields[start] = NAME_RECORD_ID_WORD.unpack_from(retail, start)[0]
    return fields


def name_record_id_runs(fields):
    """Yield (offset, record count) of each maximal stride-36 run of consecutive IDs."""
    for start, value in fields.items():
        if fields.get(start - NAME_RECORD_STRIDE) == value - 1:
            continue
        count = 1
        while fields.get(start + count * NAME_RECORD_STRIDE) == value + count:
            count += 1
        yield start, count


def name_record_id_spans(fields):
    """Keep whole ID fields of qualifying runs, including each run's initial word."""
    return [
        [offset, offset + NAME_RECORD_ID_WORD.size]
        for start, count in name_record_id_runs(fields)
        if count >= NAME_RECORD_MIN_FIELDS
        for offset in range(start, start + count * NAME_RECORD_STRIDE, NAME_RECORD_STRIDE)
    ]


def symbol_value_order(values):
    """Long initial enumeration with further groups allowed to restart their numbering."""
    return (len(values) >= 64 and values[:64] == list(range(values[0], values[0] + 64))
            and sum(b == a + 1 for a, b in zip(values, values[1:])) * 4 >= 3 * (len(values) - 1))


def symbol_table_spans(retail, *, control=False, structural=None):
    """Sector-aligned lists of unique, zero-padded identifiers followed by their values."""
    entry = struct.Struct('<32sI')
    terminator = (bytes(32), 0xffffffff)
    randomizer = random.Random(0)
    spans = []
    for start in range(0, len(retail) - entry.size + 1, scene_read_spans.SECTOR_BYTES):
        if spans and start < spans[-1][1]:
            continue
        identifiers = set()
        values = []
        for pos in range(start, len(retail) - entry.size + 1, entry.size):
            name, value = entry.unpack_from(retail, pos)
            if (name, value) == terminator:
                if symbol_value_order(values):
                    if structural is not None:
                        structural.append([start, pos])
                    for i, value in enumerate(values):
                        row = start + i * entry.size
                        # Identifier syntax cannot predict its spelling. Keep
                        # only its zero padding and independently bounded IDs.
                        zero = retail.index(b'\0', row, row+32)
                        spans.append([zero, row+32])
                        if 0 < i < len(values)-1 and values[i-1]+1 == value == values[i+1]-1:
                            spans.append([row+32, row+36])
                    spans.append([pos, pos + entry.size])
                    if control:
                        for _ in range(512):
                            randomizer.shuffle(values)
                            if symbol_value_order(values):
                                raise ValueError('shuffled symbol values still satisfy the enumeration check')
                break
            if not name.endswith(b'\0') or (value > 0xffff and value != 0xffffffff):
                break
            key = name.rstrip(b'\0')
            if key in identifiers or not re.fullmatch(rb'[A-Za-z_][A-Za-z_0-9]*', key):
                break
            identifiers.add(key)
            values.append(value)
    return C.merge(spans)


def name_record_id_control(fields):
    """Shuffle IDs within 4 KiB windows and stride phases, keeping verified slice starts fixed."""
    buckets = defaultdict(list)
    for offset in sorted(fields):
        buckets[offset // NAME_RECORD_CONTROL_BLOCK, offset % NAME_RECORD_STRIDE].append(offset)
    randomizer = random.Random(0)
    longest = hit_trials = 0
    for _ in range(NAME_RECORD_CONTROL_TRIALS):
        shuffled = {}
        for offsets in buckets.values():
            values = [fields[offset] for offset in offsets]
            randomizer.shuffle(values)
            shuffled.update(zip(offsets, values))
        maximum = max((count for _, count in name_record_id_runs(shuffled)), default=0)
        longest = max(longest, maximum)
        hit_trials += maximum >= NAME_RECORD_MIN_FIELDS
    return longest, hit_trials


def verify_record_reads(disc, container, retail, classes):
    """Compare record candidates, including overlaps with earlier owners.

    This guards extraction independently of the file hash. Each class
    still needs its own reader, field rule or supported source.
    """
    for label in RECORD_CLASSES:
        for start, end in classes.get(label, ()):
            volume = scene_read_spans.VOLUMES[container]
            if not 0 <= start < end <= len(retail) or disc.slice(volume, start, end-start) != retail[start:end]:
                raise ValueError(f'{container} +0x{start:X}: {label} differs from disc read')


def structural_spans(observations, unknown):
    """Disjoint annotations on the remaining gaps. Never assign a second owner."""
    result = {}
    for label, spans in observations.items():
        part = C.intersection(spans, unknown)
        if part:
            result[label] = part
            unknown = C.subtract(unknown, part)
    return result


def opaque_read_counts(container, owned, partial_reads):
    """Count direct reads only where their own class won the partition."""
    counts = {label: C.size(owned[label]) for label in OPAQUE_READS.get(container, ())}
    for label, spans in partial_reads.items():
        counts[label] = C.size(C.intersection(owned[label], spans))
    return counts


def census(root, slus_map, slus_image, disc_root=None, derive=None, control=False, owners=None):
    """The report of every container.  owners, a dict, takes (bytes of the file, {class: extents}) of each."""
    root = Path(root)
    disc_root = root if disc_root is None else Path(disc_root)
    _, _, problems = check_text_imports(root, disc_root=disc_root)
    if problems:
        raise ValueError(problems[0])
    rows = C.records(root / 'ledger/rows.jsonl')
    regions = C.records(root / 'ledger/coverage_regions.jsonl')
    latest_regions = C.latest_regions(regions)
    residue = C.retail_residue_regions(regions)
    diagnostic = [record for record in residue if record['category'] == diagnostic_code.CLASS]
    if any(record['container'] not in ('main', 'town') for record in diagnostic):
        raise ValueError('diagnostic code record has an unexpected container')
    diagnostic_images = {(entry['container'], entry['foff']): entry
                         for entry in C.records(root / diagnostic_code.LOAD_LEDGER)} if diagnostic else {}
    registry = {row['id']: row for row in rows}
    instances = {(r['container'], r['foff'], r['size']): r
                 for r in C.records(root / 'ledger/instances.jsonl')}
    metadata = {r['container']: r for r in C.records(root / 'ledger/containers.jsonl')}
    compressed = compressed_code_spans(root, disc_root, latest_regions.values(), metadata)
    containers = {name: (r['bytes'], r['retail_sha1']) for name, r in metadata.items()}
    containers['slus'] = (524288, (root/'config/slus_006.14.sha1').read_text().split()[0])
    holes = json.loads((root / HOLE_MANIFEST).read_text())
    if not isinstance(holes, dict) or holes.keys() - containers.keys():
        raise ValueError('untyped hole manifest names an unknown container')
    older_menu = json.loads((root / OLDER_MENU_MANIFEST).read_text())
    if not isinstance(older_menu, list):
        raise ValueError('older menu stream manifest must contain a list of extents')

    def read_extent(container, start, size):
        with (disc_root / RETAIL[container]).open('rb') as file:
            file.seek(start)
            return file.read(size)

    repeats = verified_copy_spans(
        json.loads((root / REPEATED_EXTENTS_MANIFEST).read_text()),
        {container: size for container, (size, _) in containers.items()}, read_extent)
    images = load_maps(root, 'link')[0]
    views = json.loads((root/'link/physical_roots.json').read_text())
    native = C.module_data_ranges(root)
    placement_images = load_maps(root)[0]
    slus_retail = (disc_root / RETAIL['slus']).read_bytes()
    read_records = [row for row in latest_regions.values() if row['category'] in scene_read_spans.CATEGORIES]
    read_ranges = scene_read_spans.checked_ranges(root, disc_root, read_records, slus_retail, containers,
                                                 registry=registry)
    dispatch_reads = scene_read_spans.dispatch_file_list_ranges(root, disc_root, slus_retail, containers)
    fill_manifest = [] if derive == 'fill' else json.loads((root / FILL_MANIFEST).read_text())
    if not isinstance(fill_manifest, list) or {s.get('container') for s in fill_manifest} - containers.keys():
        raise ValueError('generated fill manifest names an unknown container')
    streams = json.loads((root / STREAM_MANIFEST).read_text())
    if not isinstance(streams, list) or {row.get('container') for row in streams} - containers.keys():
        raise ValueError('compressed stream manifest names an unknown container')
    stage, fill_streams, stream_records = {}, [], []
    for container, (expected_size, expected_sha1) in sorted(containers.items()):
        retail = slus_retail if container == 'slus' else (disc_root / RETAIL[container]).read_bytes()
        if len(retail) != expected_size or hashlib.sha1(retail).hexdigest() != expected_sha1:
            raise ValueError(f'{container}: disc input differs from the registered container')
        classes, imports, placements = defaultdict(list), [], []
        maps = sorted((images[id_] for id_ in views if images[id_]['container'] == container),
                      key=lambda view: view['foff'])
        cursor = 0
        map_entries = []
        for doc in maps:
            if doc['foff'] != cursor:
                raise ValueError(f'{container}: physical roots overlap or leave a gap')
            map_entries.extend(leaves(images, doc['image']))
            cursor += doc['size']
        if cursor != len(retail):
            raise ValueError(f'{container}: physical roots omit part of the container')
        for entry in map_entries:
            start, end = C.extent(entry)
            if entry.get('sha256'):
                hash_end = start + entry.get('hash_size', entry['size'])
                if hash_end > len(retail) or hashlib.sha256(retail[start:hash_end]).hexdigest() != entry['sha256']:
                    raise ValueError(f'{container} +0x{start:X}: map range SHA-256 differs')
                if entry.get('extractor'):
                    classes['verified_asset'].append([start, end])
                    imports.append([start, end])
            if entry.get('kind') == 'padding' and not any(retail[start:end]):
                classes['verified_zero_padding'].append([start, end])
            if entry.get('kind') == 'leftover' and not any(retail[start:end]):
                classes[ZERO_FILL].append([start, end])

        if container == 'dungeon':
            classes[OLDER_MENU] = older_menu_spans(older_menu, retail)
            pending = [C.extent(entry) for entry in map_entries
                       if entry.get('kind') == 'data' and entry.get('type') == 'typing pending']
            transfers = monster_bank_intervals(root, retail, slus_retail, placement_images, registry)
            classes['monster_bank_transfer'] = C.intersection(transfers, pending)
            classes[sprite_read_spans.CLASS] = sprite_read_spans.checked_ranges(
                root, disc_root, slus_retail, expected_size)
        if container == 'town':
            classes[sprite_read_spans.TOWN_CLASS] = sprite_read_spans.checked_town_ranges(root, retail)

        classes[diagnostic_code.CLASS].extend(diagnostic_code.checked_spans(
            (record for record in diagnostic if record['container'] == container),
            diagnostic_images, registry, retail))
        for record in residue:
            if record['container'] == container:
                span = C.extent(record)
                if 'retail_sha256' in record:
                    start, _ = span
                    hash_end = start + record.get('hash_size', record['size'])
                    if hash_end > len(retail) or hashlib.sha256(retail[start:hash_end]).hexdigest() != record['retail_sha256']:
                        raise ValueError(f'{container} +0x{start:X}: classified range SHA-256 differs')
                if record['category'] != diagnostic_code.CLASS:
                    classes[record['category']].append(span)
                if record['category'] == 'imported_retail_text':
                    imports.append(span)
        if container == 'slus':
            if Path(slus_image).read_bytes() != retail:
                raise ValueError('linked SLUS does not equal the disc executable')
            slus_classes, slus_assets = slus_spans(Path(slus_map).read_text(), retail,
                                                  classes['verified_zero_padding'])
            classes.update(slus_classes)
            imports.extend(slus_assets)
            against = library_signatures.findings(root, container, retail)
            if against:
                raise ValueError('library code: ' + '; '.join(against[:4]))
        else:
            text, data, alignment = C.overlay_c_ranges(rows, container, native)
            if C.intersection(classes[diagnostic_code.CLASS], text + data + alignment):
                raise ValueError(f'{container}: diagnostic code overlaps a compiled allocation')
            classes['c_text'], classes['c_data'] = text, data
            for category in C.RESIDUE_WITH_C & classes.keys():
                classes[category] = C.subtract(classes[category], text)
            for start, end in alignment:
                if any(retail[start:end]):
                    raise ValueError(f'{container} +0x{start:X}: native alignment was not zero-filled')
            classes['verified_zero_padding'].extend(alignment)
            for entry in rows:
                if entry['container'] == container and entry.get('foff') is not None and entry.get('source_row'):
                    placements.append(C.extent(entry))
            for doc in placement_images.values():
                if doc['container'] == container:
                    placements.extend(C.extent(r) for r in doc['entries']
                                      if r.get('row') and r['row'] != r['home'])
            for (c, off, size), record in instances.items():
                if c == container and record.get('result') == 'proven' and (
                        c, off, size, 'instance_excluded') not in latest_regions:
                    classes['proven_c_copy'].append([off, off+size])
            for record in latest_regions.values():
                if record['container'] == container and record['category'] == 'sdk_asm':
                    classes['sdk_asm'].append(C.extent(record))
            against = library_signatures.findings(root, container, retail)
            if against:
                raise ValueError('library code: ' + '; '.join(against[:4]))
            classes['sdk_asm'].extend(library_data_spans(
                container, [record for record in latest_regions.values()
                            if record['container'] == container and record['category'] == 'sdk_data'],
                retail, classes['c_text'] + classes['c_data'] + classes['sdk_asm']))

        classes.update(read_ranges.get(container, {}))
        classes[scene_read_spans.DISPATCH_FILE_LIST] = dispatch_reads.get(container, [])
        classes[COMPRESSED_CODE] = compressed[container]
        classes[UNTYPED_HOLE] = untyped_hole_spans(container, holes.get(container, []), map_entries, retail)
        if derive == 'fill':
            _, unknown = partition(len(retail), classes)
            fill_streams.extend(derive_fill(container, retail, unknown))
            continue
        classes[GENERATED_FILL] = generated_fill_spans(
            [stream for stream in fill_manifest if stream.get('container') == container], container, retail)
        lists = image_lists(retail)
        classes[IMAGE_LIST] = image_list_spans(retail, lists)
        if derive == 'streams':
            _, unknown = partition(len(retail), classes)
            stream_records.extend(derive_streams(container, retail, unknown))
            continue
        classes[COMPRESSED_STREAM] = compressed_stream_spans(
            [row for row in streams if row.get('container') == container], container, retail,
            listed_streams(retail, lists))
        classes[IMAGE_SOURCE] = image_list_source_spans(retail, lists)
        if container == 'dungeon':
            classes[IMAGE_RELOCATION_OFFSETS] = image_list_relocation_spans(retail, lists)
        stage[container] = dict(retail=retail, classes=classes, imports=imports, placements=placements,
                                monster_transfers=transfers if container == 'dungeon' else [],
                                map_entries=map_entries, lists=lists)

    if derive == 'fill':
        return fill_streams
    if derive == 'streams':
        return stream_records
    data = {container: item['retail'] for container, item in stage.items()}
    statuses = {}
    for container, item in stage.items():
        owned, unknown = partition(len(item['retail']), item['classes'])
        statuses[container] = status_map(owned, unknown)
        item['unknown_before_copies'] = unknown
        item['verified_padding'] = owned['verified_zero_padding']
    if derive == 'copies':
        unknown = {c: item['unknown_before_copies'] for c, item in stage.items()}
        records = copy_records(data, unknown, statuses)
        if 'town' in stage:
            records.extend(short_padding_gap_copies('town', data['town'], unknown['town'],
                                                    stage['town']['verified_padding'], records))
        return sorted(records, key=lambda record: (record['container'], record['foff']))
    copies, first_instances = copy_classes(checked_copies(json.loads((root / COPY_MANIFEST).read_text()), data),
                                           statuses)
    sector_copies = checked_sector_copies(data, statuses)
    same_offsets = same_offset_copies(data, statuses)
    result = {}
    for container, item in sorted(stage.items()):
        retail, classes, map_entries = item['retail'], item['classes'], item['map_entries']
        imports, placements = item['imports'], item['placements']
        classes.update(copies.get(container, {}))
        if container == 'town':
            classes[DEVKIT_SCENE_FIELDS] = checked_devkit_scene_fields(root, retail, rows)
            _, before_records = partition(len(retail), classes)
            id_fields = name_record_id_fields(retail, map_entries, before_records)
            classes[NAME_RECORD_ID] = name_record_id_spans(id_fields)
        observations = defaultdict(list)
        opaque = defaultdict(list)
        packs = []
        classes[SECTOR_COPY] = sector_copies.get(container, [])
        if container == 'dungeon':
            classes[IMAGE_SPRITES] = image_sprite_spans(
                retail, item['lists'], control=control, structural=observations[IMAGE_SPRITES])
            # The rules above fix some frame bytes. The reads bound the others without checking their content.
            opaque[IMAGE_SPRITES] = C.intersection(
                observations[IMAGE_SPRITES],
                checked_image_reads(root, retail, slus_retail, classes['c_text'], item['lists']))
            classes[IMAGE_SPRITES] = C.merge(classes[IMAGE_SPRITES] + opaque[IMAGE_SPRITES])
            classes[SIBLING_BANK] = checked_sibling_banks(
                root, retail, slus_retail, classes['c_text'], registry, item['monster_transfers'])
            observations[TREE_PAGE] = tree_page_spans(retail)
            classes[ABILITY_END] = ability_label_spans(root, retail, classes['c_text'], rows)
            classes[SEQUENCE_END] = sequence_padding_spans(retail, classes['verified_asset'], control=control)
            classes[LINKED_DISPATCH] = linked_dispatch_spans(
                retail, classes['c_text'], classes['verified_asset'], rows)
            classes[SINGLE_PAGE] = single_page_headers(retail, control=control)
            classes[EMPTY_FLOOR] = empty_floor_spawn_spans(
                retail, classes[scene_read_spans.FLOOR_SPAWNS], classes[GENERATED_FILL], control=control)
            classes[EFFECT_PARTS] = effect_sprite_spans(
                retail, classes['c_text'], classes[GENERATED_FILL], control=control,
                structural=observations[EFFECT_PARTS])
            classes[ALT_FACTORY] = alternate_factory_spans(
                retail, classes['c_text'], classes[SIBLING_BANK], classes[GENERATED_FILL], control=control)
            observations[DISPLACED_SPRITE] = checked_displaced_sprites(
                root, retail, classes.get(sprite_read_spans.CLASS, []), control=control)
            classes[FAMILIAR_SPELL] = checked_familiar_spells(root, retail, slus_retail, classes, registry)
            classes[STATUS_PORTRAITS] = checked_status_portraits(root, disc_root, retail, slus_retail, item['lists'])
            image = Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')
            with scene_read_spans.Disc(image) as disc:
                first, _ = disc.locate(scene_read_spans.VOLUMES['dungeon'])
            classes[STATE_IMAGE] = state_image_spans(retail, dungeon_lba=first, control=control)
        if container == 'town':
            classes[STATE_IMAGE] = state_image_spans(
                retail, control=control, structural=observations[STATE_IMAGE])
            classes[PALETTE_LIST] = palette_list_spans(retail)
            classes[SEPIA_PAGE] = sepia_palette_spans(
                retail, control=control, structural=observations[SEPIA_PAGE])
            classes[PACKED_GRAPHICS] = packed_graphics_spans(
                retail, item['lists'], control=control, packs=packs, structural=observations[PACKED_GRAPHICS])
            records = 0x800d2644 - scene_read_spans.TOWN_ENGINE_DELTA
            plots = 0x800d2ea4 - scene_read_spans.TOWN_ENGINE_DELTA
            options = template_building_slots(retail[records:plots], retail[plots:plots + 34 * 8])
            classes[TOWN_STATE_TEMPLATE] = town_state_template_spans(
                retail, options, control=control, structural=observations[TOWN_STATE_TEMPLATE])
            image = Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')
            with scene_read_spans.Disc(image) as disc:
                first, size = disc.locate(scene_read_spans.VOLUMES['town'])
                if size != len(retail):
                    raise ValueError('Town volume size mismatch')
            classes[OBJECT_CACHE] = town_cache_record_spans(retail, first, read_records, options)
            classes[HUT_SCENE] = town_hut_spans(retail, first, read_records, options)
            paired = {}
            paired[PAIRED_HOME] = paired_home_spans(retail, first, read_records, slus_retail, control=control)
            classes[HOME_SIDE] = home_side_room_spans(retail, first, read_records, options)
            classes[ROOM_SCRIPT] = script_map_spans(retail, first, read_records, slus_retail, control=control)
            observations[EMPTY_CHOICE] = empty_choice_spans(retail, first, classes[ROOM_SCRIPT], control=control)
            classes[EXIT_HOME] = exit_home_spans(retail, first, read_records)
            classes[POLYGON_DEBUG] = polygon_debug_spans(retail, control=control)
            paired[RELATIVE_SECTOR], selected = optional_script_spans(retail, first, slus_retail, control=control)
            paired[INDEXED_DRAFT] = indexed_draft_spans(retail, control=control)
            drafts = list(draft_images(retail, first))
            observations[SCENARIO_DRAFT] = scenario_draft_spans(retail, drafts, control=control)
            observations[DRAFT_MENUS] = draft_menu_spans(retail, drafts, control=control)
            observations[FLAG_SCENES] = flag_scene_spans(retail, drafts, control=control)
            observations[JUMP_ROOM] = six_jump_spans(retail, drafts, control=control)
            observations[ASM_PREFIX] = assembler_prefix_spans(retail, drafts, control=control)
            paired[EIGHT_JUMP] = eight_jump_spans(retail, drafts, observations[ASM_PREFIX], control=control)
            paired[RELINKED_SCRIPT] = relinked_script_spans(retail, drafts, control=control)
            paired[MOVED_DRAFT] = moved_script_spans(retail, drafts, control=control)
            observations[DRAFT_DISPATCH] = draft_dispatch_spans(retail, drafts, control=control)
            observations[DETACHED_MESSAGES] = draft_series_spans(
                retail, drafts, observations[DRAFT_DISPATCH], classes['verified_asset'], control=control)
            observations[AFTER_TABLE] = post_table_spans(retail, drafts, observations[DRAFT_DISPATCH], control=control)
            directory = jump_directory(retail, drafts, observations[DRAFT_DISPATCH], observations[AFTER_TABLE],
                                       observations[DETACHED_MESSAGES], control=control)
            observations[DRAFT_DIRECTORY] = directory[0]
            classes[ROW_REMAINDERS] = jump_directory_copies(
                retail, directory, classes['verified_asset'], control=control, structural=observations[ROW_REMAINDERS])
            observations[MENU_PARTS] = interrupted_spans(retail, drafts, observations[DRAFT_DISPATCH], control=control)
            observations[DRAFT_MESSAGES] = draft_message_spans(
                retail, drafts, observations[DRAFT_DISPATCH], control=control)
            paired[FIXED_SCENES] = fixed_scene_spans(root, retail, rows, control=control)
            classes[SCENE_DIAGNOSTICS] = scene_diagnostic_spans(root, retail, rows, classes['verified_asset'])
            program = devkit_program(root, retail, rows, drafts)
            classes[DEVKIT_PATHS] = devkit_scene_files(program, control=control)
            paired[SCENE_VARIANTS], peer_base, stop = devkit_full_rows(retail, program, rows, drafts, control=control)
            paired[SCENE_PAGE] = numbered_script_spans(retail, program, peer_base, control=control)
            early = early_scene_pages(retail, drafts, control=control)
            paired[EARLY_PAGE] = early[0]
            observations[EARLY_CALLS] = early_handler_spans(retail, early, observations[DRAFT_DISPATCH], control=control)
            paired[SCENE_LOCAL] = local_scene_spans(retail, program, peer_base, stop, control=control)
            # Freeze the earlier owners before any copy. A selected
            # optional script also has its own checked descriptor.
            supported = C.merge([[a, b] for a, b, kind in statuses[container] if kind in ('content', 'extent')])
            for label in PAIRED_CLASSES:
                match = paired[label]
                observations[label] = match.observed
                if label == RELATIVE_SECTOR:
                    classes[label] = selected + match.copies(retail, supported + selected)
                    opaque[label] = selected
                else:
                    classes[label] = match.copies(retail, supported)
        if container == 'main':
            card = CardProgram(retail, images['main/ll34_269000_80400000'], rows,
                               name_inputs.table(root / 'config/names.tsv'))
            classes[CARD_HEADER] = card_header_spans(card, opaque=opaque[CARD_HEADER])
            classes[CARD_CURSOR] = card_cursor_spans(card, control=control)
            classes[CARD_FILES] = card_file_spans(
                card, opaque=opaque[CARD_FILES], structural=observations[CARD_FILES])
            classes[CARD_LAYOUT] = card_dialogue_spans(
                card, control=control, opaque=opaque[CARD_LAYOUT], structural=observations[CARD_LAYOUT])
            classes[CARD_LABELS] = card_label_spans(
                card, control=control, opaque=opaque[CARD_LABELS], structural=observations[CARD_LABELS])
            classes[CARD_ORDER] = card_order_spans(card, control=control)
            classes[CARD_PACKET] = card_packet_spans(card)
            classes[CARD_ENTRY] = card_entry_spans(card)
        observations[COLOUR_RAMP] = colour_ramp_spans(retail, control=control)
        if container in ('dungeon', 'town'):
            classes[IMAGE_PADDING] = image_padding_spans(retail, item['lists'], packs)
        owned, unknown = partition(len(retail), classes)
        if container == 'town':
            observations[REPRODUCED_STREAM] = reproduced_stream_spans(retail, classes[COMPRESSED_STREAM], unknown)
            symbols = symbol_table_spans(
                retail, control=control, structural=observations[SYMBOL_TABLE])
            owned[SYMBOL_TABLE] = C.intersection(unknown, symbols)
            unknown = C.subtract(unknown, symbols)
        owned[SAME_OFFSET_COPY] = C.intersection(unknown, same_offsets.get(container, []))
        unknown = C.subtract(unknown, owned[SAME_OFFSET_COPY])
        if container in ('dungeon', 'town', 'main'):
            image = Path(os.environ.get('AZURE_CLEAN_DISC') or root / 'bin/Azure Dreams.bin')
            with scene_read_spans.Disc(image) as disc:
                verify_record_reads(disc, container, retail, {**owned, **classes})
        structure = structural_spans(observations, unknown)
        compiled_map_data = [C.extent(entry) for entry in map_entries
                             if entry.get('kind') == 'data' and entry.get('type') == 'compiled data']
        if C.subtract(compiled_map_data, owned['c_data']):
            raise ValueError(f'{container}: physical map data lacks compiled ownership')
        unknown_reasons = Counter()
        by_kind = defaultdict(list)
        names = {'data': 'typing_pending', 'unresolved': 'no_evidence_label',
                 'code_region': 'code_candidate', 'padding': 'unverified_padding'}
        for entry in map_entries:
            by_kind[names.get(entry.get('kind'), 'other')].append(C.extent(entry))
        for reason, spans in by_kind.items():
            count = C.size(C.intersection(spans, unknown))
            if count:
                unknown_reasons[reason] = count
        if sum(unknown_reasons.values()) != C.size(unknown):
            raise ValueError(f'{container}: incomplete unknown byte accounting')
        if owners is not None:
            owners[container] = retail, owned
        counts = {label: C.size(spans) for label, spans in owned.items()}
        counts['unclassed'] = C.size(unknown)
        c_bytes = owned['c_text'] + owned['c_data']
        result[container] = dict(
            file_bytes=len(retail), classes=counts,
            opaque_reads=opaque_read_counts(container, owned, opaque),
            structural_only={label: C.size(parts) for label, parts in structure.items()},
            untyped_hole_extents=len(classes[UNTYPED_HOLE]),
            c_placement_bytes=C.size(C.intersection(placements, c_bytes)),
            unclassed_bytes_in_verified_copies=C.size(C.intersection(unknown, repeats.get(container, []))),
            unclassed_first_instance_bytes=C.size(C.intersection(unknown, first_instances.get(container, []))),
            imported_by_class={label: n for label, spans in owned.items()
                               if (n := C.size(C.intersection(spans, imports)))},
            unclassed_by_reason=dict(sorted(unknown_reasons.items())),
        )
        if control:
            parses, longest = strict_parse_control(retail, c_bytes)
            result[container].update(strict_parses_in_c=parses, longest_strict_parse_in_c=longest)
            if container == 'town':
                result[container]['name_record_id_control'] = name_record_id_control(id_fields)
    return result


def dump_copies(records):
    """One record per line, in the manifest order."""
    return '[\n' + ',\n'.join(json.dumps(record, sort_keys=True) for record in records) + '\n]\n'


def dump_fill(streams):
    """One stream per line."""
    return '[\n' + ',\n'.join(json.dumps(stream, sort_keys=True) for stream in streams) + '\n]\n'


# Rows of the summary table that are not classes: the container size, the compiled-C share of the placed rows and
# the opaque-read subtotal (bytes of checked reads whose contents stay opaque; a part of the checked classes, the
# figure the README census row quotes).  A reader adds the classes only.
TABLE_EXTRA_ROWS = ('file_bytes', 'c_placement_bytes', 'opaque_read_subtotal')


def table(report):
    names = sorted(report)
    labels = ['file_bytes', *CLASSES, 'unclassed', 'c_placement_bytes']
    lines = ['class\t' + '\t'.join(names) + '\ttotal']
    for label in labels:
        values = [report[c].get(label, report[c]['classes'].get(label, 0)) for c in names]
        lines.append(label + '\t' + '\t'.join(map(str, (*values, sum(values)))))
    values = [sum(report[c].get('opaque_reads', {}).values()) for c in names]
    lines.append('opaque_read_subtotal\t' + '\t'.join(map(str, (*values, sum(values)))))
    return '\n'.join(lines) + '\n'


def read_table(text):
    """The report shape table() needs, read back from a summary table (classes, file_bytes, c_placement_bytes and
    the opaque-read subtotal as one opaque read per container), so a reader recomputes totals() and readme_row()
    from the committed file alone.  A table written before the subtotal row has no opaque reads."""
    rows = [line.split('\t') for line in text.splitlines() if line]
    names = rows[0][1:-1]
    report = {c: {'classes': {}} for c in names}
    for label, *values in rows[1:]:
        if len(values) != len(names) + 1 or sum(map(int, values[:-1])) != int(values[-1]):
            raise ValueError(f'summary row {label} does not add up to its total')
        for c, value in zip(names, values):
            if label == 'opaque_read_subtotal':
                report[c]['opaque_reads'] = {'summary': int(value)}
            elif label in TABLE_EXTRA_ROWS:
                report[c][label] = int(value)
            else:
                report[c]['classes'][label] = int(value)
    return report


def check_summary(report, summary):
    if summary.read_text() != table(report):
        raise ValueError(f'physical class totals differ from {SUMMARY}')


def totals(report):
    """(disc bytes, with C, checked, declared, unclassed) over all containers."""
    total = defaultdict(int)
    for container in report.values():
        for label, count in container['classes'].items():
            total[label] += count
    compiled = total['c_text'] + total['c_data']
    checked = sum(total[label] for label in CHECKED_CLASSES)
    unclassed = total['unclassed']
    declared = sum(total.values()) - compiled - checked - unclassed
    return sum(container.get('file_bytes', 0) for container in report.values()), compiled, checked, declared, unclassed


def stream_floor_note(report):
    """The negative control of the scanned-stream floor, or a refusal when the floor does not exceed it."""
    parses = sum(container.get('strict_parses_in_c', 0) for container in report.values())
    longest = max((container.get('longest_strict_parse_in_c', 0) for container in report.values()), default=0)
    if longest >= SCANNED_STREAM_MIN_SIZE:
        raise ValueError(f'a stream parse inside bytes with C is {longest} bytes long: the scanned-stream floor '
                         f'({SCANNED_STREAM_MIN_SIZE}) must exceed it')
    return (f'NOTE\tstream_floor\tThe stream scan accepts {parses:,} parses that lie wholly inside bytes with C; '
            f'the longest is {longest} input bytes. Scanned streams that no image command list names are kept from '
            f'{SCANNED_STREAM_MIN_SIZE} bytes.')


def name_record_id_control_note(report):
    longest, hit_trials = report.get('town', {}).get('name_record_id_control', (0, 0))
    if longest >= NAME_RECORD_MIN_FIELDS:
        raise ValueError(f'a shuffled name ID run is {longest} fields long: the name ID floor '
                         f'({NAME_RECORD_MIN_FIELDS}) must exceed it')
    return (f'NOTE\tname_record_id_control\t{hit_trials}/{NAME_RECORD_CONTROL_TRIALS} shuffled trials contain a '
            f'run of at least {NAME_RECORD_MIN_FIELDS} fields. The longest shuffled run is {longest} fields.')


def headline(report):
    _, compiled, checked, declared, unclassed = totals(report)
    return (f'{compiled:,} bytes with C, {checked:,} bytes with a checked class, '
            f'{declared:,} bytes with a declared class, {unclassed:,} bytes unclassed')


README = Path('README.md')
README_ROW = re.compile(r'^\| Disc census, .*$', re.M)


def opaque_read_bytes(report):
    """Net assigned bytes, including only the opaque portions of mixed records."""
    return sum(sum(item.get('opaque_reads', {}).values()) for item in report.values())


def readme_row(report):
    """The census row of README.md's measurement table."""
    disc, compiled, checked, declared, unclassed = totals(report)
    return (f'| Disc census, {disc:,} bytes | **{compiled:,}** with C, **{checked:,}** in checked classes, '
            f'including **{opaque_read_bytes(report):,}** in bounded reads with opaque contents, '
            f'**{declared:,}** in declared classes, **{unclassed:,}** unclassed |')


def check_readme(report, text):
    """Refuse a README whose census row is missing, repeated or differs from the census."""
    rows = README_ROW.findall(text)
    if rows != [readme_row(report)]:
        raise ValueError(f'{README} census row differs from the census (run --write-readme)')


def write_readme(report, text):
    """README text with its one census row regenerated."""
    if len(README_ROW.findall(text)) != 1:
        raise ValueError(f'{README} needs exactly one census row')
    return README_ROW.sub(lambda _: readme_row(report), text)


COVERAGE_DOC = SUMMARY.with_suffix('.md')
RECORD_CHECKS = {
    IMAGE_SPRITES: (
        'The Dungeon lists with commands 1, 1, 6 and 9 supply two adjacent image rectangles and a palette. '
        'The frame table and its parts must fit between the list and the first stream or start immediately '
        'after the palette. Three groups of timed frames must end in links to their own first records. '
        'Each kind-2 reference must land on a chain start, as determined independently by the end flags '
        'in the 12-byte parts. The check bounds every texture rectangle and palette index to the uploads. '
        'See `src/engine/texture/offset_sprite_part_chains.c` and '
        '`src/dungeon/effect/dispatch.c:1044-1075,1195-1200,1243-1245`. '
        'Within referenced chains count the command and page, plus palette and rectangle bytes '
        'only where the other fields leave a single value. The flip bit leaves the flag byte '
        'variable. Both signed coordinates are free. Timed records allow several durations '
        'and group ends allow two kinds, so omit the respective low bytes. Count back-links '
        'and only the bytes of a frame offset that cannot change to select another valid '
        'chain while retaining a reference to the first one. All other record bytes, including '
        'unreferenced chains, supply structural evidence only. '
        'The command 9 loop itself changes only the first pointer. With frame targets held fixed, '
        '`--check` shuffles whole parts 512 times per table and refuses any surviving layout. '
        'Nine of the ten lists have a compiled reader. In all seven cache slots of nine species the '
        'monster code passes one CD descriptor to '
        '`src/engine/graphics/run_cd_image_commands.c:29-37`, first to load the list and then to run '
        'it. The descriptor gives the sector and the number of sectors. The bytes of the frame tables '
        'that the layout does not fix are opaque reads: the transfer bounds them and their content '
        'is not checked. No descriptor names the tenth list, so its free bytes stay unclassed.'),
    DISPLACED_SPRITE: (
        'Dungeon species 48 fails the normal metadata pointer check. Its second index '
        'repeats alternate group positions as frame numbers and byte offsets. At a unique group '
        'boundary the remaining frame links, part count and reverse texture offsets agree on a '
        'single displacement. The check follows the offset lists '
        '(`src/engine/graphics/upload_entry_textures_wide.c:15-20`) and parses nibble packets '
        '(`src/engine/resource/decode_or_copy_resource_pixels.c`) to each next offset. '
        'The same displacement splits the four-block page across transfers. Each distinct '
        'rectangle has color, none overlap and all pixels outside them are zero. '
        '`--check` rejects all 512 byte shifts of the page. The word after the second index '
        'is omitted. The two descriptor formulas in `src/engine/graphics/` '
        '(`build_sprite_metadata_read_descriptor.c:17-24` and `build_sprite_image_read_descriptor.c:15-21`) '
        'give separate 26- and 17-sector reads. Both are compared with the disc. '
        'The proposed split is structural evidence only. The actual 26-sector metadata '
        'read contains pointers outside its bounds. The relocator '
        '(`src/engine/texture/relocate_sprite_metadata_pointers.c:15-31`) applies no such correction.'),
    FAMILIAR_SPELL: (
        'For each usable ball below subtype 16 the three elements select three abilities '
        '(`src/dungeon/item/use_magic_ball.c:69-95`). Hikewne gets a separate initial ability '
        'from the resident stat table (`src/engine/entity/init_monster_from_stats.c`). '
        'Its action handler uses the first slot for both normal and coordinated casting '
        '(`src/dungeon/monster/hikewne/update_hikewne_spell_cast.c:46-89,128-143`). '
        'The census checks the normal and equipped alternate mappings, the 12-sector extent and '
        'the entry word returned by `src/dungeon/spell/casting_and_effect_loading.c:17-34,200-248`. '
        'The entry must point at compiled C. Where the first unit owns the entry and switch tables, '
        'its registered body offset must agree and every case must point into compiled text in the bank. '
        'This checks additional transfer extents. It leaves individual payload field meanings open.'),
    STATE_IMAGE: (
        'Only the four Dungeon presets at LBA 0x399D + 12 times the index have a reader '
        'for the whole body through +0x5C83 (`src/dungeon/level/setup.c:197-206`). '
        'Town images have no such reader. Count fixed header words, active inventory pointers, '
        'the carry index permutation and consecutive indices, the map rectangle and the ordered '
        'item keys that continue across two headerless tables. Stop at the first null pointer '
        'or vacant storage slot. Leave empty space, species matches, masked flag bytes, names, '
        'matching inventory and snapshot prefixes, and the four-byte repetitions at the ends '
        'of 84-byte snapshots as structural observations. The separately checked carry indices '
        'start at +0x2234 and refer to a layout with 136-byte records. '
        'The title, nonempty icons, log bounds and text index help identify the layout. '
        'Counted actions follow the coalescing rule in '
        '`src/dungeon/action_log/append_packed_action_record.c:35-65`, but the rule cannot recover '
        'their counts or tags. Leave these observations unclassed without separate evidence. '
        'No checksum validity or Town disc read is inferred. '
        '`--check` rejects 512 snapshot shuffles per image. Both Town state checks pair '
        'consecutive images at 12-sector stride, using the preceding image for an odd final '
        'member. The comparison requires 95% agreement, at least as many nonzero matches as '
        'differences and 32 distinct shared nonzero values. `--check` rejects rotations of '
        'the second body by 1 to 512 bytes. Neighbor agreement alone is structural only.'),
    PALETTE_LIST: (
        'Standalone Town palette lists use 16-byte command 6 entries ending in a zero command. '
        'Each entry uploads 16 blocks of 16 colors to a distinct aligned slot. '
        'The source offsets may be out of order and one strip can supply multiple destinations. '
        'The distinct 512-byte strips must fill the area immediately after the terminator '
        'without holes or overlap. Flag 2 skips caching and leaves the upload enabled '
        '(`src/engine/graphics/run_image_load_commands.c:47-54,83-90`, '
        '`src/engine/graphics/upload_vram_row_and_cache.c:17-31`).'),
    REPRODUCED_STREAM: (
        'An earlier parse can hide a second stream by taking a few bytes at its boundary. '
        'The census tries Town sector starts and the aligned space between two checked streams '
        'when the first word overlaps unclassified bytes. It requires the ordinary scan floor '
        'and token tests, an exact terminator and byte-for-byte reproduction by the greedy '
        'encoder from `tools/decoded/lz.py`. The manifest and its non-overlap rule are unchanged. '
        'These round trips lack an independent digest of the decoded output. They locate '
        'possible streams without establishing ownership. Alignment bytes are omitted.'),
    RELINKED_SCRIPT: (
        'The table passed in `src/town/script/flgtst.c` bounds a set of Town draft scenes. '
        'For scripts beginning with two absolute jumps (`src/engine/script/vm/script_jump.c:5-9`), '
        'the check seeks a unique separate sector with the same target pair linked at zero. '
        'Every 32-bit address on page 0x8070, including unaligned words, must point inside the '
        'image and equal the corresponding offset after rebasing. At least eight different '
        'targets are required. Through the last such word, at least 97% of bytes must agree '
        'after rebasing and a marker substitution (0xF9 to 5 with the same index below 64). '
        'These matches locate corresponding fields. The remaining edits and suffix are excluded. '
        '`--check` shifts each counterpart by 1 to 512 bytes after the initial jumps and rejects '
        'any surviving pair. This proves correspondence between builds. Execution remains open.'),
    SYMBOL_TABLE: (
        'Two sector-aligned Town symbol tables have 678 and 2,909 entries. A 32-byte identifier '
        'precedes its little-endian value. Names must be unique ASCII identifiers with a null '
        'terminator and only zero padding. Values fit in 16 bits or equal the all-ones word. '
        'At least the first 64 values must be consecutive. At least three quarters of all '
        'adjacent pairs must increment by one. An empty name and an all-ones word end each table. '
        '`--check` shuffles the values 512 times per table while keeping the names fixed. '
        'Count only zero padding, the terminal record and values predicted by consecutive '
        'values on both sides. Identifier spellings and other values have structural evidence '
        'only. The earlier ID check retains its fields.'),
    TOWN_STATE_TEMPLATE: (
        'The headerless Town templates have an empty action log and scale 0x5000. The check '
        'requires adjacent 12-sector images, two terminated double-byte names, a bijection '
        'between the item pointers and active inventory, no creature records, matching floor '
        'words 84 bytes apart and the map rectangle. Every occupied building ID must be unique. '
        'Each of 34 pairs at +0x33A4 must be an initial pair from the Town slot table '
        '(`src/town/map/load_building_slot_states.c:15-19`), a reciprocal upgrade or a '
        'dimension-compatible replacement on an eligible plot '
        '(`src/town/map/building_animation_and_lots.c`, `CheckBuildBuildingLand`). The pending ID can become '
        'the current one (`src/town/map/apply_building_pending_updates.c`). '
        '`--check` shuffles the 34 pairs 512 times per image. The word at +0x22C predicts '
        'both pairs of empty indices inside the cleared carry area. Both Town layouts '
        'compare the 80 bytes starting at +0x2D0C and +0x2D60, the preceding words '
        'separately and the last two bytes of each of 17 speaker records '
        '(`src/engine/script/vm/script_set_speaker_resource_and_fallback.c:13-19`). With no pending '
        'palette update, require equal palette pairs. With one, require its ID followed '
        'by the previous ID '
        '(`src/town/map/build_land_building.c:10-37`, '
        '`src/town/map/apply_building_pending_updates.c`). '
        'A building byte counts only if the slot tables and all the other slot bytes determine '
        'it uniquely. Also count active pointers and fixed viewport fields. The name padding, '
        'vacant slots, cleared areas, indicators, sentinels and all internal repetitions are '
        'structural only. Neither an internal mirror nor an equal neighbor proves a byte.'),
    PAIRED_HOME: (
        'The descriptor blocks in the Town engine and Square agree on two adjacent '
        'home images after the primary entry. In each, four object sets encode the '
        'rank, the initializer binds the third table and all referenced first choices '
        'lead to terminated spawn lists. Both direct lists agree on all three doors. '
        'Their placement is checked against the corresponding home variant, allowing '
        'horizontal changes in whole tiles. The hut and side maps have a common sector '
        'displacement. The four cache headers have a separate, unique common displacement '
        'that fits consecutive sectors, IDs, lengths and trailers. Compare normalized '
        'bytes at both sites. The stored sector addresses do not identify current cache reads. Each '
        'pair must match at 99% of offsets after accounting for the verified fields. '
        'Differing bytes outside those fields are excluded. Rotating the second member '
        'by 1 to 512 bytes gave 0 matches in 1,536 trials over the three pairs.'),
    HOME_SIDE: (
        'The home event handler selects either of two tables through service 0x2D4 '
        '(`src/town/scene/player_home/event/home_event_phases_and_object_sets.c:28-46,82-89`). '
        'It calls `src/town/shop/get_player_homerank.c:9-23` using the building in '
        'slot 11. Both tables agree on a direct spawn list for each rank. Each has a '
        'single variant-0 interior door with a constant true bitmap entry. '
        '`src/town/map/door/entry_and_transitions.c:235-275` passes its map record directly to the same '
        'scene loader as the hut. Check all three transfers, plus the '
        'short cache at rank 1 through the object-set reader. Two empty choice lists '
        'provide no such cache evidence.'),
    RELATIVE_SECTOR: (
        'The optional selectors in `src/engine/resource/optional_map_resource.c:17-24,27-31,34-38` each '
        'name one sector through a CD descriptor. Require an identical '
        'sector elsewhere, a numeric tag, at least two entries, '
        '128 script instructions or glyphs, four distinct direct destinations '
        'and an inline choice. Check all relative offsets and walk every '
        'instruction after the tag through the last operand, excluding sector '
        'padding. Independent entries cannot reach back into an earlier entry. '
        'A joint graph rejects conflicting operand and instruction boundaries. '
        'Rotating both copies together with the tag and padding fixed gave 0 '
        'matches over all 2,675 nonzero shifts of the two programs. Only the two '
        'descriptor targets have independent reads. Their contents remain opaque. '
        'Only those reads enter the opaque subtotal. The other instances need '
        'a supported earlier source under the paired copy rule.'),
    ROW_REMAINDERS: (
        'Every row after the first follows a reserved area and a '
        'three-byte remainder. Require eight distinct remainders. '
        'Exactly one earlier sector of that image reproduces all 24 bytes at the same '
        'offsets. Count only whole remainders with independently verified sources. The '
        'source inside a parsed choice has structural evidence only. None of 512 shifts '
        'reproduced the set.'),
    DRAFT_DIRECTORY: (
        'Find one sector of nine word-aligned rows with 26 distinct '
        'direct jumps. Reconcile the ordered groups against the preceding '
        'image. Require all dispatch initializers, the two unindexed '
        'setups and checked program, table or direct jump boundaries. '
        'Include a prefix of eight consecutive flag clears before one '
        'initializer and the stop before another. None of 512 shifts '
        'of all destinations passed.'),
    DETACHED_MESSAGES: (
        'Identify two standalone copies of the flag setup in a '
        'checked dispatch image. Each writes to the word immediately '
        'after its stop. Check the intervening and adjacent messages, '
        'including every inline choice address, with independent '
        'bounds from the dispatch and the two variables. Preserve '
        'already checked text with single-byte digits, and omit '
        'inter-entry residue. None of 3,072 shuffled groups passed.'),
    AFTER_TABLE: (
        'Parse the space between four checked dispatch tables and '
        'their variables as consecutive direct jumps with optional '
        'terminators. All nine distinct word-aligned targets must '
        'decode together, separately cover complete contiguous '
        'programs, and avoid each other and the jump records. Include '
        'zero alignment after a variable when a target immediately '
        'follows. None of 512 word shifts of the destinations passed.'),
    MENU_PARTS: (
        'Two more tables share an initializer and index variable with '
        'the checked handlers. Both have one unfinished menu. Require '
        'two option markers matching a complete sibling, a full fit '
        'between adjacent entries and intact surrounding programs. One '
        'fragment has both addresses and both clear/stop arms without '
        'a choice opcode. The other has a two-choice header with just '
        'one address leading to its response. These are stored '
        'structures, excluded from normal script dispatch. None of '
        '1,024 shifted tables passed.'),
    DRAFT_MESSAGES: (
        'Use the accepted handler groups to bound intervening entries. '
        'Fit whole messages, choice targets and zero word alignment '
        'exactly between checked spans. Require at least 24 glyphs, a '
        'marker or menu and an end instruction. Permit a nonstandard '
        'glyph only if repeated in the checked handlers of that image. '
        'None of 5,632 shuffled bodies passed. Separately derive short '
        'zero gaps between a terminal instruction or the end of a '
        'dispatch variable and the next aligned entry.'),
    EARLY_CALLS: (
        'The fourth counterpart ends at two adjacent subroutines of '
        'the checked seven-way dispatch. Compare both subroutines with '
        'the third page. Resolve both calls by ordinal, match six full '
        'handlers and require the remaining handler to end at an '
        'instruction boundary of a longer version. The extra initial '
        'message has the same marker, a complete graph and a terminator '
        'touching the next entry. Follow the post-table jump back to '
        'the fourth counterpart. None of 512 body rotations passed.'),
    EARLY_PAGE: (
        'Locate the unique four consecutive sector IDs before the '
        'drafts. A choice arm following each inline table gives the same '
        'link address five times in three pages. Compare pages one, two '
        'and four with the first entry and two direct jump targets of a '
        'single relative image. Require each full instruction graph, '
        'normalized address, glyph and marker to agree. Leave the gap '
        'between separate entries out. None of 2,560 shifted entry '
        'addresses passed. This identifies stored versions only.'),
    EMPTY_CHOICE: (
        'In one room selected by a checked map change, follow '
        '`src/town/scene/race_track/init_keima2_scene.c:4-6`, the object-set '
        'table and `src/town/scene/common/dispatch_first.c:7-9` to a second '
        'sector and position key 21. Both addresses, the cache key and '
        'the length must fit the two adjacent choice arms and their '
        'terminators. None of 443 body rotations passed. The spawn list '
        'contains only a terminator. '
        '`src/town/scene/library_of_scenes/build_object_set_and_select_lists.c` '
        'skips installation for that count. This checks stored structure.'),
    SCENE_DIAGNOSTICS: (
        'Resolve the six diagnostic strings used under '
        '`src/town/devkit/` in `dev_report_kind_mode_sno.c:8-13` '
        'and `redraw_busy_entry_list.c:12-15`. Match the '
        'argument types, label boundaries and zero alignment, then '
        'require the entire block to equal an independently verified '
        'asset immediately preceding a second reporter of the same size.'),
    FIXED_SCENES: (
        'Two pairs of Town list loaders locate their rows using the '
        'same offsets in the compiled code. See `src/town/devkit/` '
        '`redraw_busy_entry_list.c:9-22` and '
        '`setup_data_and_resolve_record_indices.c:9-23`, each used '
        'by two images. Require identical '
        'nonpointer fields and compare the resolved callbacks, flag '
        'pairs, list pointers, numbered keys and every program after '
        'relocation. The long layout leaves one differing halfword '
        'outside the proof. Zero of 1,024 code rotations and zero of '
        '1,024 metadata shuffles passed.'),
    SCENE_LOCAL: (
        'Between the devkit jump records and the second initializer, '
        'decode the adjacent programs as one graph. Derive their '
        'displacement from the first flag row in each compilation. '
        'Require exact agreement after relocating every local target '
        'and the final zero word referenced by the table load. Check '
        'the zero alignment between programs only in the linked copy. '
        'None of 512 shifts of the other image matched.'),
    SCENE_PAGE: (
        'The file descriptors pack a one-sector transfer to the word '
        'before the numbered names. Its initial value is the sector '
        'length of the enclosing image. Require consecutive IDs on the '
        'following eleven pages. Two have no body. Match the parallel '
        '32-byte rows by flag links. Each nonempty page has one unique '
        'counterpart at a corresponding address. Decode both instruction '
        'graphs, including every choice, and compare their full bodies '
        'after relocation and marker normalization. None of 4,608 '
        'shifted addresses matched. The agreement does not establish '
        'which files actually load.'),
    SCENE_VARIANTS: (
        'The devkit row tables have a second compilation at a sector '
        'origin determined from the repeated list pointers. Require four '
        'complete lists with identical nonpointer fields and a bijection '
        'between the twelve distinct targets. Trace nine jumps to '
        'consecutive native call records, a default message and a loop. '
        'Every call in both images must point to a registered function. '
        'Compare the leading record and reconcile the duplicated start '
        'routine and entry pointer. No permutation among 512 shuffled '
        'lists of whole records matched. This checks layout beyond the '
        'fields consumed by the list initializer.'),
    DEVKIT_PATHS: (
        'Under `src/town/devkit/`, `shop_run_open_sequence.c:17-23` '
        'passes the same selection to `load_scene_data_block.c:28-34` '
        'and `invoke_indexed_runtime_operation.c:6-15`. Check both calls, '
        'use the parallel populated row pointers to bound the selector '
        'bytes and verify all 11 eight-byte entries. Each has the same '
        'packed destination just before the file names and points to a '
        'different reverse-ordered path ending in its own decimal index. '
        'Zero of 512 record permutations matched. This includes entries '
        'that the selector omits.'),
    EIGHT_JUMP: (
        'Rebuild the scene behind the assembler fragment from a linked '
        'draft. Follow eight jumps, a three-address switch and both stores '
        'to its local data. The linked build adds two menus with identical '
        'normalized bodies. Remove these, insert the source prefix, move '
        'every pointer and reconcile all instruction boundaries. Compare '
        'all rebuilt bytes except for the seven nonzero alignment gaps '
        'in the second image. No rotation by one to 512 bytes before '
        'initialization passed with all entry jumps fixed.'),
    ASM_PREFIX: (
        'A sector starts with assembler directives cut at a power of '
        'two immediately before eight distinct in-bounds jump addresses. '
        'Check the data section, two numbered includes, one export, '
        'three imports, the matching label and the low and high byte '
        'expressions for its flag. The source ends at a partial directive. '
        'Zero of 512 operand-letter shuffles passed.'),
    JUMP_ROOM: (
        'Trace six word-targeted jumps in linked and relative images. '
        'One more flag clear moves the destination of a store, the '
        'following word and the later entries. Check every branch, the '
        'zero word and alignment. Require identical normalized programs '
        'on both sides of the initializer, including an extra entry '
        'before it. The final two-way menus end at self-addressed calls '
        'in one version and a table reference to the next byte in the '
        'other. Zero of 1,024 rotations after the header fit.'),
    FLAG_SCENES: (
        'Align the end of the paired menus to the next word. Match '
        'the following selector to a second build whose relative case '
        'address gives an independent sector origin. Decode the adjacent '
        'programs with no overlapping operands and at least twelve inline '
        'menus in each. Replace addresses with displacements and compare '
        'the four opening entries, a block bounded by two flag targets, '
        'the final two entries and the position and context of the one '
        'nonstandard glyph. Omit two bytes between entries in the second '
        'build. None of 512 shifts after its initial marker matched.'),
    DRAFT_MENUS: (
        'The first call in a Town draft targets an array of eight '
        'six-byte self-addressed placeholders. Derive the second entry '
        'from the first menu and follow both three-way choices, including '
        'the second loop. All branches must land on instructions, all '
        'stubs must be called and the combined graph must be contiguous. '
        'Zero of 512 shuffles preserving the first call and pool fit.'),
    SCENARIO_DRAFT: (
        'A linked Town draft starts with eight self-addressed call and '
        'return pairs. Decode the opening and five continuations together, '
        'using the older two-byte marker checked in the relinked pairs. '
        'Follow consecutive flag tests into numbered records that supply '
        'the continuation addresses. Each continuation sets the matching '
        'flag, calls its own placeholder and parks. The graph and tables '
        'must cover every byte from the opening stub to the last park. '
        'No rotation by one to 512 bytes of the five bodies validated. '
        'These stubs and the extra register in the records are evidence '
        'of draft layout only.'),
    ABILITY_END: (
        'Resolve 19 labels and their separator from the compiled '
        'addresses in `src/dungeon/fusion/build_actor_talent_name_list.c:17-145`. '
        'Validate the direct double-byte form read by '
        '`src/dungeon/item/message/expand_text_control_codes.c:14-48`. '
        'Every terminator rounds up to the next label. The final one '
        'aligns to the start of the following compiled text. Count that '
        'last terminator and its zero alignment.'),
    SEQUENCE_END: (
        'Two directory offsets relative to byte 16 resolve to verified '
        'sequences. Check the event grammar including variable-length '
        'deltas, repeated status and channel programs. All 3,513 note '
        'starts have matched stops. The first end marker reaches the '
        'second sequence exactly. Rebuild the zero bytes needed to '
        'round the second end up to a word. With headers held fixed, '
        'none of 1,024 rotations of the event bytes parsed.'),
    LINKED_DISPATCH: (
        'Find seven equal compiled text extents spaced twelve sectors '
        'apart and require each initial pointer to name its first '
        'function. After the code, take arrays with at least ten distinct '
        'local destinations, keeping interior nulls. Require six complete '
        'verified assets and reproduce every word in the seventh by '
        'relocation. All nonzero entries must match registered functions '
        'in all seven images. No resource selection is inferred.'),
    SINGLE_PAGE: (
        'Ten consecutive Dungeon records each have a count of one '
        'and a single 16-byte relative offset. Follow the offset and '
        'require the 672-, 5,760- or 8,192-byte image to recompress '
        'exactly under one of the two encoders. Rounding each end up '
        'to a sector reaches the next record. Require at least four '
        'records and a zero eight-byte prefix in all but at most one. '
        'Leave the exceptional prefix unclaimed. No shifted page '
        'reproduced in 5,120 trials.'),
    EMPTY_FLOOR: (
        'Step back one sector from the 39 checked floor reads. The two '
        '32-byte tables and track byte follow '
        '`src/dungeon/level/generate.c:1174-1185`. All sixteen species '
        'are zero with level one. A zero species stops the spawn in '
        '`src/dungeon/item/spawn_floor_monster_from_table.c:83-99`. '
        'Reproduce the other 33 bytes from floor one, check the shared '
        'species pool on floors one through five and require generated '
        'fill immediately afterward. None of 512 shuffles of the first '
        'table preserved all slot pairs. This does not claim selection '
        'of floor zero.'),
    CARD_ENTRY: (
        'Rebuild the first word of the developer card image from its '
        'link address and compiled placements. Three consecutive adapters '
        'call the same initializer and screen constructor, differing '
        'only in the argument in the second call’s delay slot. Check '
        'selectors one, two and zero in that order and all three '
        'symbols. The first word exactly equals the relocated address '
        'of the first adapter. This does not establish a caller.'),
    CARD_PACKET: (
        'Under `src/frontend/card/` check the three word loads for each '
        'record in `card_background_init_prims.c:11-18`, '
        '`card_background_init_overlay_prims.c:10-18` and '
        '`card_background_init_selected_prims.c:14-22`. The triples '
        'are consecutive. Each has a zero middle word and a 24-bit '
        'third word. The last two triples agree exactly. Check all '
        'four tag bytes indexed by '
        '`card_background_build_border_packets.c:15-27`.'),
    CARD_ORDER: (
        'Seven compiled wrappers set the same call target, a linked '
        'panel list and a different immediate argument for each panel '
        'size. Check the common instructions and resolve the list and '
        'limit in each wrapper. Each list is a permutation starting at '
        'zero or one. Its final entry is its maximum and equals that '
        'argument. No common shift of one to 512 bytes preserves all '
        'seven relationships. Exclude the bytes between each list and '
        'the following word boundary. The external callee is not required '
        'for this structure check.'),
    CARD_LABELS: (
        'Check the four command labels, two slot titles and selected '
        'and optional labels read under `src/frontend/card/` by '
        '`card_dev_bind_row_labels.c:13-19`, '
        '`card_dev_layout_title_entries.c:13-15`, '
        '`card_dev_layout_selected_slot_entries.c:23-24` and '
        '`card_dev_layout_dungeon_save_badge.c:17-18`. For '
        '`card_build_selected_slot_details.c:44-64,83-88,108-115` and '
        '`build_memory_task_text.c:25-40`, check the 42-, three- and '
        'five-byte copies, glyph boundaries, controls and numeric fields. '
        'Only the first of the two prefix pointers is used there. The '
        'second fills the interval up to the icon table and addresses '
        'the adjacent string with the same final glyph. Exclude that unused string. '
        'The empty title and space separator are fixed. Count the remaining strings '
        'as opaque reads, including the fixed-length copies. None of 512 '
        'shuffles of the detail and prefix group parsed.'),
    CARD_LAYOUT: (
        'The compiled functions in `src/frontend/card/` address all '
        'four layout fields. See `message/card_dev_build_message_window_packets.c:33-48,58-78`, '
        '`message/card_dev_position_dialog_text.c:15-33`, '
        '`card_dev_update_message_choice_highlight.c:12-17` and `init_menu_object.c:15-19`. '
        'The two table lengths agree on 20 rows. Check ordered command '
        'IDs, the copied quad template and all 80 text pointers. The '
        'longest line exactly fills each width. Unused entries point '
        'to empty text. The last active lines of the three choice '
        'dialogs have the same two words under '
        '`find_text_word_bounds.c:18-48`. None of 512 permutations '
        'of the pointers fit all the layouts. The strings, variable row heights, '
        'initial choices and copied quad dimensions are opaque reads.'),
    CARD_FILES: (
        'Under `src/frontend/card/`, `card_dev_build_slot_path.c:11-17` '
        'and `service/count_dev_card_entries_matching_search_path.c:16-22` '
        'select the same two device paths. Check the wildcard, prefix and '
        'five numbered suffixes plus temporary slot 5 '
        '(`card_dev_write_save_via_temporary_path.c:12-17`). Match format '
        'arguments in `service/card_dev_run_selected_operation.c:19-32`, '
        '`card_dev_print_status.c:10-13` and '
        '`card_dev_store_save_xor_checksum.c:21-24`. Require zero '
        'alignment up to the next independently addressed string. Only the wildcard '
        'and numbered suffixes have exact string values. Device paths, the prefix, '
        'the counter label, the temporary suffix and diagnostic formats are opaque reads.'),
    COLOUR_RAMP: (
        'At 32-byte boundaries require a transparent entry and fifteen '
        'distinct RGB555 shades. Each channel must descend from at least '
        '24 to at most four, in steps of at most six. Require a peak of '
        '31 and channels within five of each other at each index. Five '
        'rows qualify, including three in an independently read sprite '
        'resource. None of 2,560 shuffles passed with transparency, '
        'brightest and darkest entries held fixed.'),
    CARD_CURSOR: (
        '`src/frontend/card/card_dev_refresh_slot_pair_display.c:21-42` '
        'loads two row mappings, brightness values and frame pointers. '
        'Check both permutations, the two levels and the stationary and '
        'animated lists. Each closes at its own start by the tag rules in '
        '`src/engine/graphics/advance_timed_tagged_stream.c:20-42`. The '
        'eight moving frames follow two identical timing cycles and point '
        'to consecutive centered parts sharing one palette and disjoint '
        'texture rectangles. The stationary cursor uses the first part. '
        'Both slots start selected but disabled '
        '(`src/frontend/card/menu/card_dev_init_slot_pair.c:10-13`, '
        '`src/frontend/card/card_dev_set_paired_choice_animations.c:14-28`). '
        'None of 512 shuffles of the eight rows kept that order.'),
    CARD_HEADER: (
        '`src/frontend/card/save/init_save_header_buffer.c:11-21` copies '
        '512 bytes and then replaces the title with 39 bytes. Resolve both '
        'addresses from the compiled copies and check them against their '
        'linked symbols. Check the three-block header, title lengths, '
        'terminators, reserved bytes and palette. The glyphs in the header and '
        'replacement title are opaque reads. Each of the three frames '
        'is a solid square in the corresponding primary colour. Exclude '
        'the byte after the title terminator.'),
    IMAGE_PADDING: (
        'Rebuild the zero to three bytes needed to round a compressed '
        'page to the next four-byte boundary. Decode the named page to '
        'its declared size and require the next source to start exactly '
        'at that boundary. Any intervening unlisted page must expand to '
        '8,192 or 16,384 bytes and recompress exactly. Also check internal '
        'boundaries in the verified palette pack and in a pair repeated '
        'before a third reproducible page. Exclude the end of the final '
        'page. This proves the alignment without assuming a read of the '
        'padding by the decoder.'),
    EFFECT_PARTS: (
        'Seven spell images have a sprite block between the compiled body '
        'containing the entry and the regenerated fill. Resolve address '
        'operands from that text. Check the flags, textured rectangles and '
        'palette slots of each 12-byte part. Two blocks have local animation '
        'loops over eight parts, and a third reverses a complete 16-frame '
        'resident sequence with its own terminal link. Two images install '
        'a single part at sprite offset 8, one with a separate byte load. '
        'Two more have five parts and a zero counter with both halfword '
        'loads and stores. Exclude parts without a source reference in those blocks. '
        'Shuffling each block 512 times gave 0 matches '
        'in 3,584 trials. These are linked structures. Spell selection '
        'remains a separate question.'),
    SAME_OFFSET_COPY: (
        'Some sectors in Town and Dungeon share a suffix or an interior '
        'range after unrelated data at their starts. Compare the same '
        'physical offsets across files and require at least 64 consecutive '
        'equal bytes in one sector, including a 32-byte window with at '
        'least twelve distinct values. Require independent coverage by C '
        'or checked ranges for every source byte before copies. Count only '
        'the gaps remaining after other checks.'),
    TREE_PAGE: (
        'One Dungeon page uses a different LZ format. A sector-relative '
        'offset of 16 follows a count of one. Decode 8,192 bytes from '
        'eight flags per group, literals, short references of two to five '
        'bytes or long references of three to 34 bytes. Require the flagged '
        'end marker. Re-encode from the output alone using a 1,024-byte '
        'ring with 34 bytes of lookahead. A binary search tree selects the '
        'nearest equal-length match on its search path. Even the final '
        'reference, chosen using the old ring contents before shortening, '
        'must reproduce. All 2,165 input bytes agree. Rotating the stream '
        'by 1 to 512 bytes yielded no complete pages. There is no independent '
        'digest of the decoded page. The round trip is structural evidence only.'),
    ALT_FACTORY: (
        'The seven banks after the normal slots for resource 55 repeat '
        'their factory headers and compiled text boundaries with a common '
        '4,096-byte shift in link address. The data from the end of that '
        'text to the script terminator agrees after relocating all 45 local '
        'addresses, including 15 data targets. Exactly two aligned external '
        'addresses change identically across the seven pairs. One intervening '
        'byte varies and stays open. Ten identical zeros then precede the '
        'independently regenerated fill. Rotating the data before the gap by '
        '1 to 512 bytes gave 0 matches in 3,584 trials. Resource 56 selects '
        'a separate fixed transfer. No normal load is inferred for these copies.'),
    SIBLING_BANK: (
        'The normal path in `src/dungeon/monster/load_monster_code_module.c:42-76` '
        'selects twelve sectors from the resource and cache slot and reads '
        'the first word as a factory pointer. Exclude both fixed-read cases. '
        'Require three previously authenticated slots, then check all seven '
        'disc windows. Each first pointer must reach the start of compiled '
        'text or a registered function inside it. All seven must agree on '
        'the text boundaries, the first 64 bytes at the factory entry and '
        'all 21 initial words after relocation. Every nonzero word points '
        'to an aligned instruction in that text, with at least ten distinct '
        'targets. Only transfer bounds are claimed for the remaining bytes.'),
    SEPIA_PAGE: (
        'Two consecutive equal-sized pages each start with 256 colors. '
        'A transparent index precedes 127 colors with bit 15 set, red at '
        'least green and green at least blue. Brightness decreases or stays '
        'constant at stride four. The unused half exactly reproduces an '
        'eight by sixteen red and green grid. Only the transparent entry and generated '
        'grid count. The warm colors have structural evidence only. Each following stream '
        'recompresses exactly and yields 16,384 indices covering at least '
        '127 of the 128 active slots, none in the grid. The rest of its '
        'last sector is zero. Shuffling the 127 colors with the grid and '
        'transparent index fixed gave 0 matches in 1,024 trials.'),
    SECTOR_COPY: (
        'Compare complete aligned 2,048-byte sectors with at least twelve '
        'distinct byte values. Every source byte must have C or independent '
        'checked ownership before the copy step. Same-file sources must '
        'precede the target. This proves equality across adjacent ownership '
        'boundaries, including the short gaps between existing copy records. '
        'The check makes no claim about which copy the game selects.'),
    PACKED_GRAPHICS: (
        'A sector begins with four rotations of a 15-color strip. After 13 '
        'palettes of 256 colors, eleven aligned streams reproduce exactly by '
        'recompression. Each corresponding page in three checked image lists '
        'agrees in dimensions and at least two thirds of decoded bytes. In '
        'every 128 by 128 page each 16 by 16 tile uses one palette half. '
        'Seven palettes reproduce exactly. The rest require uniform high bits '
        'and agreement by 16-color strips, including the rotating colors, '
        'ramp endpoints and empty upper halves. Both versions of the replaced '
        'half-palette have 128 distinct colors with decreasing brightness at '
        'stride eight. Shuffling each palette 512 times, preserving empty upper '
        'halves, gave 0 matches in 6,656 trials. Count only whole colors equal to the '
        'corresponding upload entry. The ordering and strip checks cannot recover edited colors.'),
    DRAFT_DISPATCH: (
        'In two zero-based drafts each indexed jump table gives the same '
        'sector-aligned image base as its neighbors. Require the matching '
        'store to the selector word, a zero initial value and matching variable '
        'numbers on both loads and the jump. Both six- and seven-byte load '
        'forms occur here. The shorter layout is structural only and cannot '
        'be assumed to work with the seven-byte opcode in '
        '`src/engine/script/opcode_54_load_indexed_word.c:7-26`. Require '
        'at least four complete tables, three distinct selector words, 12 '
        'different destinations and 80% complete tables per image. Discard '
        'each table with a malformed target. Recheck the remaining handlers '
        'together for conflicting instructions or data. Shifting every '
        'target by 1 to 512 bytes gave 0 matches in 1,024 trials.'),
    MOVED_DRAFT: (
        'Some sections of the Town drafts moved within the zero-based versions. '
        'Index the difference between each pointer location and its target modulo '
        'the sector size. Require a single displacement of both coordinates for '
        'at least 12 links to eight distinct targets over 256 or more bytes. '
        'Every internal reference must agree and at least 97% of the section '
        'must reproduce after relocation and marker conversion. Omit external '
        'pointers, edits and ambiguous placements. One section crosses the '
        'descriptor boundary. Four consecutive corresponding links into the '
        'following sector and matching links there locate the continuation. This does '
        'not extend a read. Rotating one member by up to 512 bytes gave '
        '0 matches in 4,568 trials over nine sections.'),
    INDEXED_DRAFT: (
        'Within two identical sector-aligned drafts, a table load by variable '
        'is followed by a jump through the same variable '
        '(`src/engine/script/vm/script_load_table_word_by_variable.c:6-41`, '
        '`src/engine/script/vm/script_jump_to_variable.c:4-9`). Two tables '
        'independently give the case count and each target returns its argument '
        'through variable 15. Two others select aligned message handlers in '
        'ascending order with a common block index per table, then optional '
        'parked cases. Validate all targets jointly with both opening jumps. '
        'Allow at most one nonstandard double-byte position occurring at least '
        'three times. Check disjoint code, tables and referenced word storage. '
        'The third opening jump is excluded because its target would overlap '
        'an indexed load. Shifting the body by 1 to 512 bytes with all four '
        'tables fixed gave 0 matches.'),
    POLYGON_DEBUG: (
        'A sequence of debug declarations describes TMD polygon types. Infer the '
        'color bytes, normals, vertex indices and alignment from the shading '
        'mode and vertex count in each typedef. Reconstruct every member name, '
        'type and offset, plus the header, end record and typedef with the same '
        'computed size and tag. Require at least three consecutive complete types '
        'and compare partial neighbors only where their bytes reproduce. The '
        'leading suffix must include eight members and both closing records. '
        'The final prefix must reach a sector boundary and agree with the '
        'four-vertex form of an earlier triangle. Shuffling the member records '
        'inside each complete declaration preserved 0 of 512 series.'),
    EXIT_HOME: (
        'The Dungeon exit selects the secondary home map by rank '
        '(`src/engine/object/dispatch_town_transition.c:45-55` and '
        '`src/engine/scene/change_map_by_home_rank_secondary.c:11-12`). '
        'The three map records share the checked transition scene. '
        '`src/town/menu/window.c:418-445` copies the one-based map index '
        'and invokes its initializer. `src/town/scene/player_home/process_history_and_copy_entry_value.c:11-15` '
        'uses that index to select an object-set table. Check three distinct, '
        'terminated tables with matching keys and require the same cache '
        'extent through each nonempty spawn list and the masked-key installer.'),
    ROOM_SCRIPT: (
        'Three checked rooms link choices to eight-byte position records. The lookup in '
        '`src/town/scene/library_of_scenes/main.c:16-36` returns an index. Use '
        'the corresponding result field as a candidate cache address. Parse '
        'both sides of branches, subroutine '
        'calls and inline choice tables (`include/engine/script.h:16-108`, '
        '`src/engine/script/vm/interpret_script_opcodes.c:121-172` and '
        '`src/engine/message/render_message_glyphs.c:18-40`). '
        'Require at least two distinct direct destinations, a choice table, no '
        'overlapping instructions and complete coverage from entry to native call. '
        'Opcode 0x4C reads the function address '
        '(`src/engine/script/vm/script_call_native.c`, `script_call_native`). Each '
        'linked wrapper calls service 0x218 with a local map record '
        '(`src/town/scene/common/service/change_map_to_town_scene.c:6`). Check its area, '
        'descriptor, load window and any supported child cache as for the home '
        'doors. Replay only the descriptor reads and installed bytes. Event reachability '
        'depends on the selector and game state. Keeping the cache ID fixed '
        'and rotating the rest of each payload gave 0 matches over all 58,537 '
        'nonzero shifts of the three payloads.'),
    HUT_SCENE: (
        'From the verified room 1 image, both direct home object sets have a variant-1 '
        'door (`src/town/menu/window.c:357-373,613-645`). '
        '`src/town/map/door/entry_and_transitions.c:256-275` indexes the destination table using the '
        'capacity-building ID in slot 33 (`src/town/scene/monster_hut/get_monster_hut_size_index.c:7-31`). '
        'The five IDs match the possible upgrades. All five maps name the same sector '
        'transfer to the scene base, via `src/engine/object/change_map.c:50-68`, '
        '`src/engine/resource/optional_map_resource.c:10-14,17-24`. '
        'The five hut tables selected by `src/town/scene/monster_hut/select_scene_data_table_by_entry_index.c:11-26` '
        'also agree on a short cache record. Check its sector count against the '
        'installed length and count just that length, following the same masked-key '
        'installer as for the other object sets (`src/town/menu/window.c:440-445` and '
        '`src/dungeon/system/resource.c:205-219`).'),
    OBJECT_CACHE: (
        'Starting from the checked Town Square and door modules, the census follows each '
        'supported initializer to the object-set table and cache buffer '
        '(`src/town/scene/library_of_scenes/init_object_set_runtime_pointers.c:18-25`). It checks the '
        'linked instruction patterns and the agreement of separately bound pointers. In '
        'the 28-byte table it follows choices to a nonempty spawn list ending in flag 0x80 '
        '(`src/town/scene/library_of_scenes/build_object_set_and_select_lists.c`, '
        '`src/town/scene/library_of_scenes/populate_and_dispatch_entry_records.c`). '
        '`src/town/scene/library_of_scenes/find_masked_record_and_initialize.c` installs the byte '
        'count from the end pointer and buffer origin. The sector address comes from the '
        'second descriptor word. The first payload word must match the descriptor ordinal '
        'starting at eight. The check follows the cache allocation '
        '(`src/dungeon/system/resource.c:105-148`) up to the installed '
        'byte count, excluding extra bytes transferred by `src/engine/cd/cd_read_requests.c:19-25`. '
        'Reject choices blocked by flag 1 (`src/town/player/state/get_script_flag_mask.c`). '
        'Which other choice is active depends on game state.'),
    STATUS_PORTRAITS: (
        'The decoded menu selects a player status code or a species for each status slot. '
        '`src/engine/menu/monster_status_portrait_cache.c:11-41,65-90` supplies the two sector '
        'formulas and queues the transfer. The census follows the player mapping '
        '(`src/engine/menu/display_icons.c:45-61`) and four texture pointers from the reproduced menu. '
        'Each slot uploads 32 by 32 four-bit pixels. Nonzero slots can also upload one of three '
        '16-color palettes at byte 512 (`src/town/shop/stat_display.c:256-289`, '
        '`src/engine/menu/display_icons.c:18-30,33-42`). Each palette must start with a zero entry and contain color data. '
        'The species records fill the consecutive sectors up to the next checked image list. '
        'The check covers the possible upload sources only and leaves individual selections open.'),
}
RECORD_BEGIN = '<!-- physical-census:begin -->'
RECORD_END = '<!-- physical-census:end -->'


def coverage_markdown(report, text):
    """Refresh the checked record descriptions and byte counts, retaining the surrounding guide."""
    if text.count(RECORD_BEGIN) != 1 or text.count(RECORD_END) != 1 or text.index(RECORD_BEGIN) > text.index(RECORD_END):
        raise ValueError(f'{COVERAGE_DOC} needs one marked census section')
    lines = ['## Record and payload checks', '',
             'The census preserves earlier ownership, including complete copy records. '
             'Checked counts include only bytes assigned to a class. Structural only means '
             'the layout passes a test but lacks independent support for ownership. '
             'These observations are disjoint subsets of unclassed bytes. The per-container '
             '`structural_only` counts in `--json` describe the same subsets. '
             'A verified read establishes its bounds and matches the bytes from the disc. '
             'It does not establish that a particular selection occurs during play.', '']
    observed = sum(sum(c.get('structural_only', {}).values()) for c in report.values())
    lines.extend([f'Of the {totals(report)[-1]:,} unclassed bytes, {observed:,} have structural evidence only.', ''])
    lines.extend(['**Checked reads with opaque contents.** The reads below account for '
                  f'**{opaque_read_bytes(report):,} bytes** within the checked total, after subtracting all '
                  'earlier owners. The reader bounds the transfer. Only the container hash and the '
                  'byte comparison with the ISO guarantee detection of a single-byte change anywhere '
                  'in an opaque read. Format and layout checks can reject some changes while accepting '
                  'others. The `opaque_reads` counts in `--json` cover these records. Other transfer '
                  'classes can also contain opaque data.', '',
                  'For aligned card strings the read ends at the first terminator, inclusive. A partially '
                  'constrained string counts as opaque in full. Alignment after the terminator '
                  'provides structural evidence only.', ''])
    for name, item in sorted(report.items()):
        counts = item.get('opaque_reads', {})
        entries = [f'`{label}` ({count:,})' for label, count in counts.items() if count]
        if entries:
            lines.extend([f'**{name.title()}** includes ' + ', '.join(entries) + '.', ''])
    lines.extend(['**Paired copies.** The paired home, script and scene checks locate corresponding '
                  'regions in separate images. A match alone leaves both unclassed. Only the later '
                  'site can gain copy credit, within identical 32-byte windows containing at least '
                  '12 distinct values. Every source byte must already have C or checked ownership '
                  'before copies, or a direct optional script read. Rebased addresses, changed '
                  'markers and inserted fields can establish correspondence without proving the '
                  'original bytes. No pair supplies evidence for another pair.', ''])
    for label, description in RECORD_CHECKS.items():
        count = sum(c['classes'].get(label, 0) for c in report.values())
        opaque = sum(c.get('opaque_reads', {}).get(label, 0) for c in report.values())
        observed = sum(c.get('structural_only', {}).get(label, 0) for c in report.values())
        amounts = f'{count:,} bytes checked'
        if 0 < opaque < count:
            amounts += f' including {opaque:,} opaque'
        if observed or label in STRUCTURE_ONLY:
            amounts += f', {observed:,} structural only'
        lines.extend([f'**`{label}` ({amounts}).** {description}', ''])
    first = sum(c.get('unclassed_first_instance_bytes', 0) for c in report.values())
    lines.append(f'After all checks, {first:,} first-instance bytes of repeated blocks remain unclassed.')
    body = '\n'.join(textwrap.fill(line, width=88, break_long_words=False, break_on_hyphens=False) for line in lines)
    return text.split(RECORD_BEGIN)[0] + RECORD_BEGIN + '\n' + body + '\n' + RECORD_END + text.split(RECORD_END)[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--disc-root', type=Path, help='root of the extracted disc paths (defaults to --root)')
    parser.add_argument('--slus-map', type=Path, required=True)
    parser.add_argument('--slus-image', type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--json', action='store_true', help='include import and unclassified totals by reason')
    mode.add_argument('--check', action='store_true', help='check the committed class totals')
    mode.add_argument('--write-fill', action='store_true',
                      help=f'derive {FILL_MANIFEST} from the unclassed bytes and write it (run before --write-copies)')
    mode.add_argument('--write-docs', action='store_true',
                      help='regenerate the summary, coverage guide counts and README census row')
    mode.add_argument('--write-readme', action='store_true', help=f'regenerate the census row of {README}')
    mode.add_argument('--write-streams', action='store_true',
                      help=f'derive {STREAM_MANIFEST} from the unclassed bytes after fill and write it '
                           '(run after --write-fill, before --write-copies)')
    mode.add_argument('--write-copies', action='store_true',
                      help=f'derive {COPY_MANIFEST} from the classes before copies and write it')
    args = parser.parse_args()
    try:
        if args.write_fill:
            streams = census(args.root.resolve(), args.slus_map, args.slus_image, args.disc_root, derive='fill')
            (args.root / FILL_MANIFEST).write_text(dump_fill(streams))
            runs = [run for stream in streams for run in stream['runs']]
            print(f'{len(streams)} fill streams, {len(runs)} runs, {sum(size for _, size in runs):,} bytes')
            return
        if args.write_streams:
            records = census(args.root.resolve(), args.slus_map, args.slus_image, args.disc_root, derive='streams')
            (args.root / STREAM_MANIFEST).write_text(dump_copies(records))
            print(f'{len(records)} compressed streams, {sum(r["size"] for r in records):,} bytes')
            return
        if args.write_copies:
            records = census(args.root.resolve(), args.slus_map, args.slus_image, args.disc_root, derive='copies')
            (args.root / COPY_MANIFEST).write_text(dump_copies(records))
            print(f'{len(records)} copy records, {sum(r["size"] for r in records):,} bytes')
            return
        owners = {}
        report = census(args.root.resolve(), args.slus_map, args.slus_image, args.disc_root, control=args.check, owners=owners)
        if args.write_docs or args.check:
            rest = code_without_c.check(args.root.resolve(), owners)
        if args.write_docs:
            guide = args.root / COVERAGE_DOC
            readme = args.root / README
            guide_text = coverage_markdown(report, guide.read_text())
            readme_text = write_readme(report, readme.read_text())
            (args.root / SUMMARY).write_text(table(report))
            guide.write_text(guide_text)
            readme.write_text(readme_text)
            print(headline(report))
            return
        if args.write_readme:
            path = args.root / README
            path.write_text(write_readme(report, path.read_text()))
            print(readme_row(report))
            return
        if args.check:
            check_summary(report, args.root / SUMMARY)
            check_readme(report, (args.root / README).read_text())
            guide = (args.root / COVERAGE_DOC).read_text()
            if guide != coverage_markdown(report, guide):
                raise ValueError(f'{COVERAGE_DOC} census section differs (use --write-docs)')
            print(headline(report))
            for key, note in SCAN_NOTES:
                print(f'NOTE\t{key}\t{note}')
            repeated = sum(container['unclassed_bytes_in_verified_copies'] for container in report.values())
            print(f'NOTE\tverified_copies\t{repeated:,} unclassed physical bytes lie in verified copy ranges.')
            first = sum(container.get('unclassed_first_instance_bytes', 0) for container in report.values())
            print(f'NOTE\tfirst_instances\t{first:,} unclassed physical bytes are first instances of repeated blocks.')
            print(stream_floor_note(report))
            print('NOTE\tcode_without_c\t' + '; '.join(f'{name}: {len(rows)} routines, {sum(n for _, n in rows):,} bytes' for name, rows in sorted(rest.items())) + f' ({code_without_c.KNOWN})')
            print(name_record_id_control_note(report))
            return
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.exit(1, f'physical census: {error}\n')
    print(json.dumps(report, indent=2) if args.json else table(report), end='\n' if args.json else '')


if __name__ == '__main__':
    main()
