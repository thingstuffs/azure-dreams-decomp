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
import hashlib
import json
from pathlib import Path
import random
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / "tools")]
from tools import coverage as C
from tools import decoded_images, diagnostic_code, scene_read_spans, sprite_read_spans
from tools.build import name_inputs
from tools.build.retail_spans import hash_extent
from tools.byte_map import RETAIL, load_maps
from tools.decoded.lz import decode
from tools.retail_text_imports import check as check_text_imports
from tools.monster_bank_loads import intervals as monster_bank_intervals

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
DEVKIT_SCENE_FIELDS = 'devkit_scene_fields'
DEVKIT_SCENE_ROW_SIZE = 20
DEVKIT_SCENE_ROW_END = 0x80
DEVKIT_SCENE_READERS = {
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
           *COPY_CLASSES, DEVKIT_SCENE_FIELDS, NAME_RECORD_ID)
# These classes are checked by the census itself against the disc and, where
# applicable, the matching linker map, loader witness or import declaration.
CHECKED_CLASSES = ({'linked_asset', 'verified_asset', 'verified_zero_padding', SLUS_TRAILER,
                    'monster_bank_transfer', 'imported_retail_text', diagnostic_code.CLASS,
                    sprite_read_spans.CLASS, sprite_read_spans.TOWN_CLASS, UNTYPED_HOLE,
                    COMPRESSED_CODE, OLDER_MENU, ZERO_FILL, GENERATED_FILL, IMAGE_LIST, COMPRESSED_STREAM, IMAGE_SOURCE,
                    scene_read_spans.DISPATCH_FILE_LIST, IMAGE_RELOCATION_OFFSETS, DEVKIT_SCENE_FIELDS,
                    *COPY_CLASSES, NAME_RECORD_ID}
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
     '(width times height halfwords, or 32 bytes per palette row). Command 6 sources are included when their '
     'upload flag permits VRAM access. The check establishes each source extent. '
     'Caller evidence for these sectors remains open.'),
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
        elif path.startswith('build/asm/psyq/'):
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

    Run over bytes with C it is the negative control of SCANNED_STREAM_MIN_SIZE: a parse there is not a stream.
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
    with x a palette slot. Command 6 disables caching and can also skip the upload.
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
        if command == 6 and width & 1:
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
            lists.append((sector, end, named, [span for span in sources if span]))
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
    if label in CHECKED_CLASSES and label not in COPY_CLASSES:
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


def census(root, slus_map, slus_image, disc_root=None, derive=None, control=False):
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
        else:
            text, data, alignment = C.overlay_c_ranges(rows, container, native)
            if C.intersection(classes[diagnostic_code.CLASS], text + data + alignment):
                raise ValueError(f'{container}: diagnostic code overlaps a compiled allocation')
            classes['c_text'], classes['c_data'] = text, data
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
                                map_entries=map_entries)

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
    result = {}
    for container, item in sorted(stage.items()):
        retail, classes, map_entries = item['retail'], item['classes'], item['map_entries']
        imports, placements = item['imports'], item['placements']
        classes.update(copies.get(container, {}))
        if container == 'town':
            classes[DEVKIT_SCENE_FIELDS] = checked_devkit_scene_fields(root, retail, rows)
        owned, unknown = partition(len(retail), classes)
        if container == 'town':
            id_fields = name_record_id_fields(retail, map_entries, unknown)
            owned[NAME_RECORD_ID] = name_record_id_spans(id_fields)
            unknown = C.subtract(unknown, owned[NAME_RECORD_ID])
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
        counts = {label: C.size(spans) for label, spans in owned.items()}
        counts['unclassed'] = C.size(unknown)
        c_bytes = owned['c_text'] + owned['c_data']
        result[container] = dict(
            file_bytes=len(retail), classes=counts,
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


def table(report):
    names = sorted(report)
    labels = ['file_bytes', *CLASSES, 'unclassed', 'c_placement_bytes']
    lines = ['class\t' + '\t'.join(names) + '\ttotal']
    for label in labels:
        values = [report[c].get(label, report[c]['classes'].get(label, 0)) for c in names]
        lines.append(label + '\t' + '\t'.join(map(str, (*values, sum(values)))))
    return '\n'.join(lines) + '\n'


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


def readme_row(report):
    """The census row of README.md's measurement table."""
    disc, compiled, checked, declared, unclassed = totals(report)
    return (f'| Disc census, {disc:,} bytes | **{compiled:,}** with C, **{checked:,}** in checked classes, '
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
        report = census(args.root.resolve(), args.slus_map, args.slus_image, args.disc_root, control=args.check)
        if args.write_readme:
            path = args.root / README
            path.write_text(write_readme(report, path.read_text()))
            print(readme_row(report))
            return
        if args.check:
            check_summary(report, args.root / SUMMARY)
            check_readme(report, (args.root / README).read_text())
            print(headline(report))
            for key, note in SCAN_NOTES:
                print(f'NOTE\t{key}\t{note}')
            repeated = sum(container['unclassed_bytes_in_verified_copies'] for container in report.values())
            print(f'NOTE\tverified_copies\t{repeated:,} unclassed physical bytes lie in verified copy ranges.')
            first = sum(container.get('unclassed_first_instance_bytes', 0) for container in report.values())
            print(f'NOTE\tfirst_instances\t{first:,} unclassed physical bytes are first instances of repeated blocks.')
            print(stream_floor_note(report))
            print(name_record_id_control_note(report))
            return
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.exit(1, f'physical census: {error}\n')
    print(json.dumps(report, indent=2) if args.json else table(report), end='\n' if args.json else '')


if __name__ == '__main__':
    main()
