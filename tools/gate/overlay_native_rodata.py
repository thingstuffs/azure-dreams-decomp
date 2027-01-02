"""Native entry/switch heads and replayable GNU-as tail-padding evidence.

This supports typed native objects, compiler-emitted tables and explicitly
imported text allocations in a native TU prefix.
"""
import hashlib
import importlib.util
import re
import struct


POINTER_KINDS = ('typed_function_pointer', 'typed_function_pointer_table')
IMPORTED_TEXT = 'imported_retail_text'


def pointer_targets(data):
    if data['kind'] == 'typed_function_pointer':
        return [data.get('target')]
    targets = data.get('targets')
    if not isinstance(targets, list) or len(targets) < 2:
        raise ValueError('native pointer table needs at least two targets')
    return targets


def digest(data):
    return hashlib.sha256(data).hexdigest()


def text_imports(m):
    """Pair each allocation with the start of its hash window.

    A short companion allocation is bound together with the immediately
    preceding text object so the digest covers at least sixteen disc bytes.
    """
    imports = []
    previous = None
    for d in m['owned_data']:
        if d['kind'] == IMPORTED_TEXT:
            if (set(d) != {'kind', 'section', 'symbol', 'source_symbol', 'foff', 'vma',
                          'size', 'sha256'}
                    or not all(isinstance(d[k], str) and re.fullmatch(r'[A-Za-z_]\w*', d[k])
                               for k in ('symbol', 'source_symbol'))
                    or not isinstance(d['sha256'], str)
                    or not re.fullmatch(r'[0-9a-f]{64}', d['sha256'])):
                raise ValueError('invalid native text import')
            start = d['foff']
            if d['size'] < 16:
                if (previous is None or previous['kind'] != IMPORTED_TEXT
                        or previous['size'] < 16 or previous['foff'] + previous['size'] != start):
                    raise ValueError('short native text needs an adjacent enclosing hash window')
                start = previous['foff']
            imports.append((d, start))
        previous = d
    for key in ('symbol', 'source_symbol'):
        if len({d[key] for d, _ in imports}) != len(imports):
            raise ValueError('duplicate native text symbol')
    return imports


def check_text_digest(d, blob):
    if digest(blob) != d['sha256']:
        raise ValueError(f"native text hash differs for {d['symbol']}")


def validate_text_declarations(m, source, root=None):
    if root is not None:
        source = '\n'.join([source, *((root / path).read_text() for path in m['headers'])])
    for d, _ in text_imports(m):
        symbol = re.escape(d['source_symbol'])
        declaration = rf'^\s*extern\s+const\s+u8\s+{symbol}\[\s*{d["size"]}\s*\]\s*;'
        if len(re.findall(declaration, source, re.M)) != 1:
            raise ValueError(f"missing or repeated native text extern for {d['source_symbol']}")


def read_text_imports(m, disc):
    imports = text_imports(m)
    if not imports:
        return {}
    payloads = {}
    with disc.open('rb') as stream:
        for d, start in imports:
            end = d['foff'] + d['size']
            stream.seek(start)
            blob = stream.read(end - start)
            if len(blob) != end - start:
                raise ValueError('truncated native text input')
            check_text_digest(d, blob)
            payloads[d['foff']] = (d['symbol'], blob[d['foff'] - start:])
    return payloads


def insert_text_imports(m, assembly, disc):
    """Fill the declared holes in the compiler stream for both assemblers."""
    payloads = read_text_imports(m, disc)
    if not payloads:
        return assembly
    for d, _ in text_imports(m):
        if d['source_symbol'] != d['symbol']:
            assembly = re.sub(r'\b' + re.escape(d['source_symbol']) + r'\b', d['symbol'], assembly)
    base = (m.get('data_members') or m['members'])[0]['foff']
    lines = []
    offset = 0
    owner = rodata = False
    for raw in assembly.splitlines(keepends=True):
        fields = raw.partition('#')[0].split()
        directive = fields[0] if fields else ''
        while rodata and not owner and base + offset in payloads:
            symbol, blob = payloads.pop(base + offset)
            lines.extend([f'\t.globl {symbol}\n', f'{symbol}:\n'])
            lines.extend(f'\t.byte {byte}\n' for byte in blob)
            offset += len(blob)
        if directive in ('.ent', '.end'):
            owner = directive == '.ent'
        elif directive in ('.rdata', '.rodata', '.text', '.data', '.bss', '.sdata', '.section'):
            rodata = directive in ('.rdata', '.rodata')
        elif rodata and directive == '.align':
            alignment = 1 << int(fields[1])
            offset += -offset % alignment
        elif rodata and directive in ('.word', '.half', '.byte', '.space'):
            offset += int(fields[1]) if directive == '.space' else {
                '.word': 4, '.half': 2, '.byte': 1}[directive]
        lines.append(raw)
    if payloads:
        raise ValueError('native text import does not meet a compiler prefix boundary')
    return ''.join(lines)


def validate_layout(m):
    ds = m['owned_data']
    first = (m.get('data_members') or m['members'])[0]
    cursor = first['foff']
    vma = first['vma']
    owners = {a['function'] for a in m['members']}
    for i, d in enumerate(ds):
        if (d['section'] != '.rodata' or d['foff'] != cursor or d['vma'] != vma
                or d['size'] <= 0 or d['size'] % 4):
            raise ValueError('invalid owned rodata layout')
        kind = d['kind']
        if i == 0 and kind not in (*POINTER_KINDS, 'switch_table'):
            raise ValueError('native prefix must start with a complete-member pointer or owned switch')
        if kind in POINTER_KINDS:
            targets = pointer_targets(d)
            if (d['size'] != 4 * len(targets) or not d.get('symbol')
                    or any(not isinstance(target, str) or target not in owners for target in targets)):
                raise ValueError('native entry must target a complete native member')
        elif kind in ('typed_string', 'message_bytes', 'rectangle_records',
                      'grid_offsets', 'u16_parameter_record5'):
            literal_bytes(d)
            if not d.get('symbol') and not unnamed(d):
                raise ValueError('typed native object lacks its symbol')
            if requires_consumers(d):
                check_consumers(d, owners)
        elif kind == IMPORTED_TEXT:
            pass  # The record and its complete digest window are checked below.
        elif kind == 'direction_offsets':
            direction_bytes(d)
            if not d.get('symbol') and not unnamed(d):
                raise ValueError('direction table lacks its native symbol')
            if unnamed(d):
                check_consumers(d, owners)
        elif kind == 'alignment':
            alignment = d.get('alignment')
            if (alignment not in (8, 16) or d['size'] != (-vma % alignment)
                    or i + 1 == len(ds) or ds[i + 1]['kind'] != 'switch_table'
                    or d.get('symbol')):
                raise ValueError('not minimal switch-table alignment')
        elif kind == 'switch_table':
            if d.get('owner') not in owners or d.get('symbol'):
                raise ValueError('switch-table owner outside module')
        else:
            raise ValueError('unsupported native rodata record')
        cursor += d['size']
        vma += d['size']
    prefix = cursor - first['foff']
    if m.get('data_members'):
        if (cursor != m['members'][0]['foff'] or vma != m['members'][0]['vma']
                or any(a.get('body_offset', 0) for a in m['members'])):
            raise ValueError('separate owned prefix/code coverage differs')
    elif (first.get('body_offset') != prefix or prefix >= first['size']
            or any(a.get('body_offset', 0) for a in m['members'][1:])):
        raise ValueError('owned prefix/code coverage differs')
    if not m.get('membership_evidence'):
        raise ValueError('data module requires strong membership evidence')
    text_imports(m)


def direction_bytes(d):
    """Eight native grid-direction pairs: signed x, unsigned y at 16 bits each."""
    pairs = d.get('pairs')
    if (d.get('size') != 32 or not isinstance(pairs, list) or len(pairs) != 8
            or any(not isinstance(p, list) or len(p) != 2
                   or any(type(v) is not int for v in p)
                   or not -32768 <= p[0] <= 32767 or not 0 <= p[1] <= 65535
                   for p in pairs)):
        raise ValueError('invalid typed eight-direction offset table')
    return b''.join(struct.pack('<hH', *p) for p in pairs)



def message_payload(d):
    """NUL-terminated Shift-JIS text, minimally padded to a word boundary.

    Text records preserve Unicode text; byte records preserve the game's encoded
    message spelling. Neither is a literal blob: both must be valid, nonempty,
    round-trippable Shift-JIS with no embedded terminator or control characters.
    """
    if d.get('encoding') != 'shift_jis':
        raise ValueError('unsupported native message encoding')
    if d['kind'] == 'typed_string':
        text = d.get('text')
        if not isinstance(text, str):
            raise ValueError('invalid typed native string')
        try:
            payload = text.encode('shift_jis', errors='strict')
        except UnicodeError as exc:
            raise ValueError('invalid typed native string encoding') from exc
    else:
        codes = d.get('bytes')
        if (not isinstance(codes, list) or not codes
                or any(type(v) is not int or not 1 <= v <= 255 for v in codes)):
            raise ValueError('invalid encoded native message bytes')
        payload = bytes(codes)
        try:
            text = payload.decode('shift_jis', errors='strict')
        except UnicodeError as exc:
            raise ValueError('invalid native message encoding') from exc
    if (not text or any(ord(c) < 32 or 127 <= ord(c) < 160 for c in text)
            or payload.decode('shift_jis', errors='strict') != text
            or text.encode('shift_jis', errors='strict') != payload):
        raise ValueError('invalid native message text')
    packed = payload + b'\0'
    packed += b'\0' * (-len(packed) % 4)
    if type(d.get('size')) is not int or d['size'] != len(packed):
        raise ValueError('native message must use minimal terminator/padding')
    return packed


def rectangle_bytes(d):
    """One, two or eight PSX texture rectangles: unsigned x,y,width,height.

    Validate the VRAM coordinate domain, positive dimensions and bounds;
    Exact cardinality and extent exclude arbitrary halfword arrays.
    """
    records = d.get('rectangles')
    if (not isinstance(records, list) or len(records) not in (1, 2, 8)
            or type(d.get('size')) is not int or d['size'] != 8 * len(records)
            or any(not isinstance(r, list) or len(r) != 4
                   or any(type(v) is not int for v in r)
                   or not (0 <= r[0] < 1024 and 0 <= r[1] < 512
                           and 0 < r[2] <= 1024 - r[0]
                           and 0 < r[3] <= 512 - r[1]) for r in records)):
        raise ValueError('invalid typed rectangle VRAM table')
    return b''.join(struct.pack('<4H', *r) for r in records)


def unnamed(d):
    """Initialisers of locals: the compiler emits their values under a label of its own, so the record
    has no symbol. It names the routines that read them instead, and both objects must show it."""
    return d['kind'] in ('rectangle_records', 'direction_offsets') and 'symbol' not in d


def check_consumers(d, owners):
    consumers = d.get('consumers')
    if (not isinstance(consumers, list) or not consumers
            or any(not isinstance(c, str) or c not in owners for c in consumers)
            or len(set(consumers)) != len(consumers)):
        raise ValueError('typed native object requires complete-member consumers')


def assembly_name(d, labels, start):
    """The one label at the start of the object: its symbol, or the compiler's own for unnamed values."""
    inside = [n for n, loc in labels.items() if start <= loc[0] < start + d['size']]
    if unnamed(d):
        if len(inside) != 1 or not re.fullmatch(r'\$LC\d+', inside[0]) or labels[inside[0]][0] != start:
            raise ValueError('unnamed native values lack a compiler label of their own')
        return inside[0]
    if labels.get(d['symbol']) != (start, None):
        raise ValueError('native direction symbol differs' if d['kind'] == 'direction_offsets'
                         else 'typed native assembly symbol/bounds differ')
    if d['kind'] != 'direction_offsets' and any(start < loc[0] < start + d['size'] for loc in labels.values()):
        raise ValueError('typed native assembly symbol/bounds differ')
    return d['symbol']


def check_object_name(d, view, sec, start):
    if unnamed(d):
        if any(s[0] == sec and start <= s[1] < start + d['size'] and not re.fullmatch(r'\$LC\d+', n)
               for n, s in view.obj.symbols.items()):
            raise ValueError('unnamed native values carry a symbol')
        return
    sym = view.obj.symbols.get(d['symbol'])
    if d['kind'] == 'direction_offsets':
        if sym is None or sym[0] != sec or sym[1] != start:
            raise ValueError('native direction symbol differs')
    elif (sym is None or sym[0] != sec or sym[1] != start
            or any(s[0] == sec and start < s[1] < start + d['size']
                   for s in view.obj.symbols.values())):
        raise ValueError('typed native object symbol/bounds differ')


def check_consumer_relocations(d, view, start):
    extent = 10 if d['kind'] == 'u16_parameter_record5' else d['size']
    for consumer in d['consumers']:
        fsec, begin, end = view.funcs[consumer]
        refs = {kind for (s, off), (kind, target) in view.rel.items()
                if s == fsec and begin <= off < end
                and target[0:2] == ('sec', '.rodata')
                and start <= target[2] < start + extent}
        if not {'HI16', 'LO16'} <= refs:
            raise ValueError('typed native consumer relocation evidence missing')


def check_assembly_consumers(d, name, bodies):
    for consumer in d['consumers']:
        body = '\n'.join(bodies.get(consumer, []))
        if not all(re.search(r'%' + part + r'\(' + re.escape(name)
                             + r'(?:\+\d+)?\)', body) for part in ('hi', 'lo')):
            raise ValueError('typed native consumer does not address its object')


def requires_consumers(d):
    return (unnamed(d) or d['kind'] in ('grid_offsets', 'u16_parameter_record5')
            or d['kind'] == 'rectangle_records' and d['size'] in (8, 16))


def grid_bytes(d):
    """Signed 3x3 neighbourhood, in row-major order, including its centre."""
    pairs = [[x, y] for y in (-1, 0, 1) for x in (-1, 0, 1)]
    actual = d.get('pairs')
    if (type(d.get('size')) is not int or d['size'] != 36 or actual != pairs
            or not isinstance(actual, list)
            or any(not isinstance(p, list) or len(p) != 2
                   or any(type(v) is not int for v in p) for p in actual)):
        raise ValueError('invalid signed row-major three-by-three grid')
    return b''.join(struct.pack('<hh', *p) for p in actual)


def parameter_bytes(d):
    """A Record10.value[5] unsigned-halfword parameter object plus word padding.

    Its consumer copies the ten-byte C object and indexes u16 values. The two
    trailing bytes are minimal alignment, never an extra sixth parameter.
    """
    values = d.get('values')
    if (type(d.get('size')) is not int or d['size'] != 12
            or not isinstance(values, list) or len(values) != 5
            or any(type(v) is not int or not 0 <= v <= 65535 for v in values)):
        raise ValueError('invalid typed five-halfword parameter record')
    return struct.pack('<5H', *values) + b'\0\0'


def literal_bytes(d):
    if d['kind'] in ('typed_string', 'message_bytes'):
        return message_payload(d)
    if d['kind'] == 'rectangle_records':
        return rectangle_bytes(d)
    if d['kind'] == 'grid_offsets':
        return grid_bytes(d)
    if d['kind'] == 'u16_parameter_record5':
        return parameter_bytes(d)
    raise ValueError('unsupported typed native literal')


def validate_switch_assembly(m, assembly):
    """Account for rodata directives in the one, canonical gcc assembly stream.

    A table must be inside its owner's .ent/.end, refer to that function's
    local text labels and be addressed by its dispatch. Numeric tables and
    arbitrary initialized objects cannot masquerade as a switch table.
    """
    if not m['owned_data']:
        return
    owner = None
    section = None
    offset = 0
    words = {}
    halves = {}
    byte_values = {}
    labels = {}
    text_labels = {}
    bodies = {}
    for raw in assembly.splitlines():
        line = raw.split('#', 1)[0].strip()
        if not line:
            continue
        hit = re.fullmatch(r'\.ent\s+(\w+)', line)
        if hit:
            owner = hit[1]
            bodies.setdefault(owner, [])
        if owner:
            bodies[owner].append(line)
        if re.match(r'\.end\s', line):
            owner = None
        if line in ('.rdata', '.rodata', '.text', '.data', '.bss'):
            section = line
            continue
        if line.endswith(':'):
            label = line[:-1]
            if section in ('.rdata', '.rodata'):
                labels[label] = (offset, owner)
            elif section == '.text':
                text_labels[label] = owner
            continue
        if section not in ('.rdata', '.rodata'):
            continue
        hit = re.fullmatch(r'\.align\s+(\d+)', line)
        if hit:
            if int(hit[1]) > 4:
                raise ValueError('unsupported native alignment')
            align = 1 << int(hit[1])
            offset = (offset + align - 1) // align * align
            continue
        hit = re.fullmatch(r'\.word\s+([\w$]+)', line)
        if hit:
            words[offset] = (hit[1], owner)
            offset += 4
            continue
        hit = re.fullmatch(r'\.byte\s+(\d+)', line)
        if hit:
            value = int(hit[1])
            if not 0 <= value <= 255:
                raise ValueError('native message byte outside range')
            byte_values[offset] = (value, owner)
            offset += 1
            continue
        hit = re.fullmatch(r'\.half\s+(-?\d+)', line)
        if hit:
            if not -32768 <= int(hit[1]) <= 65535:
                raise ValueError('native direction halfword outside range')
            halves[offset] = (int(hit[1]) & 65535, owner)
            offset += 2
            continue
        # An aligned C storage wrapper emits its final two zero bytes explicitly.
        # Permit exactly the tail of the already-declared five-u16 record; no
        # arbitrary space, sixth parameter, relocation or extra object is owned.
        if line == '.space\t2' or re.fullmatch(r'\.space\s+2', line):
            base = (m.get('data_members') or m['members'])[0]['foff']
            if (owner is not None or not any(
                    d['kind'] == 'u16_parameter_record5'
                    and offset == d['foff'] - base + 10
                    for d in m['owned_data'])):
                raise ValueError('space is not exact five-u16 tail padding')
            offset += 2
            continue
        if re.match(r'\.(?:globl|type|size|file)\s', line):
            continue
        raise ValueError('unaccounted native rodata directive: ' + line)
    base = (m.get('data_members') or m['members'])[0]['foff']
    expected = {}
    expected_halves = {}
    expected_bytes = {}
    imported = {d['foff']: start - base for d, start in text_imports(m)}
    for d in m['owned_data']:
        start = d['foff'] - base
        if d['kind'] in POINTER_KINDS:
            for i, target in enumerate(pointer_targets(d)):
                expected[start + i * 4] = (target, None)
            if (labels.get(d['symbol']) != (start, None)
                    or any(start < loc[0] < start + d['size'] for loc in labels.values())):
                raise ValueError('native entry assembly symbol differs')
        elif d['kind'] in ('typed_string', 'message_bytes', 'rectangle_records',
                           'grid_offsets', 'u16_parameter_record5'):
            packed = literal_bytes(d)
            name = assembly_name(d, labels, start)
            if requires_consumers(d):
                check_assembly_consumers(d, name, bodies)
            if d['kind'] in ('rectangle_records', 'grid_offsets', 'u16_parameter_record5'):
                extent = 10 if d['kind'] == 'u16_parameter_record5' else len(packed)
                expected_halves.update({start + i: (struct.unpack_from('<H', packed, i)[0], None)
                                       for i in range(0, extent, 2)})
            else:
                expected_bytes.update({start + i: (v, None) for i, v in enumerate(packed)})
        elif d['kind'] == IMPORTED_TEXT:
            end = start + d['size']
            if (labels.get(d['symbol']) != (start, None)
                    or any(start < loc[0] < end for loc in labels.values())):
                raise ValueError('native text assembly symbol/bounds differ')
            try:
                payload = bytes(byte_values[i][0] for i in range(imported[d['foff']], end))
                expected_bytes.update({i: (byte_values[i][0], None) for i in range(start, end)})
            except KeyError as error:
                raise ValueError('native text assembly bytes missing') from error
            check_text_digest(d, payload)
        elif d['kind'] == 'direction_offsets':
            packed = direction_bytes(d)
            name = assembly_name(d, labels, start)
            if unnamed(d):
                check_assembly_consumers(d, name, bodies)
            expected_halves.update({start + i: (struct.unpack_from('<H', packed, i)[0], None)
                                   for i in range(0, len(packed), 2)})
        elif d['kind'] == 'switch_table':
            table_labels = [n for n, loc in labels.items()
                            if loc == (start, d['owner']) and re.fullmatch(r'\$L\d+', n)]
            if m.get('allocations') and any(start < loc[0] < start + d['size'] for loc in labels.values()):
                raise ValueError('a second table begins inside the switch table')
            body = '\n'.join(bodies.get(d['owner'], []))
            # gcc 2.6.3 leaves the load to the assembler: lw $2,$L8($2), then j $2.  The HI16 and LO16
            # that this makes are checked in both objects, as for the other form (validate_relocations).
            macro = bool(m.get('allocations') and len(table_labels) == 1 and re.search(
                r'^lw\s+(\$\d+),' + re.escape(table_labels[0]) + r'\(\1\)\nj\s+\1$', body, re.M))
            if (len(table_labels) != 1
                    or not macro and ('%hi(' + table_labels[0] + ')' not in body
                                      or '%lo(' + table_labels[0] + ')' not in body)
                    or not re.search(r'\bj(?:r)?\s+\$\d+\b', body)):
                raise ValueError('table lacks its own switch dispatch')
            for pos in range(start, start + d['size'], 4):
                target, emitting_owner = words.get(pos, (None, None))
                if (emitting_owner != d['owner'] or not target
                        or not re.fullmatch(r'\$L\d+', target)
                        or text_labels.get(target) != d['owner']):
                    raise ValueError('table target not emitted by its owner')
                expected[pos] = (target, emitting_owner)
    extent = sum(d['size'] for d in m['owned_data'])
    # A final ten-byte C object leaves two bytes of minimum word padding in
    # the assembler's section extent, without a following .align directive.
    # Only this fixed typed layout accounts for that implicit tail. Both
    # objects must still contain exactly those two zero bytes and no relocation
    # or symbol there; validate_relocations checks the complete declared extent.
    if (m['owned_data'][-1]['kind'] == 'u16_parameter_record5'
            and offset == extent - 2):
        offset += 2
    if words != expected or halves != expected_halves or byte_values != expected_bytes or offset != extent:
        raise ValueError('native assembly head coverage differs')


def validate_relocations(m, view):
    ds = m['owned_data']
    prefix = sum(d['size'] for d in ds)
    heads = [(sec, data) for sec, data in view.obj.sections.items()
             if sec in ('.rodata', '.rdata') and data]
    if not prefix:
        if heads:
            raise ValueError('unowned native data')
        return []
    if len(heads) != 1 or len(heads[0][1]) != prefix:
        raise ValueError('native data extent differs')
    sec, data = heads[0]
    # View.rel is a dictionary: count the original records too, so duplicates
    # cannot disappear during canonicalization.
    relocs = [(off, (kind, target)) for (section, off), (kind, target) in view.rel.items()
              if section == sec]
    if len(relocs) != sum(r[0] == sec for r in view.obj.relocs):
        raise ValueError('duplicate native data relocation')
    actual = dict(relocs)
    expected = {}
    inventory = []
    base = (m.get('data_members') or m['members'])[0]['foff']
    members = {a['function']: a['size'] - a.get('body_offset', 0) for a in m['members']}
    imported = {d['foff']: start - base for d, start in text_imports(m)}
    for d in ds:
        start = d['foff'] - base
        if d['kind'] in POINTER_KINDS:
            sym = view.obj.symbols.get(d['symbol'])
            if (sym is None or sym[0] != sec or sym[1] != start
                    or any(s[0] == sec and start < s[1] < start + d['size']
                           for s in view.obj.symbols.values())):
                raise ValueError('native entry symbol differs')
            for i, target in enumerate(pointer_targets(d)):
                expected[start + i * 4] = ('32', ('fn', target, 0))
        elif d['kind'] in ('typed_string', 'message_bytes', 'rectangle_records',
                           'grid_offsets', 'u16_parameter_record5'):
            check_object_name(d, view, sec, start)
            if data[start:start + d['size']] != literal_bytes(d):
                raise ValueError('typed native object bytes differ')
            if requires_consumers(d):
                check_consumer_relocations(d, view, start)
        elif d['kind'] == IMPORTED_TEXT:
            end = start + d['size']
            sym = view.obj.symbols.get(d['symbol'])
            if (sym is None or sym[:2] != (sec, start)
                    or any(s[0] == sec and start < s[1] < end for s in view.obj.symbols.values())):
                raise ValueError('native text object symbol/bounds differ')
            check_text_digest(d, data[imported[d['foff']]:end])
            refs = {kind for (s, off), (kind, target) in view.rel.items()
                    if any(s == fsec and begin <= off < stop for fsec, begin, stop in view.funcs.values())
                    and target[0:2] == ('sec', '.rodata') and start <= target[2] < end}
            if not {'HI16', 'LO16'} <= refs:
                raise ValueError('native text consumer relocation evidence missing')
        elif d['kind'] == 'direction_offsets':
            check_object_name(d, view, sec, start)
            if data[start:start + d['size']] != direction_bytes(d):
                raise ValueError('native direction bytes differ')
            if unnamed(d):
                check_consumer_relocations(d, view, start)
        elif d['kind'] == 'alignment':
            if any(data[start:start + d['size']]):
                raise ValueError('native alignment is not zero')
            if m.get('allocations') and any(target[:2] == ('sec', '.rodata')
                                            and start <= target[2] < start + d['size']
                                            for kind, target in view.rel.values() if kind != 'LO16'):
                raise ValueError('relocation targets switch alignment')
            if m.get('allocations') and any(s[0] == sec and s[1] < start + d['size']
                                            and s[1] + (s[3] or 1) > start
                                            for s in view.obj.symbols.values()):
                raise ValueError('symbol in switch alignment')
        elif d['kind'] == 'switch_table':
            for pos in range(start, start + d['size'], 4):
                kind, target = actual.get(pos, (None, (None, None, None)))
                if (kind != '32' or target[0] != 'fn' or target[1] != d['owner']
                        or not isinstance(target[2], int) or target[2] % 4
                        or not 0 <= target[2] < members[d['owner']]):
                    raise ValueError('switch table relocation points outside its owning function')
                expected[pos] = (kind, target)
            # Both objects must contain address relocations from this function
            # to the start of its own table; imports cannot supply that table.
            fsec, begin, end = view.funcs[d['owner']]
            # ELF REL stores a signed low half. HI16 still has to carry
            # the full paired addend, including the carry at 0x8000.
            low = ((start & 0xffff) - (0x10000 if start & 0x8000 else 0)) & 0xffffffff
            refs = {kind for (s, off), (kind, target) in view.rel.items()
                    if s == fsec and begin <= off < end and
                    (target == ('sec', '.rodata', start) or
                     (m.get('allocations') and kind == 'LO16' and start != low and view.obj.fmt == 'elf'
                      and target == ('sec', '.rodata', low)))}
            if not {'HI16', 'LO16'} <= refs:
                raise ValueError('switch owner does not address its table')
            # The extent is one table: no code may address a word inside it.
            if m.get('allocations') and any(
                    kind != 'LO16' and target[:2] == ('sec', '.rodata')
                    and start < target[2] < start + d['size'] for kind, target in view.rel.values()):
                raise ValueError('a second table begins inside the switch table')
        inventory.append({'offset': start, 'size': d['size'], 'kind': d['kind']})
    if actual != expected:
        raise ValueError('native head relocation inventory differs')
    return {'records': inventory,
            'relocations': [[pos, kind, list(target)] for pos, (kind, target) in sorted(actual.items())]}


def prepare_object(m, raw, trim_path):
    """Return a new object; the original artifact is always retained by caller."""
    spec = importlib.util.spec_from_file_location('overlay_rodata_trim', trim_path)
    trim = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(trim)
    prefix = sum(d['size'] for d in m['owned_data'])
    if not prefix:
        return raw, None
    data = bytearray(raw)
    result = trim.trim(data, prefix)
    if not result['trimmed']:
        return raw, None
    if result['trimmed'] != 4 or not any(d['kind'] == 'switch_table' for d in m['owned_data']):
        raise ValueError('only measured four-byte native table tail trim is supported')
    return bytes(data), dict(result, section='.rodata', zero_tail=True,
                            no_tail_relocations=True, no_tail_symbols=True)


def make_proof(m, raw, obj, ma, ge, assembly, trim_path, artifacts):
    validate_switch_assembly(m, assembly)
    before, trim = prepare_object(m, raw, trim_path)
    if before != obj:
        raise ValueError('trimmed object is not the guarded section-size-only edit')
    native = validate_relocations(m, ma)
    if native != validate_relocations(m, ge):
        raise ValueError('genuine native relocation inventory differs')
    return {'schema': 'overlay-native-rodata-v1', 'module': m['key'],
            'owned_data': m['owned_data'], 'native': native, 'trim': trim,
            'artifacts': {name: digest(data) for name, data in artifacts.items()}}


def verify_proof(m, proof, raw, obj, ma, ge, assembly, trim_path, artifacts):
    if proof is None:
        raise ValueError('native rodata/trim receipt missing')
    expected = make_proof(m, raw, obj, ma, ge, assembly, trim_path, artifacts)
    if proof != expected:
        raise ValueError('native rodata/trim receipt unbound or changed')
