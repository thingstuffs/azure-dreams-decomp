#!/usr/bin/env python3
"""Count disjoint physical byte ownership from the ledgers and matching disc files.

A short map entry's digest authenticates its sixteen-byte extraction window.
A boundary change inside that window can pass the digest check. The summary
comparison catches changes to the resulting class totals.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / "tools")]
from tools import coverage as C
from tools import decoded_images, diagnostic_code, scene_read_spans, sprite_read_spans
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
           scene_read_spans.TRANSITION)
# These classes are checked by the census itself against the disc and, where
# applicable, the matching linker map, loader witness or import declaration.
CHECKED_CLASSES = ({'linked_asset', 'verified_asset', 'verified_zero_padding', SLUS_TRAILER,
                    'monster_bank_transfer', 'imported_retail_text', diagnostic_code.CLASS,
                    sprite_read_spans.CLASS, sprite_read_spans.TOWN_CLASS, UNTYPED_HOLE,
                    COMPRESSED_CODE, OLDER_MENU}
                   | scene_read_spans.CATEGORIES)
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


def census(root, slus_map, slus_image, disc_root=None):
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
    result = {}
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
        classes[COMPRESSED_CODE] = compressed[container]
        classes[UNTYPED_HOLE] = untyped_hole_spans(container, holes.get(container, []), map_entries, retail)
        owned, unknown = partition(len(retail), classes)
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
            imported_by_class={label: n for label, spans in owned.items()
                               if (n := C.size(C.intersection(spans, imports)))},
            unclassed_by_reason=dict(sorted(unknown_reasons.items())),
        )
    return result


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


def headline(report):
    total = defaultdict(int)
    for container in report.values():
        for label, count in container['classes'].items():
            total[label] += count
    compiled = total['c_text'] + total['c_data']
    checked = sum(total[label] for label in CHECKED_CLASSES)
    unclassed = total['unclassed']
    declared = sum(total.values()) - compiled - checked - unclassed
    return (f'{compiled:,} bytes with C, {checked:,} bytes with a checked class, '
            f'{declared:,} bytes with a declared class, {unclassed:,} bytes unclassed')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=ROOT)
    parser.add_argument('--disc-root', type=Path, help='root of the extracted disc paths (defaults to --root)')
    parser.add_argument('--slus-map', type=Path, required=True)
    parser.add_argument('--slus-image', type=Path, required=True)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--json', action='store_true', help='include import and unclassified totals by reason')
    mode.add_argument('--check', action='store_true', help='check the committed class totals')
    args = parser.parse_args()
    try:
        report = census(args.root.resolve(), args.slus_map, args.slus_image, args.disc_root)
        if args.check:
            check_summary(report, args.root / SUMMARY)
            print(headline(report))
            for key, note in SCAN_NOTES:
                print(f'NOTE\t{key}\t{note}')
            repeated = sum(container['unclassed_bytes_in_verified_copies'] for container in report.values())
            print(f'NOTE\tverified_copies\t{repeated:,} unclassed physical bytes lie in verified copy ranges.')
            return
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.exit(1, f'physical census: {error}\n')
    print(json.dumps(report, indent=2) if args.json else table(report), end='\n' if args.json else '')


if __name__ == '__main__':
    main()
