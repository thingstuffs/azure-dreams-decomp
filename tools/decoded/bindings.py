"""Check decoded binding names against their registered targets."""
import csv
import re

from tools.decoded.extents import extent_digest, valid_digest


SYMBOL_DEFINITION = re.compile(r'(\w+)\s*=\s*(0x[0-9a-fA-F]+);')
FIELDS = ('symbol', 'address', 'size', 'sha256')
SOURCE_TOKEN = re.compile(
    r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|'
    r'(?P<identifier>\b[A-Za-z_]\w*\b)', re.S)

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*"([^"\n]+)"', re.M)
HEADER_INLINE = re.compile(r'^static[ \t]+(?:__)?inline(?:__)?\b[^;{}()]*?\b(\w+)[ \t]*\([^;{}]*\)\s*\{.*?^\}', re.M | re.S)


def source_identifiers(text):
    """Return C identifier spellings, excluding comments and literals."""
    text = re.sub(r'\\\r?\n', '', text)
    return {m['identifier'] for m in SOURCE_TOKEN.finditer(text) if m['identifier']}


def called_names(source, read):
    """Return the identifiers of a source and of the header inlines that it calls.

    An inline compiles into the object of its caller, so a name that stands only there is still a name of that object.
    `read(path)` gives the text of a repository file, or None when there is no such file."""
    text = read(source)
    names, inlines = source_identifiers(text), {}
    for header in INCLUDE.findall(text):
        for m in HEADER_INLINE.finditer(read('include/' + header) or ''):
            inlines[m[1]] = m[0]
    while called := names & inlines.keys():
        for name in called:
            names |= source_identifiers(inlines.pop(name))
    return names


def emitted_keys(entries, aliases, number=int):
    """Lower source spellings to the symbols emitted by the compiler."""
    lowered = {}
    for symbol, address in entries.items():
        emitted = aliases.get(symbol, symbol)
        address = number(address)
        if lowered.setdefault(emitted, address) != address:
            raise ValueError(f'conflicting decoded binding spellings for {emitted}')
    return lowered


def external_symbols(root):
    """Read the ordinary names and linker symbol registries."""
    homes = set()
    names = root / 'config/names.tsv'
    if names.is_file():
        for line in names.read_text().splitlines():
            address, *symbols = line.split('\t')
            if address.startswith('0x') and len(symbols) >= 2:
                homes.update((symbol, int(address, 16)) for symbol in symbols[:2])
    for suffix in ('symbols', 'c_syms'):
        path = root / f'config/slus_006.14.{suffix}.txt'
        if path.is_file():
            for line in path.read_text().splitlines():
                match = SYMBOL_DEFINITION.match(line)
                if match:
                    homes.add((match[1], int(match[2], 16)))
    return homes


def read_evidence(path):
    """Read fallbacks for identities outside the ordinary registries."""
    evidence = {}
    with path.open(newline='') as source:
        rows = csv.DictReader(source, delimiter='\t')
        if tuple(rows.fieldnames or ()) != FIELDS:
            raise ValueError('invalid decoded binding evidence header')
        for row in rows:
            key = (row['symbol'], int(row['address'], 16))
            size, sha = int(row['size']), row['sha256']
            if key in evidence or size < 0 or not valid_digest(size, sha):
                raise ValueError(f'invalid decoded binding evidence for {key[0]}')
            evidence[key] = size, sha
    return evidence


def audit(image, homes, evidence, *, data=None, number=int, aliases=None, source_tokens=None):
    """Validate binding spellings, targets and decoded evidence extents."""
    aliases = aliases or {}
    all_tokens = set().union(*(source_tokens[u['source']] for u in image['units'])) if source_tokens is not None else None
    base, end = number(image['address']), number(image['address']) + number(image['size'])
    exports = {number(f['address']): f.get('symbol', f['name'])
               for unit in image['units'] for f in unit['functions']}
    used = set()
    counts = {'placement': 0, 'global': 0, 'address_names': 0}

    def check(scope, symbol, target, tokens):
        if tokens is not None and symbol not in tokens:
            raise ValueError(f'{scope}: binding {symbol} is not spelled in its source')
        address = number(target)
        if re.fullmatch(r'(?:D|func)_[0-9a-fA-F]{8}', symbol) and int(symbol.split('_')[1], 16) == address:
            counts['address_names'] += 1
        key = symbol, address
        if address in exports:
            export = exports[address]
            if aliases.get(export, export) != aliases.get(symbol, symbol):
                raise ValueError(f'{scope}: {symbol} points to the decoded export {exports[address]}')
            return
        inside = base <= address < end
        if not inside and (key in homes or (aliases.get(symbol, symbol), address) in homes):
            return
        if key not in evidence:
            raise ValueError(f'{scope}: no binding identity for {symbol} at {address:#010x}')
        size, sha = evidence[key]
        if inside != bool(size) or (inside and address + size > end):
            raise ValueError(f'{scope}: invalid binding extent for {symbol}')
        if data is not None and inside:
            start = address - base
            if extent_digest(data[start:start+size]) != sha:
                raise ValueError(f'{scope}: binding extent differs for {symbol}')
        used.add(key)

    emitted_keys(image['symbols'], aliases, number)
    for symbol, address in image['symbols'].items():
        check(image['image'], symbol, address, all_tokens)
        counts['global'] += 1
    for unit in image['units']:
        entries = unit.get('bindings', {})
        emitted_keys(entries, aliases, number)
        for symbol, address in entries.items():
            tokens = source_tokens[unit['source']] if source_tokens is not None else None
            check(unit['placement'], symbol, address, tokens)
            counts['placement'] += 1
    if evidence.keys() - used:
        symbol, address = min(evidence.keys() - used)
        raise ValueError(f'unused binding evidence for {symbol} at {address:#010x}')
    return counts
