#!/usr/bin/env python3
"""Fixed-address sweep: casts of integer literals to pointers (fixed RAM addresses, literals that are not addresses).

    fixed_address.py classify --census cast_sites.tsv[.gz] --out DIR [--db CODEMAP] [--root R]
    fixed_address.py apply    --worklist DIR/worklist.tsv --out DIR [--dry-run] [--exclude-files LIST]
                    [--only-folders GLOB ...] [--groups G1,G2] [--limit N] [--on-drift stop|skip]
    fixed_address.py refuse   --results ROUNDTRIP_results.jsonl --commits DIR/commits.tsv --out DIR
    fixed_address.py certify  --before-root B --results ROUNDTRIP_results.jsonl --commits DIR/commits.tsv --out DIR
    fixed_address.py revert   --refused DIR/refused.tsv
    fixed_address.py claims   --commits DIR/commits.tsv --out DIR
    fixed_address.py bytes-rows --refused DIR/refused.tsv --worklist DIR/worklist.tsv --out DIR [--date D]

classify (ruling 17): every census cast row of the fixed-address classes
(fixed_ram_address, integer_literal_as_pointer, hardware_address_generated_view, constant_address_unread; the
census_sub constant_address, state NOT) is read at its line and resolved BY TARGET, not by literal:
  * the site's form: a direct dereference `*(T *)LIT`, a member access `((T *)LIT)->m`, a page local
    `p = (T *)LIT;` (every later use of p followed: `p[K]`, `p->m.n[K]`, `*p`, `&...`), or another operand;
  * the effective target of each use = literal + displacement (index x pointee size, member offset from the
    code map's record_member rows), with the access type of the use;
  * per target: inside the game-state block (0x80010000 .. +0x5C84) -> the GameState member at that offset whose
    type is the access type (GAME_STATE->path: the same constant, so the unit is expected identical); else the
    object at that address: its one config/names.tsv name (several names at one address = images disagree: hold)
    or D_<ADDR>; its existing declarations (code map decl rows) must carry the access type; a new one is declared
    once in the folder header the site's file includes;
  * classes: game_state_member, name_existing (the name has a declaration of that type), new_named_object (a new
    declaration), keep_literal_bytes (an integer page pointer whose uses cannot be followed: it escapes, is indexed
    by a variable, or holds other values -- the admissible shape, residue with a reason), sentinel_value
    (not an address: small integer, negative or fixed-point value, sentinel), hold (blocker named).
  A group = the sites and page locals that share a target address (union of both); one group = one commit.

apply: per group, the uses are respelled by their target spelling, the page local's assignments (and its
declaration, when nothing else uses it) are removed, and a new object is declared once in the folder header.
Files are checked against the worklist's blob hashes and site text: a drifted group stops the run (exit 3) or is
skipped (--on-drift skip).  One commit per group (author r <r@invalid>).

The keep rule (ruling 17) has three outcomes for a roundtrip (tu_identity --proof tu) of the applied range:
  identical       the TU's raw object is unchanged (GAME_STATE member respells);
  spelling only   the TU differs only in address spelling: `certify` compiles the TU in BEFORE and here and
                  requires the same canonical lines once every address operand (a literal absolute operand, li of
                  a page, %hi/%lo/symbol operands of D_/named objects) is resolved to its value; rows go to
                  relocation_accept.tsv and still need the image check (rcheck) of the tree;
  code shape      anything else: `certify`/`refuse` write refused.tsv (the trial: the plain spelling changed the
                  unit), `revert` reverts the group's commit, `bytes-rows` proposes the BYTES trial ledger rows.
"""
from __future__ import annotations

import argparse
import collections
import csv
import fnmatch
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import sqlite3
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(HERE.parents[1] / 'headers')]
import cscan  # noqa: E402

FIXED_ADDRESS_CLASSES = ('fixed_ram_address', 'integer_literal_as_pointer', 'hardware_address_generated_view',
               'constant_address_unread')
GAME_STATE_LO, GAME_STATE_HI = 0x80010000, 0x80010000 + 0x5C84
DEFAULT_DB = Path(os.environ.get('FIXED_ADDRESS_CODEMAP_DB') or ROOT / 'build' / 'codemap.db')
BYTES_TRIALS = Path(os.environ.get('FIXED_ADDRESS_BYTES_TRIALS') or ROOT / 'build' / 'bytes_trials.tsv')

SCALAR = {
    'char': ('char', 1), 'signed char': ('s8', 1), 'unsigned char': ('u8', 1), 'u8': ('u8', 1), 's8': ('s8', 1),
    'short': ('s16', 2), 'signed short': ('s16', 2), 'unsigned short': ('u16', 2), 'u16': ('u16', 2),
    's16': ('s16', 2), 'short int': ('s16', 2), 'unsigned short int': ('u16', 2),
    'int': ('s32', 4), 'signed int': ('s32', 4), 'signed': ('s32', 4), 'unsigned int': ('u32', 4),
    'unsigned': ('u32', 4), 'long': ('s32', 4), 'unsigned long': ('u32', 4), 'u32': ('u32', 4), 's32': ('s32', 4),
    'long int': ('s32', 4), 'unsigned long int': ('u32', 4), 'void': ('void', 1),
}
NUM = r'(?:0[xX][0-9A-Fa-f]+|\d+)[uUlL]*'
CAST = re.compile(r'\(\s*(?P<type>(?:(?:const|volatile|struct|union|unsigned|signed)\s+)*[A-Za-z_]\w*'
                  r'(?:\s+[A-Za-z_]\w*)*\s*\*+)\s*\)\s*'
                  r'(?:\(\s*(?:unsigned\s+long|unsigned\s+int|u32|s32|long|int)\s*\)\s*)?'
                  r'(?P<open>\(\s*)?(?P<lit>-?\s*' + NUM + r')(?(open)\s*\))')
IDENT = re.compile(r'[A-Za-z_]\w*')


# ---------------------------------------------------------------------------------------------- small helpers
def read_tsv(path):
    path = Path(path)
    opener = gzip.open if path.suffix == '.gz' else open
    with opener(path, 'rt', newline='') as fh:
        return list(csv.DictReader((l for l in fh if not l.startswith('#')), delimiter='\t'))


def write_tsv(path, rows, fields):
    with open(path, 'w', newline='') as fh:
        w = csv.DictWriter(fh, fields, delimiter='\t', extrasaction='ignore', lineterminator='\n')
        w.writeheader()
        for r in rows:
            w.writerow({k: r.get(k, '') for k in fields})


def blob_hash(data: bytes) -> str:
    return hashlib.sha1(b'blob %d\0' % len(data) + data).hexdigest()


def git(root, *args, check=True):
    return subprocess.run(['git', '-C', str(root)] + list(args), capture_output=True, text=True,
                          check=check).stdout


def parse_int(s):
    s = re.sub(r'[uUlL\s]+$', '', s.replace(' ', ''))
    neg = s.startswith('-')
    s = s.lstrip('-')
    v = int(s, 16) if s.lower().startswith('0x') else int(s)
    return -v if neg else v


def norm_type(t):
    """Canonical spelling of a C type: typedef'd scalars folded (u8 = unsigned char ...), `struct` dropped."""
    t = re.sub(r'\b(const|volatile|register)\b', ' ', t or '')
    t = re.sub(r'\b(struct|union)\s+', '', t)
    t = ' '.join(t.split())
    stars = t.count('*')
    core = t.replace('*', '').strip()
    core = SCALAR.get(core, (core, 0))[0]
    if core == 'char':
        core = 's8'           # the PSX gcc's plain char is signed... spelled apart below where it matters
    return core + ' ' + '*' * stars if stars else core


def type_core(t):
    return norm_type(t).replace('*', '').strip()


def folder_of(path):
    parts = Path(path).parts
    if len(parts) > 2 and parts[0] == 'src':
        if parts[1] == 'dungeon':
            sub = parts[2] if len(parts) > 3 else ''
            return {'effect': 'effects', 'monster': 'monster'}.get(sub, 'core')
        if parts[1] == 'town':
            sub = parts[2] if len(parts) > 3 else ''
            return 'town scene' if sub == 'scene' else 'town root' if not sub else 'town features'
        if parts[1] in ('frontend', 'main', 'ovmovie'):
            return 'frontend/main'
        if parts[1] in ('engine', 'slus', 'sdk'):
            return 'engine/slus'
    return 'other'


def in_globs(path, globs):
    return any(fnmatch.fnmatch(path, g) or path.startswith(g.rstrip('*').rstrip('/') + '/') for g in globs)


# ---------------------------------------------------------------------------------------------- code map facts
class Facts:
    """Layouts, declarations, names, TU closures, module sources and merged TUs."""

    def __init__(self, root, db_path):
        self.root = Path(root)
        self.db = sqlite3.connect('file:%s?mode=ro' % db_path, uri=True)
        self.members = collections.defaultdict(list)     # record -> [(off, size, type, path, depth)]
        for rec, off, size, typ, path, depth in self.db.execute(
                'SELECT record, off, size, type, path, depth FROM record_member'):
            self.members[rec].append((off, size, typ, path, depth))
        self.sizes = {}
        for rec, size in self.db.execute('SELECT record, size FROM record_layout'):
            self.sizes.setdefault(rec, size)
        self.decls = collections.defaultdict(list)       # name -> [(file, line, type)]
        for name, file, line, sig in self.db.execute("SELECT name, file, line, signature FROM decl "
                                                     "WHERE kind = 'data'"):
            self.decls[name].append((file, line, sig))
        self.names_at = collections.defaultdict(list)     # address -> [semantic names]
        self.addr_of = {}
        for line in (self.root / 'config/names.tsv').read_text(errors='replace').splitlines():
            c = line.split('\t')
            if len(c) > 2 and c[0].startswith('0x') and c[1].startswith('D_') and c[2]:
                a = int(c[0], 16)
                if c[2] not in self.names_at[a]:
                    self.names_at[a].append(c[2])
                self.addr_of.setdefault(c[2], set()).add(a)
        doc = json.loads((self.root / 'config/overlays/modules.json').read_text())
        self.module_of = collections.defaultdict(set)      # source -> {module key}
        self.module_imports = collections.defaultdict(set)  # module key -> {imported symbol}
        for m in doc['modules']:
            self.module_of[m.get('source')].add(m['key'])
            for mem in m.get('members', []):
                self.module_of[mem.get('source')].add(m['key'])
            for imp in m.get('imports', []):
                self.module_imports[m['key']].add(imp['symbol'])
        self.module_sources = set(self.module_of)
        self.modules_doc = doc
        self.runtime_rows = {}
        self.last_needs = []         # (module, symbol) import rows the last target_spelling call needs
        li = self.root / 'ledger/layout_inline.jsonl'
        self.merged = {json.loads(l)['tu_new'] for l in li.read_text().splitlines() if l.strip()} \
            if li.is_file() else set()
        self._closure = {}
        self.images = collections.defaultdict(set)
        for src, img in self.db.execute('SELECT r.source, u.image FROM recipe r JOIN image_unit u '
                                        'ON u.recipe = r.id GROUP BY 1, 2'):
            self.images[src].add(img)

    def missing_import(self, file, sym):
        """'' when every module FILE belongs to imports SYM or can take the import row another module already
        has for it (a resident runtime object: the row and its evidence view are copied, apply writes them);
        else the hold reason."""
        for mod in sorted(self.module_of.get(file, ())):
            if sym in self.module_imports[mod]:
                continue
            if self.import_template(sym) is None:
                return 'module source: %s is not in the import inventory of module %s, and no module imports it ' \
                    'as a resident runtime object to copy the row from' % (sym, mod)
            self.last_needs.append((mod, sym))
        return ''

    def import_template(self, sym):
        if sym not in self.runtime_rows:
            rows = []
            for m in self.modules_doc['modules']:
                for imp in m.get('imports', []):
                    if imp['symbol'] == sym and imp.get('kind') == 'runtime_data' and \
                            imp.get('owner') == 'resident_runtime:slus':
                        rows.append(imp)
            hdr = sorted(d[0] for d in self.decls.get(sym, ()) if d[0].startswith('include/'))
            row = None
            if rows:
                row = dict(rows[0])
                if not row.get('declaration', '').startswith('include/'):
                    if not hdr:
                        row = None
                    else:
                        row['declaration'] = hdr[0]      # the header the importing unit sees it through
            self.runtime_rows[sym] = row
        return self.runtime_rows[sym]

    def objects(self):
        """[(base, size, name, type, decl file)] of named data objects with a known extent: a struct object
        (record_layout size) or an array with an explicit dimension, declared once in include/."""
        if getattr(self, '_objects', None) is None:
            objs = []
            cand = {}
            for a, ns in self.names_at.items():
                if len(ns) == 1:
                    cand[ns[0]] = a
            for name in self.decls:
                m = re.fullmatch(r'D_([0-9A-F]{8})', name)
                if m and int(m.group(1), 16) not in self.names_at:
                    # a D_<addr> declaration where names.tsv names the address is an alias of that name
                    cand.setdefault(name, int(m.group(1), 16))
            for name, a in cand.items():
                ds = [d for d in self.decls.get(name, ()) if d[0].startswith('include/')]
                sigs = {' '.join((d[2] or '').split()) for d in ds}
                if len(sigs) != 1:
                    continue
                sig = next(iter(sigs))
                m = re.match(r'^(.*?)\s*\[\s*(\w+)\s*\]\s*$', sig)
                if m:
                    es = self.size_of(m.group(1))
                    n = const_eval(m.group(2))
                    if not es or not n:
                        continue
                    objs.append((a, es * n, name, norm_type(m.group(1)) + '[]', ds[0][0]))
                    continue
                typ = norm_type(sig)
                if typ.endswith('*') or type_core(typ) not in self.members:
                    continue
                size = self.sizes.get(type_core(typ))
                if size:
                    objs.append((a, size, name, typ, ds[0][0]))
            objs.sort()
            self._objects = objs
        return self._objects

    def containing(self, addr, want, file):
        """(class, spelling, name, '', '') for an access of type WANT at ADDR inside a named object (a member or
        an element), or a hold tuple, or None when no named object holds ADDR."""
        hits = [o for o in self.objects() if o[0] < addr < o[0] + o[1]]
        if not hits:
            return None
        if len(hits) > 1:
            return 'hold', '', '', '', '0x%08X lies in several named objects (%s)' % (
                addr, ', '.join(h[2] for h in hits))
        base, size, name, typ, dfile = hits[0]
        rem = addr - base
        if typ.endswith('[]'):
            elem = typ[:-2].strip()
            es = self.size_of(elem)
            k, r2 = divmod(rem, es)
            sub = self._elem_path(elem, r2, norm_type(want))
            spell = None if sub is None else '%s[%d]%s' % (name, k, sub)
        else:
            path = self.path_at(typ, rem, want)
            spell = None if path is None else '%s.%s' % (name, path)
        if spell is None:
            return 'hold', '', name, '', '0x%08X is +0x%X in %s (%s), no member of type %s there' % (
                addr, rem, name, typ, norm_type(want))
        miss = self.missing_import(file, 'D_%08X' % base)
        if miss:
            return 'hold', '', name, '', miss
        vis = self.closure(file)
        inc = '#include "%s"' % dfile[len('include/'):] if vis and dfile not in vis else ''
        return 'name_existing', spell, name, inc, ''

    def closure(self, cfile):
        if cfile not in self._closure:
            self._closure[cfile] = {p for (p,) in self.db.execute(
                'SELECT d.path FROM tu_dep d JOIN recipe r ON r.id = d.recipe WHERE r.source = ? OR r.physical = ?',
                (cfile, cfile))}
        return self._closure[cfile]

    def size_of(self, t):
        t = norm_type(t)
        if t.endswith('*'):
            return 4
        core = t.strip()
        for v in SCALAR.values():
            if v[0] == core:
                return v[1]
        return self.sizes.get(core)

    def member(self, record, path):
        """(offset, type) of member path `a.b[3].c` in RECORD, or None."""
        record = type_core(record)
        off = 0
        typ = record
        for part in re.findall(r'\.?([A-Za-z_]\w*)((?:\[\d+\])*)', path):
            name, idx = part
            rows = [m for m in self.members.get(typ, ()) if m[4] == 0 and m[3] == name]
            if not rows:
                return None
            moff, msize, mtype = rows[0][0], rows[0][1], rows[0][2]
            off += moff
            typ = mtype
            for k in re.findall(r'\[(\d+)\]', idx):
                m = re.match(r'(.*)\[(\d+)\]$', typ)
                if not m:
                    return None
                elem = m.group(1)
                es = self.size_of(elem)
                if not es:
                    return None
                off += int(k) * es
                typ = elem
            typ = type_core(typ) if not typ.endswith('*') else norm_type(typ)
        return off, norm_type(typ)

    def path_at(self, record, off, want):
        """GameState-style member path at byte OFF of RECORD whose type is WANT (normalized), or None."""
        record = type_core(record)
        want = norm_type(want)
        for moff, msize, mtype, path, depth in sorted(self.members.get(record, ()), key=lambda m: m[0]):
            if depth or not (moff <= off < moff + max(msize, 1)):
                continue
            m = re.match(r'(.*)\[(\d+)\]$', mtype)
            if m:
                elem = m.group(1).strip()
                es = self.size_of(elem)
                if not es:
                    continue
                k, rem = divmod(off - moff, es)
                sub = self._elem_path(elem, rem, want)
                if sub is not None:
                    return '%s[%d]%s' % (path, k, sub)
                continue
            sub = self._elem_path(mtype, off - moff, want)
            if sub is not None:
                return path + sub
        return None

    def _elem_path(self, typ, rem, want):
        nt = norm_type(typ)
        if rem == 0 and same_or_sign(nt, want):
            return ''
        core = type_core(typ)
        if core in self.members and not nt.endswith('*'):
            p = self.path_at(core, rem, want)
            if p is not None:
                return '.' + p
        m = re.match(r'(.*)\[(\d+)\]$', typ.strip())
        if m:
            es = self.size_of(m.group(1))
            if es:
                k, r2 = divmod(rem, es)
                sub = self._elem_path(m.group(1), r2, want)
                if sub is not None:
                    return '[%d]%s' % (k, sub)
        return None


# ---------------------------------------------------------------------------------------------- site parsing
def find_casts(masked_line):
    out = []
    for m in CAST.finditer(masked_line):
        out.append((m.start(), m.end(), m.group('type'), parse_int(m.group('lit'))))
    return out


def function_body(sc, name):
    for it in sc.items:
        if it.kind == 'def' and it.body and any(d.name == name for d in it.decls):
            return it
    return None


def site_form(masked, cs, ce):
    """Form of the cast at [cs, ce): ('deref', ...), ('arrow', ...), ('assign', local), ('other', '')."""
    j = cs - 1
    while j >= 0 and masked[j] in ' \t\n':
        j -= 1
    k = ce
    while k < len(masked) and masked[k] in ' \t\n':
        k += 1
    if j >= 0 and masked[j] == '*':
        i = j - 1
        while i >= 0 and masked[i] in ' \t\n':
            i -= 1
        if i < 0 or not (masked[i].isalnum() or masked[i] in '_)]'):
            return 'deref', j
    if j >= 0 and masked[j] == '(' and masked.startswith(')', k):
        k2 = k + 1
        while k2 < len(masked) and masked[k2] in ' \t\n':
            k2 += 1
        if masked.startswith('->', k2):
            return 'arrow', j
    if j >= 0 and masked[j] == '=' and (j == 0 or masked[j - 1] not in '=!<>+-*/%&|^') and \
            masked.startswith(';', k):
        i = j - 1
        while i >= 0 and masked[i] in ' \t\n':
            i -= 1
        e = i + 1
        while i >= 0 and (masked[i].isalnum() or masked[i] == '_'):
            i -= 1
        name = masked[i + 1:e]
        p = i
        while p >= 0 and masked[p] in ' \t\n':
            p -= 1
        if name and IDENT.fullmatch(name) and (p < 0 or masked[p] in ';{}*,' or masked[p].isalnum()):
            return 'assign', name
    return 'other', ''


def statement_bounds(masked, pos):
    """[start, end) of the statement holding pos (from after the previous ; { } to the next ;)."""
    s = max(masked.rfind(';', 0, pos), masked.rfind('{', 0, pos), masked.rfind('}', 0, pos)) + 1
    e = masked.find(';', pos) + 1
    return s, e


DECL_HEAD = re.compile(r'^\s*(?:register\s+)?(?:(?:const|volatile|struct|union|unsigned|signed)\s+)*'
                       r'[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)*\s*(\*+)\s*$')


def local_decl(masked, body_s, body_e, head_text, name):
    """(type, decl_start, decl_end, alone) of local NAME declared in the body (or a parameter): the statement
    `T *NAME;` / `T *NAME = ...;`; alone = the statement declares only NAME."""
    for m in re.finditer(r'(?<![\w$.>])%s(?![\w$])' % re.escape(name), masked[body_s:body_e]):
        p = body_s + m.start()
        s, e = statement_bounds(masked, p)
        head = masked[s:p]
        hm = DECL_HEAD.match(head)
        if hm:
            rest = masked[p + len(name):e]
            alone = not re.search(r',', rest.split('=')[0]) and ',' not in head
            spec = head.strip()
            spec = re.sub(r'^register\s+', '', spec)
            return spec.replace('*', '').strip() + ' ' + hm.group(1), s, e, alone
        return None
    m = re.search(r'([A-Za-z_][\w\s]*?)\s*(\*+)\s*%s\s*[,)]' % re.escape(name), head_text)
    if m:
        return m.group(1).strip() + ' ' + m.group(2), None, None, False
    return None


CONST_TOKENS = re.compile(r'^[\s0-9A-Fa-fxX+\-*/()<>%~|&^]*$')


def file_constants(text):
    """Integer constants a file defines itself: `#define NAME <const expr>` and enumerators `NAME = <expr>`."""
    consts = {}
    masked = cscan.mask(text) if text else ''
    for m in re.finditer(r'^\s*#\s*define\s+([A-Za-z_]\w*)[ \t]+([^\n]+)$', text or '', re.M):
        v = const_eval(m.group(2).split('/*')[0].split('//')[0], consts)
        if v is not None:
            consts[m.group(1)] = v
    for m in re.finditer(r'\benum\b[^{;]*\{([^}]*)\}', masked):
        nxt = 0
        for part in m.group(1).split(','):
            part = part.strip()
            if not part:
                continue
            mm = re.match(r'([A-Za-z_]\w*)\s*(?:=\s*(.+))?$', part, re.S)
            if not mm:
                break
            v = const_eval(mm.group(2), consts) if mm.group(2) else nxt
            if v is None:
                break
            consts[mm.group(1)] = v
            nxt = v + 1
    return consts


def const_eval(expr, consts=None, sizes=None):
    """Value of a C integer constant expression (numbers, file constants, sizeof(*local) given in SIZES), or
    None."""
    if expr is None:
        return None
    e = expr.strip()
    for k, v in (sizes or {}).items():
        e = re.sub(r'sizeof\s*\(\s*\*\s*%s\s*\)|sizeof\s*\*\s*%s(?![\w$])' % (re.escape(k), re.escape(k)),
                   '(%d)' % v, e)
    if consts:
        e = re.sub(r'(?<![\w$])([A-Za-z_]\w*)(?![\w$])',
                   lambda m: '(%d)' % consts[m.group(1)] if m.group(1) in consts else m.group(1), e)
    e = re.sub(r'(0[xX][0-9A-Fa-f]+|\d+)[uUlL]+', r'\1', e)
    if not e or re.search(r'[A-Za-z_]', re.sub(r'0[xX][0-9A-Fa-f]+', '0', e)) or not CONST_TOKENS.match(e):
        return None
    if '/' in e:
        # C division truncates toward zero; the page offsets here are exact multiples
        e = e.replace('/', '//')
    try:
        v = eval(e, {'__builtins__': {}}, {})  # noqa: S307 - digits and operators only (checked above)
    except Exception:
        return None
    return v if isinstance(v, int) else None


def match_close(m, i):
    """Index of the bracket closing the one at m[i] ('(' or '['), or -1."""
    op = m[i]
    cl = {'(': ')', '[': ']'}[op]
    depth = 0
    for k in range(i, len(m)):
        if m[k] == op:
            depth += 1
        elif m[k] == cl:
            depth -= 1
            if depth == 0:
                return k
    return -1


def match_open(m, i):
    """Index of the bracket opening the ')' or ']' at m[i], or -1."""
    cl = m[i]
    op = {')': '(', ']': '['}[cl]
    depth = 0
    for k in range(i, -1, -1):
        if m[k] == cl:
            depth += 1
        elif m[k] == op:
            depth -= 1
            if depth == 0:
                return k
    return -1


CAST_TEXT = re.compile(r'^\(\s*((?:(?:const|volatile|struct|union|unsigned|signed)\s+)*[A-Za-z_]\w*'
                       r'(?:\s+[A-Za-z_]\w*)*\s*\*+)\s*\)$')


def _back(m, i):
    while i >= 0 and m[i] in ' \t\n':
        i -= 1
    return i


def _fwd(m, i):
    while i < len(m) and m[i] in ' \t\n':
        i += 1
    return i


def _unary_star(m, i, lo):
    """m[i] == '*' is a unary dereference (not a multiplication)."""
    if i < lo or m[i] != '*':
        return False
    k = _back(m, i - 1)
    return k < lo or not (m[k].isalnum() or m[k] in '_)]')


def wrapped_use(masked, lo, p, q, consts, local_pointee, facts):
    """A use of the page local at [p, q) inside a cast: `*(T *)(page +- K)`, `((T *)(page +- K))->m`,
    `((T *)(page +- K))[K2]`, `*(T *)page`, `((T *)page)->m`, `((T *)page)[K]`.
    Returns ('use', start, end, off, type, False, None), ('escape', why) or None (not a cast-wrapped use)."""
    j = _back(masked, p - 1)
    if j < lo:
        return None
    off = 0
    if masked[j] == '(':
        close = match_close(masked, j)
        if close < 0:
            return None
        inner = masked[q:close].strip()
        if not inner:
            return None
        if inner[0] not in '+-' or inner.startswith(('->', '--', '++')):
            return None
        v = const_eval(inner[1:], consts)
        if v is None:
            return ('escape', 'page + a non-constant offset (%s)' % inner[:20])
        off = v if inner[0] == '+' else -v
        e_end = close + 1
        j2 = _back(masked, j - 1)
        if j2 < lo or masked[j2] != ')':
            return None
        co = match_open(masked, j2)
        if co < 0:
            return None
        cm = CAST_TEXT.match(masked[co:j2 + 1])
        if not cm:
            return None
        e_start = co
        nx = _fwd(masked, e_end)
        if masked.startswith(('[', '->', '.'), nx):
            return None
    elif masked[j] == ')':
        co = match_open(masked, j)
        if co < 0:
            return None
        cm = CAST_TEXT.match(masked[co:j + 1])
        if not cm:
            return None
        e_start, e_end = co, q
        nx = _fwd(masked, e_end)
        if masked.startswith(('[', '->', '.'), nx):
            return None             # the cast applies to the member/element (followed as usual)
    else:
        return None
    ctype = norm_type(cm.group(1))
    pointee = ctype[:-1].strip()
    b = _back(masked, e_start - 1)
    if _unary_star(masked, b, lo):
        a = _back(masked, b - 1)
        if a >= lo and masked[a] == '&':
            return ('escape', 'address of the dereferenced page')
        return ('use', b, e_end, off, pointee, False, None)
    if b >= lo and masked[b] == '(':
        c2 = match_close(masked, b)
        if c2 < 0 or masked[e_end:c2].strip():
            return ('escape', 'the cast page value is used (%s)' % masked[e_end:e_end + 12].strip())
        nx = _fwd(masked, c2 + 1)
        mm = MEMBER.match(masked, c2 + 1)
        if mm:
            end = mm.end()
            path = re.sub(r'\s+', '', mm.group(1))
            if masked[end:end + 1] == '[' or masked[end:end + 2] in ('->', '.'):
                return ('escape', 'member use continues past the member')
            r = facts.member(pointee, path)
            if r is None or '[' in r[1]:
                return ('escape', 'member %s of %s not resolved to a scalar' % (path, pointee))
            a = _back(masked, b - 1)
            if a >= lo and masked[a] == '&':
                return ('escape', 'address of a member of the page')
            return ('use', b, end, off + r[0], r[1], False, None)
        if masked.startswith('[', nx):
            ce = match_close(masked, nx)
            v = const_eval(masked[nx + 1:ce], consts)
            es = facts.size_of(pointee)
            if v is None or not es:
                return ('escape', 'the cast page is indexed by a non-constant')
            if masked[ce + 1:ce + 2] == '[' or masked[ce + 1:ce + 3] in ('->', '.'):
                return ('escape', 'indexed use continues past the element')
            a = _back(masked, b - 1)
            if a >= lo and masked[a] == '&':
                return ('escape', 'address of an element of the page')
            return ('use', b, ce + 1, off + v * es, pointee, False, None)
        b2 = _back(masked, b - 1)
        if _unary_star(masked, b2, lo):
            return ('use', b2, c2 + 1, off, pointee, False, None)
        return ('escape', 'the cast page value is used (%s)' % masked[c2 + 1:c2 + 12].strip())
    return ('escape', 'the cast page value is used (%s)' % masked[e_end:e_end + 12].strip())


INDEX = re.compile(r'\s*\[\s*\(?\s*(-?\s*' + NUM + r')\s*\)?\s*\]')
MEMBER = re.compile(r'\s*->\s*([A-Za-z_]\w*(?:\s*(?:\.\s*[A-Za-z_]\w*|\[\s*\d+\s*\]))*)')


def follow_local(masked, text, it, name, lit, facts, consts=None):
    """Every occurrence of local NAME in the function: ('set', s, e) for an assignment of the same literal,
    ('use', s, e, offset, type, addr_of) for a followed use, ('escape', why) otherwise."""
    bs, be = it.body
    decl = local_decl(masked, bs, be, masked[it.start:bs], name)
    if decl is None:
        return None, [('escape', 'no local declaration found')]
    ltype, ds, de, alone = decl
    pointee = norm_type(ltype)
    if not pointee.endswith('*'):
        return decl, [('escape', 'the local is not a pointer')]
    pointee = pointee[:-1].strip()
    out = []
    for m in re.finditer(r'(?<![\w$.>])%s(?![\w$])' % re.escape(name), masked[bs:be]):
        p = bs + m.start()
        q = p + len(name)
        s0, e0 = statement_bounds(masked, p)
        if masked[s0:p].strip() and DECL_HEAD.match(masked[s0:p]) and (ds is None or s0 != ds):
            out.append(('escape', 'declared in several blocks of the function'))
            continue
        if ds is not None and ds <= p < de and masked[ds:p].strip() and DECL_HEAD.match(masked[ds:p]):
            # the declaration itself; with an initializer, the initializer is the assignment
            rest = masked[q:de]
            if '=' in rest:
                rhs = rest.split('=', 1)[1].rstrip(';').strip()
                cs = [c for c in find_casts(rhs) if c[3] & 0xFFFFFFFF == lit & 0xFFFFFFFF and
                      rhs[c[1]:].strip() == '']
                out.append(('set', ds, de, 'init') if cs else ('escape', 'initialized with another value'))
            continue
        k = q
        while k < be and masked[k] in ' \t':
            k += 1
        if masked.startswith('=', k) and not masked.startswith('==', k):
            s, e = statement_bounds(masked, p)
            rhs = masked[k + 1:e - 1].strip()
            cs = [c for c in find_casts(rhs) if c[3] & 0xFFFFFFFF == lit & 0xFFFFFFFF and c[0] == 0 and
                  rhs[c[1]:].strip() == '']
            if cs and masked[s:p].strip() == '':
                out.append(('set', s, e, 'assign'))
            else:
                out.append(('escape', 'assigned another value'))
            continue
        w = wrapped_use(masked, bs, p, q, consts or {}, pointee, facts)
        if w is not None:
            out.append(w if w[0] == 'escape' else w + ('wrapped',))
            continue
        j = p - 1
        while j >= bs and masked[j] in ' \t':
            j -= 1
        addr_of = masked[j] == '&' and (j == bs or masked[j - 1] != '&')
        kq = _fwd(masked, q)
        if masked.startswith('[', kq) and not INDEX.match(masked, q):
            ce = match_close(masked, kq)
            es = facts.size_of(pointee)
            v = const_eval(masked[kq + 1:ce], consts or {}, {name: es} if es else None) if ce > 0 else None
            if v is None or not es:
                out.append(('escape', 'the page value itself is used (index %s)' % masked[kq:kq + 14].strip()))
                continue
            if masked[ce + 1:ce + 2] in ('[', '.') or masked[ce + 1:ce + 3] == '->':
                out.append(('escape', 'indexed use continues past the element'))
                continue
            out.append(('use', p, ce + 1, v * es, pointee, addr_of, j if addr_of else None, 'wrapped'))
            continue
        unary_star = masked[j] == '*' and not (masked[j - 1:j].strip() and (masked[j - 1].isalnum() or
                                                                          masked[j - 1] in '_)]'))
        im = INDEX.match(masked, q)
        mm = MEMBER.match(masked, q)
        if im:
            end = im.end()
            nxt = masked[end:end + 2]
            es = facts.size_of(pointee)
            if not es or nxt.startswith(('[', '.')) or nxt == '->':
                out.append(('escape', 'indexed use continues past the element'))
                continue
            off = parse_int(im.group(1)) * es
            out.append(('use', p, end, off, pointee, addr_of, j if addr_of else None))
        elif mm:
            end = mm.end()
            path = re.sub(r'\s+', '', mm.group(1))
            if masked[end:end + 1] == '[' or masked[end:end + 2] in ('->', '.'):
                out.append(('escape', 'member use continues past the member'))
                continue
            r = facts.member(pointee, path)
            if r is None:
                out.append(('escape', 'member %s of %s not in the code map' % (path, pointee)))
                continue
            off, mtype = r
            if mtype.endswith(']') or '[' in mtype:
                out.append(('escape', 'member %s is an array' % path))
                continue
            out.append(('use', p, end, off, mtype, addr_of, j if addr_of else None))
        elif unary_star:
            out.append(('use', j, q, 0, pointee, False, None))
        else:
            out.append(('escape', 'the page value itself is used (%s)' % masked[q:q + 12].split('\n')[0].strip()))
    return decl, out


# ---------------------------------------------------------------------------------------------- classify
SENTINEL_WHY = {
    1: 'sentinel: (T *)1 marks a result that is not a node', -1: 'sentinel: -1 marks an empty slot',
}


def region(v):
    v &= 0xFFFFFFFF
    if 0x1F800000 <= v < 0x1F800400:
        return 'scratch_pad'
    if GAME_STATE_LO <= v < GAME_STATE_HI:
        return 'game_state'
    if 0x80000000 <= v < 0x80010000:
        return 'kernel_ram'
    if 0x80010000 <= v < 0x80200000:
        return 'ram'
    if 0x80200000 <= v < 0x80800000:
        return 'devkit_ram'
    if 0xA0000000 <= v < 0xA0800000:
        return 'uncached_alias'
    return 'not_address'


def target_spelling(facts, addr, typ, file):
    """(class, spelling, name, decl_needed, blocker) for an access of type TYP at ADDR from FILE."""
    if GAME_STATE_LO <= addr < GAME_STATE_HI:
        path = facts.path_at('GameState', addr - GAME_STATE_LO, typ)
        if path is None:
            return 'hold', '', '', '', 'game-state block: no GameState member of type %s at +0x%X' % (
                typ, addr - GAME_STATE_LO)
        vis = facts.closure(file)
        if vis and 'include/shared/game_state.h' not in vis:
            return 'hold', '', '', '', 'game-state block: %s does not include shared/game_state.h (GAME_STATE)' % file
        return 'game_state_member', 'GAME_STATE->' + path, 'GAME_STATE', '', ''
    names = facts.names_at.get(addr, [])
    if len(names) > 1:
        return 'hold', '', '', '', 'several names at 0x%08X (%s): images disagree' % (addr, ', '.join(names))
    sym = 'D_%08X' % addr
    name = names[0] if names else sym
    if not names:
        inner = facts.containing(addr, typ, file)
        if not any(d[0].startswith('include/') for d in facts.decls.get(sym, ())):
            if inner is not None:
                return inner
        elif inner is not None and inner[0] == 'name_existing' and not re.fullmatch(r'D_[0-9A-F]{8}', inner[2]):
            # a D_<addr> declared inside a named object is an alias object (ruling 36): spell the member
            return inner
    miss = facts.missing_import(file, sym)
    if miss:
        return 'hold', '', name, '', miss
    decls = facts.decls.get(name, []) + (facts.decls.get(sym, []) if name != sym else [])
    if any(f == file for f, _, _ in decls):
        return 'hold', '', name, '', '%s is also declared in %s itself (hoist or drop that line first)' % (name, file)
    decls = [d for d in decls if d[0].startswith('include/')]
    if name != sym and any(d for d in facts.decls.get(name, []) if d[0].startswith('include/')):
        decls = [d for d in facts.decls.get(name, []) if d[0].startswith('include/')]
    want = norm_type(typ)
    types = {decl_type(t) for _, _, t in decls}
    if len(types) > 1:
        return 'hold', '', name, '', '%s is declared with several types (%s)' % (name, ' / '.join(sorted(types)))
    if types:
        have = next(iter(types))
        if have.endswith(']'):
            elem = re.sub(r'\s*\[[^\]]*\]$', '', have).strip()
            es = facts.size_of(elem)
            if compatible(elem, want) and es:
                # the access lies in element k of an array object at ADDR - k * size: only k = 0 here
                vis = facts.closure(file)
                inc = '#include "%s"' % decls[0][0][len('include/'):] \
                    if vis and not any(f in vis for f, _, _ in decls) else ''
                return 'name_existing', '%s[0]' % name, name, inc, ''
            return 'hold', '', name, '', '%s is declared as %s, the access is %s' % (name, have, want)
        vis = facts.closure(file)
        inc = ''
        if vis and not any(f in vis for f, _, _ in decls):
            inc = '#include "%s"' % decls[0][0][len('include/'):]
        if not compatible(have, want):
            path = facts.path_at(have, 0, want) if type_core(have) in facts.members and not have.endswith('*') \
                else None
            if path is not None:
                return 'name_existing', '%s.%s' % (name, path), name, inc, ''
            return 'hold', '', name, '', '%s is declared as %s, the access is %s' % (name, have, want)
        return 'name_existing', name, name, inc, ''
    inner = facts.containing(addr, want, file)
    if inner is not None:
        return inner
    if want == 'void *' or want.startswith('void'):
        return 'hold', '', name, '', 'no declaration of %s and the access is untyped (void)' % name
    ct = typ_c(typ)
    return 'new_named_object', name, name, 'extern %s%s%s;' % (ct, '' if ct.endswith('*') else ' ', name), ''


def decl_type(sig):
    """Normalized declared type of a code map data declaration signature (`u8[]`, `DevkitFlagState [3] *` for
    `DevkitFlagState *x[3]`)."""
    sig = ' '.join((sig or '').split())
    m = re.match(r'^(.*?)\s*(\[[^\]]*\])\s*(\**)$', sig)
    if m:
        return norm_type(m.group(1) + ' ' + m.group(3)) + '[]'
    return norm_type(sig)


SIGN_PAIRS = {frozenset(('s8', 'u8')), frozenset(('s16', 'u16')), frozenset(('s32', 'u32'))}


def sign_fold(t):
    t = norm_type(t)
    return {'u8': 's8', 'u16': 's16', 'u32': 's32'}.get(t, t)


def same_or_sign(a, b):
    """The same type, or integer scalars of one width differing only in signedness (C converts them without a
    cast; the unit compare decides whether the code is the same)."""
    a, b = norm_type(a), norm_type(b)
    return a == b or frozenset((a, b)) in SIGN_PAIRS


def compatible(have, want):
    """An access of type WANT spelled by an object of type HAVE needs no cast: the same type (or a scalar of the
    other signedness), or a void pointer against any object pointer (C converts void * implicitly)."""
    have, want = norm_type(have), norm_type(want)
    if same_or_sign(have, want):
        return True
    # a void * view of the slot feeds a destination the cast hid: only a void * object may stand for it
    return have == 'void *' and want.endswith('*')


def typ_c(t):
    t = norm_type(t)
    return t.replace(' *', ' *').strip()


def folder_header(root, cfile, text):
    """The folder header the .c file includes: include/<dir>.h, else include/<dir>/<last>.h."""
    rel = Path(cfile).relative_to('src').parent
    incs = re.findall(r'^\s*#\s*include\s+"([^"]+)"', text, re.M)
    cands = []
    p = rel
    while str(p) not in ('.', ''):
        cands += [str(p) + '.h', str(p / p.name) + '.h']
        p = p.parent
    for c in cands:
        if c in incs and (Path(root) / 'include' / c).is_file():
            return 'include/' + c
    return None


def resident_files(root):
    """The files of the executable's rows, in whatever folder they stand."""
    read = lambda name: list(map(json.loads, (Path(root) / name).read_text().splitlines())) if (Path(root) / name).is_file() else []
    return ({r['path'] for r in read('ledger/layout.jsonl') if r['id'].startswith('slus/')} |
            {r['new'] for r in read('ledger/tu_layout.jsonl') if r['old'].startswith('src/slus/')})


def classify(root, census, out, db_path=DEFAULT_DB):
    root = Path(root)
    resident = resident_files(root)
    facts = Facts(root, db_path)
    rows = [r for r in read_tsv(census) if r.get('census_sub') == 'constant_address' and r['state'] == 'NOT'
            and r['class'] in FIXED_ADDRESS_CLASSES]
    by_line = collections.Counter()
    sites = []
    texts, scans = {}, {}
    for r in rows:
        f = r['file']
        if f not in texts:
            texts[f] = (root / f).read_text(errors='surrogateescape') if (root / f).is_file() else None
        text = texts[f]
        s = dict(file=f, function=r['function'], line=int(r['line']), census_class=r['class'],
                 target_type=r['target'], operand_type=r['operand_type'], folder=folder_of(f))
        k = by_line[(f, r['line'])]
        by_line[(f, r['line'])] += 1
        sites.append(s)
        if text is None:
            s.update(cls='hold', blocker='file missing at classify', confidence='')
            continue
        if f not in scans:
            scans[f] = cscan.scan(text)
        sc = scans[f]
        lines = text.split('\n')
        lstart = sum(len(l) + 1 for l in lines[:s['line'] - 1])
        mline = sc.masked[lstart:lstart + len(lines[s['line'] - 1])]
        casts = [c for c in find_casts(mline) if ' '.join(c[2].split()) == ' '.join(s['target_type'].split())
                 or norm_type(c[2]) == norm_type(s['target_type'])] or find_casts(mline)
        s['site_text'] = lines[s['line'] - 1].strip()
        s['blob'] = blob_hash(text.encode('utf-8', 'surrogateescape'))
        if not casts:
            s.update(cls='hold', blocker='no literal cast found on the line (macro or split line)', literal='')
            continue
        cs, ce, ctype, lit = casts[min(k, len(casts) - 1)]
        cs += lstart
        ce += lstart
        s.update(literal='0x%08X' % (lit & 0xFFFFFFFF) if lit >= 0 or lit < -0x10000 else str(lit),
                 lit=lit, cast_type=' '.join(ctype.split()), cast_span=(cs, ce), region=region(lit))
        form, info = site_form(sc.masked, cs, ce)
        s['form'] = form
        it = next((i for i in sc.items if i.kind == 'def' and i.body and i.body[0] <= cs < i.body[1]), None)
        s['_it'] = it
        if r['class'] == 'hardware_address_generated_view':
            s.update(cls='hold', blocker='scratch-pad generated view: fold the view')
            continue
        if r['class'] == 'integer_literal_as_pointer' or (r['class'] == 'constant_address_unread' and
                                                          region(lit) == 'not_address'):
            why = SENTINEL_WHY.get(lit) or (
                'negative or fixed-point value stored in a pointer slot' if lit < 0 or lit >= 0xF0000000 else
                'small integer stored in a pointer slot (%s)' % s['literal'] if lit < 0x10000 else
                'not a RAM address (%s): a value, colour or sentinel' % s['literal'])
            s.update(cls='sentinel_value', blocker=why)
            continue
        if region(lit) == 'not_address' or region(lit) == 'kernel_ram':
            s.update(cls='sentinel_value', blocker='not a game RAM address (%s)' % s['literal'])
            continue
        if f in resident:
            s.update(cls='hold', blocker='SLUS unit: a new symbol needs config/slus_006.14.c_syms.txt')
            continue
        if it is None:
            s.update(cls='hold', blocker='not inside a function body')
            continue
        if form == 'deref':
            star = info
            s['uses'] = [dict(start=star, end=ce, off=0, type=norm_type(ctype)[:-1].strip(), addr_of=False)]
        elif form == 'arrow':
            op = info
            close = sc.masked.find(')', ce)
            mm = MEMBER.match(sc.masked, close + 1)
            if not mm:
                s.update(cls='hold', blocker='member access not parsed')
                continue
            end = mm.end()
            path = re.sub(r'\s+', '', mm.group(1))
            r2 = facts.member(norm_type(ctype)[:-1].strip(), path)
            if r2 is None or '[' in r2[1] or sc.masked[end:end + 1] == '[' or sc.masked[end:end + 2] in ('->', '.'):
                s.update(cls='hold', blocker='member path %s not resolved to a scalar' % path)
                continue
            j = op - 1
            while j >= 0 and sc.masked[j] in ' \t':
                j -= 1
            addr_of = sc.masked[j] == '&'
            s['uses'] = [dict(start=j if addr_of else op, end=end, off=r2[0], type=r2[1], addr_of=addr_of)]
        elif form == 'assign':
            s['local'] = info
        else:
            s.update(cls='hold', blocker='the literal is an operand of a larger expression (argument, arithmetic, '
                                         'initializer or member store): name by hand')
            continue
    # ---- page locals: one group per (file, function, local)
    locals_ = collections.defaultdict(list)
    consts_of = {}
    for s in sites:
        if s.get('form') == 'assign' and 'cls' not in s:
            locals_[(s['file'], s['function'], s['local'])].append(s)
    for (f, fn, name), ss in locals_.items():
        sc = scans[f]
        lits = {x['lit'] & 0xFFFFFFFF for x in ss}
        it = ss[0]['_it']
        if len(lits) != 1:
            for x in ss:
                x.update(cls='keep_literal_bytes', blocker='the local holds several page literals')
            continue
        lit = ss[0]['lit']
        if f not in consts_of:
            consts_of[f] = file_constants(texts[f])
        decl, occ = follow_local(sc.masked, texts[f], it, name, lit, facts, consts_of[f])
        esc = [o[1] for o in occ if o[0] == 'escape']
        sets = [o for o in occ if o[0] == 'set']
        for x in ss:
            x['page_uses'] = str(len([o for o in occ if o[0] != 'set']))
        uses = [o for o in occ if o[0] == 'use']
        census_sets = {x['line'] for x in ss}
        set_lines = {sc.line_of(o[1] + len(sc.masked[o[1]:o[2]]) - len(sc.masked[o[1]:o[2]].lstrip()))
                     for o in sets}
        if esc:
            for x in ss:
                x.update(cls='keep_literal_bytes', blocker='integer page pointer: %s' % ' '.join(esc[0].split()))
            continue
        if not uses:
            if not census_sets <= set_lines:
                for x in ss:
                    x.update(cls='hold', blocker='page local with no followed use, and a census site is not one '
                                                 'of its assignments')
                continue
            for x in ss:
                x.update(cls='dead_store', blocker='', confidence='high', targets=[], sets=[(o[1], o[2]) for o in sets],
                         decl=decl)
            continue
        if not census_sets <= set_lines:
            for x in ss:
                x.update(cls='hold', blocker='a census site is not one of the local\'s assignments')
            continue
        for x in ss:
            x['uses'] = [dict(start=o[1], end=o[2], off=o[3], type=o[4], addr_of=o[5], wrapped=len(o) > 7)
                         for o in uses]
            x['sets'] = [(o[1], o[2]) for o in sets]
            x['decl'] = decl
            x['_extra_sets'] = len(sets) - len(ss)
    # ---- targets per site
    for s in sites:
        if s.get('cls') == 'dead_store' or 'cls' in s or 'uses' not in s:
            continue
        tg = []
        bad = None
        for u in s['uses']:
            a = (s['lit'] + u['off']) & 0xFFFFFFFF
            facts.last_needs = []
            cls, spell, name, decl_needed, blocker = target_spelling(facts, a, u['type'], s['file'])
            needs = list(facts.last_needs)
            if not blocker and cls == 'new_named_object' and u.get('wrapped'):
                blocker = 'page + K reaches 0x%08X (%s): no named object or member there (run-2 scope names ' \
                          'existing objects only)' % (a, u['type'])
            if blocker:
                bad = blocker
                break
            inc = decl_needed if decl_needed.startswith('#include') else ''
            tg.append(dict(addr=a, type=u['type'], cls=cls, spelling=('&' if u['addr_of'] else '') + spell,
                           name=name, decl='' if inc else decl_needed, inc=inc, start=u['start'], end=u['end'],
                           imports=needs))
        if bad:
            s.update(cls='hold', blocker=bad)
            continue
        s['targets'] = tg
    # ---- sites a BYTES trial already settled (bytes_trials.tsv: same file, routine and statement text)
    trials = collections.defaultdict(list)
    if BYTES_TRIALS.is_file():
        for t in read_tsv(BYTES_TRIALS):
            trials[(t['file'], t['routine'])].append(t)
    else:
        print('fixed_address classify: no BYTES trial ledger at %s (set FIXED_ADDRESS_BYTES_TRIALS); no site is marked as already '
              'trialled' % BYTES_TRIALS, file=sys.stderr)
    for s in sites:
        if 'targets' not in s and s.get('cls') not in (None, 'keep_literal_bytes', 'hold'):
            continue
        code = re.sub(r'\s+', '', re.sub(r'/\*.*?\*/', '', s.get('site_text', '')))
        hit = [t for t in trials.get((s['file'], s['function']), ()) if re.sub(r'\s+', '', t['site_text']) == code]
        if hit:
            s.pop('targets', None)
            s.update(cls='keep_literal_bytes', blocker='already trialled: %s %s (%s)' % (
                hit[0]['unit_result'], hit[0]['trial_id'], hit[0]['plain_spelling'][:60]), trialled='1')
    # ---- a page local reaching several new objects views one record: name the record, not its words
    for s in sites:
        new_addrs = {t['addr'] for t in s.get('targets', ()) if t['cls'] == 'new_named_object'}
        if len(new_addrs) > 1:
            s.update(cls='hold', blocker='the page local reaches %d unnamed words (one record): name the record '
                                         'by hand' % len(new_addrs))
            del s['targets']
    # ---- one object per address across the tree: every access type agrees
    types_at = collections.defaultdict(set)
    for s in sites:
        for t in s.get('targets', ()):
            types_at[t['addr']].add(t['type'])
    for s in sites:
        if 'targets' not in s or s.get('cls') == 'dead_store':
            continue
        clash = [t for t in s['targets'] if len({sign_fold(x) for x in types_at[t['addr']]} - {'void *'}) > 1 and
                 t['cls'] != 'game_state_member']
        if clash:
            t = clash[0]
            s.update(cls='hold', blocker='readers disagree on the object type at 0x%08X (%s)' % (
                t['addr'], '/'.join(sorted(types_at[t['addr']]))))
            del s['targets']
            continue
        s['header'] = ''
        if s.get('cls') == 'dead_store':
            continue
        kinds = {t['cls'] for t in s['targets']}
        s['cls'] = 'game_state_member' if kinds == {'game_state_member'} else \
            'new_named_object' if 'new_named_object' in kinds else 'name_existing' if 'name_existing' in kinds \
            else 'game_state_member'
        s['blocker'] = ''
    # a page local whose sites split between classes: all held
    by_local = collections.defaultdict(list)
    for s in sites:
        if s.get('local'):
            by_local[(s['file'], s['function'], s['local'])].append(s)
    for ss in by_local.values():
        if len({'targets' in x for x in ss}) > 1:
            for x in ss:
                if 'targets' in x:
                    del x['targets']
                x.update(cls='hold', blocker='a sibling assignment of the page local is held')
    # ---- a new object is declared once: in a folder header every user's TU includes
    users = collections.defaultdict(set)
    for s in sites:
        for t in s.get('targets', ()):
            if t['decl']:
                users[t['addr']].add(s['file'])
    home = {}
    for a, files in users.items():
        cands = []
        for f in sorted(files):
            h = folder_header(root, f, texts[f])
            if h and h not in cands:
                cands.append(h)
        ok = [h for h in cands if all(h in facts.closure(f) or h == folder_header(root, f, texts[f]) for f in files)]
        home[a] = ok[0] if ok else None
    for s in sites:
        if 'targets' not in s or s.get('cls') == 'dead_store':
            continue
        hs = {home[t['addr']] for t in s['targets'] if t['decl']}
        if None in hs:
            s.update(cls='hold', blocker='no folder header that every user of the new object includes')
            del s['targets']
            continue
        s['header'] = ','.join(sorted(hs))
        for t in s['targets']:
            if t['decl']:
                t['header'] = home[t['addr']]
    # ---- groups: union of sites sharing a target address or a page local
    parent = list(range(len(sites)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i
    first = {}
    for i, s in enumerate(sites):
        keys = ['A%08X' % t['addr'] for t in s.get('targets', ()) if t['cls'] != 'game_state_member']
        if s.get('local') and 'targets' in s:
            keys.append('L%s|%s|%s' % (s['file'], s['function'], s['local']))
        if 'targets' in s and not keys:
            keys.append('S%d' % i)
        for kk in keys:
            if kk in first:
                parent[find(i)] = find(first[kk])
            else:
                first[kk] = i
    gid = {}
    for i, s in enumerate(sites):
        if 'targets' in s:
            r = find(i)
            gid.setdefault(r, 'g%03d' % (len(gid) + 1))
            s['group'] = gid[r]
            addrs = sorted({t['addr'] for t in s['targets']})
            s['addresses'] = ','.join('0x%08X' % a for a in addrs)
            s['spellings'] = ' | '.join(sorted({'%s@0x%08X' % (t['spelling'], t['addr']) for t in s['targets']}))
            s['new_decls'] = ' | '.join(sorted({t['decl'] for t in s['targets'] if t['decl']}))
            s['confidence'] = 'high' if s['cls'] in ('game_state_member', 'dead_store') else 'medium'
        else:
            s.setdefault('confidence', '')
    # merged TU: same commit refreshes layout_inline (apply); record it
    for s in sites:
        s['merged_tu'] = '1' if s['file'] in facts.merged else ''
        s['images'] = ','.join(sorted(facts.images.get(s['file'], ())))[:200]
    out.mkdir(parents=True, exist_ok=True)
    fields = ['group', 'file', 'function', 'line', 'census_class', 'folder', 'cls', 'confidence', 'blocker',
              'form', 'literal', 'cast_type', 'local', 'addresses', 'spellings', 'new_decls', 'header',
              'merged_tu', 'images', 'site_text', 'blob', 'page_uses']
    write_tsv(out / 'worklist.tsv', sites, fields)
    # plan (json): edits per group, consumed by apply
    plan = collections.defaultdict(lambda: dict(files={}, decls={}, sites=[]))
    for s in sites:
        if 'group' not in s:
            continue
        g = plan[s['group']]
        g['sites'].append(dict(file=s['file'], line=s['line'], site_text=s['site_text'], cls=s['cls']))
        f = g['files'].setdefault(s['file'], dict(blob=s['blob'], edits=[], merged=s['merged_tu'] == '1'))
        for t in s['targets']:
            e = [t['start'], t['end'], t['spelling']]
            if e not in f['edits']:
                f['edits'].append(e)
            if t.get('inc'):
                pos = include_pos(texts[s['file']])
                e = [pos, pos, t['inc'] + '\n']
                if e not in f['edits']:
                    f['edits'].append(e)
            if t['decl']:
                g['decls'].setdefault(t['header'], [])
                if t['decl'] not in g['decls'][t['header']]:
                    g['decls'][t['header']].append(t['decl'])
        for a, b in s.get('sets', ()):
            e = [a, b, None]
            if e not in f['edits']:
                f['edits'].append(e)
        d = s.get('decl')
        if d and d[1] is not None:
            e = [d[1], d[2], None, 'decl', bool(d[3]), s['local']]
            if not any(x[:2] == e[:2] for x in f['edits']):
                f['edits'].append(e)
    for gname, g in plan.items():
        need = sorted({(mod, sym) for s in sites if s.get('group') == gname for t in s.get('targets', ())
                       for mod, sym in t.get('imports', ())})
        g['imports'] = [dict(module=mod, row=facts.import_template(sym)) for mod, sym in need]
    (out / 'plan.json').write_text(json.dumps(plan, indent=1, sort_keys=True))
    return sites


# ---------------------------------------------------------------------------------------------- apply
def include_pos(text):
    """Offset just after the last top-of-file #include line."""
    last = None
    for m in re.finditer(r'^[ \t]*#[ \t]*include[^\n]*\n', text, re.M):
        last = m
    return last.end() if last else 0


def add_import_rows(root, rows):
    """Write each (module, runtime row) into config/overlays/modules.json and the row's evidence file
    (runtime_views); returns the paths changed. Rows already present are left alone."""
    root = Path(root)
    mp = root / 'config/overlays/modules.json'
    doc = json.loads(mp.read_text())
    changed = set()
    for r in rows:
        mod = next(m for m in doc['modules'] if m['key'] == r['module'])
        # the template row as modules.json holds it (key order kept), with this module's evidence + declaration
        tmpl = next((i for m in doc['modules'] for i in m.get('imports', []) if i['symbol'] == r['row']['symbol']
                     and i.get('kind') == 'runtime_data'), r['row'])
        row = {k: r['row'].get(k, v) for k, v in tmpl.items()}
        ev = 'docs/evidence/%s.imports.json' % mod['key']
        if ev not in mod.get('review_inputs', []):
            raise ValueError('module %s has no fingerprinted import evidence %s' % (mod['key'], ev))
        row['evidence'] = ev
        if any(i['symbol'] == row['symbol'] for i in mod.get('imports', [])):
            continue
        imps = mod.setdefault('imports', [])
        # insert before the first row whose symbol sorts after it; the existing order is left as it is
        at = next((k for k, i in enumerate(imps) if i['symbol'] > row['symbol']), len(imps))
        imps.insert(at, row)
        ep = root / ev
        e = json.loads(ep.read_text())
        rv = e.setdefault('runtime_views', {})
        was_sorted = list(rv) == sorted(rv)
        rv[row['symbol']] = row
        if was_sorted:
            e['runtime_views'] = dict(sorted(rv.items()))
        ep.write_text(json.dumps(e, indent=2) + '\n')
        changed |= {'config/overlays/modules.json', ev}
    if changed:
        mp.write_text(json.dumps(doc, indent=2) + '\n')
        # every placed copy of a module carries the module's import inventory (same symbols, same order; a
        # resident runtime object binds to the same address in every image)
        pp = root / 'config/overlays/module_placements.json'
        if pp.is_file():
            pdoc = json.loads(pp.read_text())
            mods = {m['key']: m for m in doc['modules']}
            hit = False
            for pl in pdoc.get('placements', []):
                m = mods.get(pl.get('module'))
                if m is None or not any(r['module'] == m['key'] for r in rows):
                    continue
                have = {i['symbol'] for i in pl.get('imports', [])}
                for k, imp in enumerate(m['imports']):
                    if imp['symbol'] not in have and imp.get('kind') == 'runtime_data':
                        pl['imports'].insert(k, dict(imp))
                        hit = True
            if hit:
                pp.write_text(json.dumps(pdoc, indent=1) + '\n')
                changed.add('config/overlays/module_placements.json')
    return sorted(changed)


def remove_statement(text, s, e):
    """Remove the statement [s, e) and, when it is alone on its lines, the whole line(s). Comments in front of the
    statement (inside the span, which starts after the previous statement) are kept."""
    while s < e:
        if text[s] in ' \t\n':
            s += 1
        elif text.startswith('/*', s) and text.find('*/', s) >= 0:
            s = text.find('*/', s) + 2
        elif text.startswith('//', s):
            s = text.find('\n', s) + 1 or e
        else:
            break
    ls = text.rfind('\n', 0, s) + 1
    le = text.find('\n', e)
    le = len(text) if le < 0 else le
    if text[ls:s].strip() == '' and text[e:le].strip() == '':
        return text[:ls] + text[le + 1:]
    return text[:s] + text[e:]


def apply_file(text, edits, local_name):
    """Apply span edits (spelling replacements and statement removals) from the end; the local's declaration is
    removed only when no other occurrence of the local remains in the file's function (checked after)."""
    for e in sorted(edits, key=lambda x: -x[0]):
        s, t = e[0], e[1]
        if len(e) > 3 and e[3] == 'decl':
            continue
        if e[2] is None:
            text = remove_statement(text, s, t)
        else:
            text = text[:s] + e[2] + text[t:]
            # `(NAME)` -> NAME when the parentheses only wrapped the cast expression (not a call's)
            a, b = s - 1, s + len(e[2])
            while a >= 0 and text[a] in ' \t':
                a -= 1
            while b < len(text) and text[b] in ' \t':
                b += 1
            p = a - 1
            while p >= 0 and text[p] in ' \t':
                p -= 1
            if a >= 0 and text[a] == '(' and b < len(text) and text[b] == ')' and \
                    re.fullmatch(r'&?[A-Za-z_][\w.\[\]>-]*', e[2]) and \
                    not (p >= 0 and (text[p].isalnum() or text[p] in '_)]')):
                text = text[:a] + e[2] + text[b + 1:]
    return text


def header_insert(text, decl):
    """Insert DECL at file scope after the header's last address-named declaration (else its last file-scope
    declaration, else before the closing guard #endif)."""
    name = decl.rstrip(';').split()[-1].lstrip('*')
    if re.search(r'(?<![\w$])%s(?![\w$])' % re.escape(name), cscan.mask(text)):
        return None
    sc = cscan.scan(text)
    guard = 1 if re.match(r'\s*#\s*ifndef\b', cscan.mask(text)) else 0
    top = [it for it in sc.items if it.kind == 'decl' and it.cond_depth <= guard and 'extern' in it.storage]
    addr = [it for it in top if any(re.fullmatch(r'D_[0-9A-F]{8}', d.name) for d in it.decls)]
    it = (addr or top or [None])[-1]
    if it is not None:
        le = text.find('\n', it.end)
        le = len(text) if le < 0 else le + 1
        return text[:le] + decl + '\n' + text[le:]
    if guard:
        k = text.rstrip().rfind('#endif')
        if k >= 0:
            return text[:k] + decl + '\n\n' + text[k:]
    return text.rstrip('\n') + '\n' + decl + '\n'


def plan_group_edits(root, g, done=None, orig_dir=None, dry_run=False):
    """{path: new text} for one group, or (None, why).  DONE: {path: [edits of the groups this run already
    committed]}; a file several groups share is rebuilt from its classify-time text with all their edits (the
    spans never overlap), after checking the file is exactly what those groups made of it."""
    done = done if done is not None else {}
    new = {}
    for f, fe in sorted(g['files'].items()):
        p = root / f
        if not p.is_file():
            return None, 'drift: missing %s' % f
        raw = p.read_bytes()
        text = raw.decode('utf-8', 'surrogateescape')
        if done.get(f):
            orig = Path(orig_dir or '/nonexistent') / f
            if not orig.is_file():
                return None, 'drift: changed %s' % f
            text = orig.read_text(errors='surrogateescape')
            if blob_hash(text.encode('utf-8', 'surrogateescape')) != fe['blob']:
                return None, 'drift: changed %s' % f
            if not dry_run and blob_hash(raw) != blob_hash(_rebuild(text, done[f]).encode('utf-8', 'surrogateescape')):
                return None, 'drift: changed %s' % f
        elif blob_hash(raw) != fe['blob']:
            return None, 'drift: changed %s' % f
        edits = list(done.get(f, [])) + [e for e in fe['edits']]
        decl_edits = [e for e in edits if len(e) > 3 and e[3] == 'decl']
        t2 = _rebuild(text, edits)
        new[f] = t2
    for h, decls in sorted(g['decls'].items()):
        p = root / h
        text = new.get(h) or p.read_text(errors='surrogateescape')
        for d in decls:
            t2 = header_insert(text, d)
            if t2 is None:
                return None, 'header %s already names %s' % (h, d)
            text = t2
        new[h] = text
    return new, ''


def _rebuild(text, edits):
    """TEXT with span EDITS applied, then each removed page local's declaration dropped when nothing else in
    the file uses it."""
    decl_edits = [e for e in edits if len(e) > 3 and e[3] == 'decl']
    t2 = apply_file(text, edits, None)
    for d in decl_edits:
        if True:
            s, e, _, _, alone, name = d
            # the local is gone from the function when no occurrence remains outside its declaration
            m = cscan.mask(t2)
            occ = [x.start() for x in re.finditer(r'(?<![\w$.>])%s(?![\w$])' % re.escape(name), m)]
            # locate the declaration statement again in the edited text (its text is unchanged)
            dtext = text[s:e]
            k = t2.find(dtext)
            if k < 0:
                continue          # an init declaration was removed with the assignments
            others = [o for o in occ if not (k <= o < k + len(dtext))]
            if not others and alone:
                t2 = remove_statement(t2, k, k + len(dtext))
    return t2


def apply(root, worklist_dir, out, dry_run=False, exclude=(), only=(), groups=None, limit=None, on_drift='stop',
          drop=frozenset()):
    root = Path(root)
    plan = json.loads((Path(worklist_dir) / 'plan.json').read_text())
    prior = {c['group'] for c in read_tsv(out / 'commits.tsv')} if (out / 'commits.tsv').is_file() else set()
    refused = {r['group'] for r in read_tsv(out / 'refused.tsv')} if (out / 'refused.tsv').is_file() else set()
    commits, skipped = [], []
    done = {}             # file -> edits of the groups this run committed (the file rebuilt from out/orig)
    n = 0
    import difflib
    for gname in sorted(plan):
        g = plan[gname]
        if groups and gname not in groups:
            continue
        if gname in prior or gname in refused:
            continue
        if drop and set(g['files']) & drop:
            # refused units of an earlier round: the group keeps its other files (no new declaration involved)
            if g['decls']:
                skipped.append(dict(group=gname, reason='a refused file shares a new declaration'))
                continue
            g = dict(g, files={f: v for f, v in g['files'].items() if f not in drop},
                     sites=[s for s in g['sites'] if s['file'] not in drop])
            if not g['files']:
                skipped.append(dict(group=gname, reason='every file refused earlier (--drop-files)'))
                continue
        files = sorted(g['files'])
        if exclude and any(f in exclude for f in files):
            skipped.append(dict(group=gname, reason='excluded file'))
            continue
        if only and not all(in_globs(f, only) for f in files):
            skipped.append(dict(group=gname, reason='outside --only-folders'))
            continue
        # drift: blob hash and the site text at its line
        drift = None
        for s in g['sites']:
            p = root / s['file'] if s['file'] not in done else out / 'orig' / s['file']
            if not p.is_file():
                drift = 'missing %s' % s['file']
                break
            lines = p.read_text(errors='surrogateescape').split('\n')
            if len(lines) < s['line'] or lines[s['line'] - 1].strip() != s['site_text']:
                drift = 'site text changed at %s:%d' % (s['file'], s['line'])
                break
        new, why = (None, drift) if drift else plan_group_edits(root, g, done, out / 'orig', dry_run)
        if new is None:
            skipped.append(dict(group=gname, reason=why))
            if why.startswith(('drift', 'missing', 'site text')) and on_drift == 'stop':
                write_tsv(out / 'apply_skipped.tsv', skipped, ['group', 'reason'])
                print('fixed_address apply: drift at %s (%s): stopping' % (gname, why), file=sys.stderr)
                return 3, commits, skipped
            continue
        cls = sorted({s['cls'] for s in g['sites']})
        n += 1
        for f, fe in g['files'].items():
            o = out / 'orig' / f
            if f not in done:
                o.parent.mkdir(parents=True, exist_ok=True)
                o.write_bytes((root / f).read_bytes())
            done[f] = done.get(f, []) + fe['edits']
        if dry_run:
            with open(out / 'apply_dry_run.patch', 'a') as fh:
                for f, t in sorted(new.items()):
                    old = (root / f).read_text(errors='surrogateescape')
                    if f in done and len(done[f]) > len(g['files'].get(f, {}).get('edits', [])):
                        old = _rebuild((out / 'orig' / f).read_text(errors='surrogateescape'),
                                       done[f][:-len(g['files'][f]['edits'])])
                    fh.writelines(difflib.unified_diff(old.splitlines(True), t.splitlines(True), 'a/' + f, 'b/' + f))
            commits.append(dict(group=gname, commit='(dry-run)', files=','.join(sorted(new)), cls='/'.join(cls),
                                sites=len(g['sites'])))
        else:
            for f, t in new.items():
                (root / f).write_bytes(t.encode('utf-8', 'surrogateescape'))
            git(root, 'add', '--', *sorted(new))
            imp = add_import_rows(root, g.get('imports', []))
            if imp:
                git(root, 'add', '--', *imp)
            if set(new) & merged_tus(root):
                subprocess.run([sys.executable, 'tools/typing/refresh_layout_inline.py', '--root', '.', '--base',
                                'HEAD'], cwd=root, check=True, capture_output=True)
                git(root, 'add', '--', 'ledger/layout_inline.jsonl')
            spell = sorted({e[2] for fe in g['files'].values() for e in fe['edits']
                            if e[2] and not e[2].startswith('#include')}) or ['dead page store removed']
            if g.get('imports'):
                spell.append('with %d module import row%s' % (len(g['imports']), 's' * (len(g['imports']) > 1)))
            folder = sorted({folder_of(f) for f in files})
            msg = 'spell %d fixed-address cast site%s by target (%s; %s)' % (
                len(g['sites']), '' if len(g['sites']) == 1 else 's', ', '.join(spell)[:120], '/'.join(folder))
            git(root, '-c', 'user.name=r', '-c', 'user.email=r@invalid', 'commit', '-q', '-m', msg,
                '--author', 'r <r@invalid>')
            sha = git(root, 'rev-parse', 'HEAD').strip()
            commits.append(dict(group=gname, commit=sha, files=','.join(sorted(new)), cls='/'.join(cls),
                                sites=len(g['sites']), spellings=', '.join(spell)))
        if limit and n >= limit:
            break
    old = read_tsv(out / 'commits.tsv') if (out / 'commits.tsv').is_file() and not dry_run else []
    write_tsv(out / ('commits_dry_run.tsv' if dry_run else 'commits.tsv'), old + commits,
              ['group', 'commit', 'files', 'cls', 'sites', 'spellings'])
    write_tsv(out / 'apply_skipped.tsv', skipped, ['group', 'reason'])
    return 0, commits, skipped


def merged_tus(root):
    path = Path(root) / 'ledger/layout_inline.jsonl'
    if not path.is_file():
        return set()
    return {json.loads(l)['tu_new'] for l in path.read_text().splitlines() if l.strip()}


# ---------------------------------------------------------------------------------------------- keep rule
def load_symbols(root):
    """symbol -> address: D_<ADDR>[_tag] by its spelling, a semantic name by its unique config/names.tsv row."""
    by = collections.defaultdict(set)
    for line in (Path(root) / 'config/names.tsv').read_text(errors='replace').splitlines():
        c = line.split('\t')
        if len(c) > 2 and c[0].startswith('0x') and c[2]:
            by[c[2]].add(int(c[0], 16))
    return by


def resolve(sym, names):
    m = re.fullmatch(r'(?:D|func)_([0-9A-Fa-f]{8})(?:_\w+)?', sym)
    if m:
        return int(m.group(1), 16)
    a = names.get(sym)
    if a and len(a) == 1:
        return next(iter(a))
    return None


EXPR = r'([A-Za-z_.$][\w.$]*)\s*((?:[-+]\s*(?:0x[0-9A-Fa-f]+|\d+))*)'


def _addend(s):
    return sum(parse_int(x) for x in re.findall(r'[-+]\s*(?:0x[0-9A-Fa-f]+|\d+)', s or '')) if s else 0


def normalise(line, names):
    """A canonical assembly line with every address spelling replaced by its value: %hi(E) -> hi16(value),
    %lo(E) -> lo16(value), a load/store/la operand E or an absolute integer address -> @(value), `li $r,N`
    with a zero low half -> `lui $r,N>>16`.  Returns (text, number of address operands seen)."""
    code = line.split('#', 1)[0].rstrip()
    seen = [0]

    def val(sym, add):
        a = resolve(sym, names)
        if a is None:
            raise ValueError('unresolved symbol %s' % sym)
        seen[0] += 1
        return (a + _addend(add)) & 0xFFFFFFFF

    def hi(m):
        v = val(m.group(2), m.group(3))
        return str(((v + 0x8000) >> 16) & 0xFFFF) if m.group(1) == 'hi' else str(((v & 0xFFFF) ^ 0x8000) - 0x8000)
    code = re.sub(r'%(hi|lo)\(\s*' + EXPR + r'\s*\)', hi, code)
    m = re.match(r'^(\s*)li\s+(\$\w+),\s*(-?(?:0x[0-9A-Fa-f]+|\d+))\s*$', code)
    if m:
        v = parse_int(m.group(3)) & 0xFFFFFFFF
        if v & 0xFFFF == 0 and v >= 0x10000:
            seen[0] += 1
            code = '%slui\t%s,%d' % (m.group(1), m.group(2), v >> 16)
    m = re.match(r'^(\s*)lui\s+(\$\w+),\s*(-?(?:0x[0-9A-Fa-f]+|\d+))\s*$', code)
    if m:
        code = '%slui\t%s,%d' % (m.group(1), m.group(2), parse_int(m.group(3)) & 0xFFFF)
    m = re.match(r'^(\s*(?:lb|lbu|lh|lhu|lw|lwl|lwr|sb|sh|sw|swl|swr|la|lwc2|swc2)\s+[^,]+,\s*)(.*?)\s*'
                 r'(\(\s*\$\w+\s*\))?\s*$', code)
    if m and m.group(2):
        opnd = m.group(2).strip()
        n = re.fullmatch(r'-?(?:0x[0-9A-Fa-f]+|\d+)', opnd)
        if n and not m.group(3):
            v = parse_int(opnd) & 0xFFFFFFFF
            if v >= 0x10000:
                seen[0] += 1
                code = m.group(1) + '@%08X' % v
        elif not n:
            s = re.fullmatch(EXPR, opnd)
            if s and not opnd.startswith('$'):
                code = m.group(1) + '@%08X' % val(s.group(1), s.group(2)) + (m.group(3) or '')
    m = re.match(r'^(\s*\.word\s+)(.*)$', code)
    if m:
        opnd = m.group(2).strip()
        s = re.fullmatch(EXPR, opnd)
        if s and not re.fullmatch(r'-?\d+', opnd) and resolve(s.group(1), names) is not None:
            code = m.group(1) + '@%08X' % val(s.group(1), s.group(2))
        elif re.fullmatch(r'-?(?:0x[0-9A-Fa-f]+|\d+)', opnd):
            code = m.group(1) + '@%08X' % (parse_int(opnd) & 0xFFFFFFFF)
    return re.sub(r'\s+', ' ', code).strip(), seen[0]


def compare_streams(before, after, names_b, names_a):
    """[] when equal; (pairs) when the lines differ only in address spelling; raise ValueError otherwise."""
    b = [l for l in before.splitlines()]
    a = [l for l in after.splitlines()]
    if len(b) != len(a):
        raise ValueError('%d lines before, %d after' % (len(b), len(a)))
    pairs = []
    for n, (x, y) in enumerate(zip(b, a), 1):
        if x == y:
            continue
        nx, kx = normalise(x, names_b)
        ny, ky = normalise(y, names_a)
        if nx != ny:
            raise ValueError('line %d differs: %r / %r' % (n, x.strip(), y.strip()))
        pairs.append((x.split('#')[0].strip(), y.split('#')[0].strip()))
    return pairs


class CaptureError(Exception):
    pass


def capture(root, tu):
    """Canonical streams of TU compiled in ROOT (the tu_identity capture), in a child process of ROOT's tools."""
    root = Path(root).resolve()
    code = ('import sys, json; sys.path[:0] = [%r]\n'
            'import layout_compile_identity as L\n'
            'phys, _ = L.recipes(%r); seen = []; real = L.canonical\n'
            'def keep(s):\n t = real(s); seen.append(t if isinstance(t, str) else t.decode("utf-8", "replace")); return t\n'
            'L.canonical = keep\n'
            'rec = L.capture_one(%r, %r, phys[%r])\n'
            'print(json.dumps({"record": rec, "streams": seen}))\n') % (
        str(root / 'tools'), str(root), str(root), tu, tu)
    py = root / '.venv/bin/python3'
    r = subprocess.run([str(py if py.exists() else sys.executable), '-B', '-c', code], cwd=root,
                       capture_output=True, text=True)
    if r.returncode:
        raise CaptureError('capture of %s failed: %s' % (tu, r.stderr[-300:]))
    d = json.loads(r.stdout.strip().splitlines()[-1])
    return d['record'], d['streams']


def changed_tus(results):
    bad = []
    for line in Path(results).read_text().splitlines():
        if not line.strip():
            continue
        r = json.loads(line)
        if r.get('error') or not (r.get('raw_equal') and r.get('canonical_object_equal') and
                                  r.get('canonical_assembly_equal')):
            bad.append(r)
    return bad


def group_of_tu(root, commits, tu, facts_closure=None):
    """Kept commits whose files a TU's text or closure touches."""
    out = []
    for c in commits:
        files = c['files'].split(',')
        if tu in files:
            out.append(c)
    if not out and facts_closure:
        cl = facts_closure(tu)
        out = [c for c in commits if set(c['files'].split(',')) & cl]
    return out


def live_commits(root, commits_path, refused_path):
    commits = read_tsv(commits_path)
    gone = {r['commit'][:10] for r in read_tsv(refused_path)} if Path(refused_path).is_file() else set()
    gone |= {c[:10] for c in re.findall(r'This reverts commit ([0-9a-f]{40})', git(root, 'log', '--format=%B'))}
    return [c for c in commits if c['commit'][:10] not in gone]


REFUSED_FIELDS = ['group', 'commit', 'tu', 'diff_class', 'detail', 'files']


def add_refused(out, rows):
    path = Path(out) / 'refused.tsv'
    old = read_tsv(path) if path.is_file() else []
    seen = {(r['group'], r['tu']) for r in old}
    write_tsv(path, old + [r for r in rows if (r['group'], r['tu']) not in seen], REFUSED_FIELDS)


def relabel_local(stream):
    """STREAM with its assembler-local labels ($Ln) renumbered by first appearance: cc1's label counter shifts
    when a statement that emits no code (an emptied arm) is removed, and local labels never reach the object."""
    seen = {}
    return re.sub(r'\$L\d+\b', lambda m: seen.setdefault(m.group(0), '$LL%d' % len(seen)), stream)


def certify(root, before_root, results, commits_path, out, db_path=DEFAULT_DB):
    """Per changed TU of a roundtrip: spelling-only (accept rows) or code shape (refused.tsv)."""
    root = Path(root)
    commits = live_commits(root, commits_path, Path(out) / 'refused.tsv')
    names_b, names_a = load_symbols(before_root), load_symbols(root)
    db = sqlite3.connect('file:%s?mode=ro' % db_path, uri=True)

    def clos(tu):
        return {p for (p,) in db.execute('SELECT d.path FROM tu_dep d JOIN recipe r ON r.id = d.recipe '
                                         'WHERE r.source = ? OR r.physical = ?', (tu, tu))} | {tu}
    accept, refused, certified = [], [], []
    for r in changed_tus(results):
        tu = r.get('source') or r.get('tu') or r.get('path')
        cs = group_of_tu(root, commits, tu, clos)
        if not cs:
            refused.append(dict(group='?', commit='', tu=tu, diff_class='unattributed', detail='no sweep commit',
                                files=''))
            continue
        try:
            if r.get('error'):
                raise ValueError('compile error: %s' % str(r.get('error'))[:200])
            try:
                rb, sb = capture(before_root, tu)
                ra, sa = capture(root, tu)
            except CaptureError as e:
                print('fixed_address certify: %s (not a verdict; run again)' % e, file=sys.stderr)
                continue
            if len(sb) != len(sa):
                raise ValueError('%d streams before, %d after' % (len(sb), len(sa)))
            pairs = []
            for x, y in zip(sb, sa):
                if x != y:
                    x, y = relabel_local(x), relabel_local(y)
                if x != y:
                    pairs += compare_streams(x, y, names_b, names_a)
        except ValueError as e:
            for c in cs:
                refused.append(dict(group=c['group'], commit=c['commit'], tu=tu,
                                    diff_class='compile_error' if r.get('error') else 'code_shape',
                                    detail=str(e)[:240], files=c['files']))
            continue
        certified.append(tu)
        for bx, ax in pairs:
            accept.append(dict(unit=tu, group=','.join(c['group'] for c in cs), before=bx, after=ax,
                               before_raw=rb['raw_sha256'][:16], after_raw=ra['raw_sha256'][:16]))
    path = Path(out) / 'relocation_accept.tsv'
    old = read_tsv(path) if path.is_file() else []
    seen = {(a['unit'], a['before'], a['after']) for a in old}
    write_tsv(path, old + [a for a in accept if (a['unit'], a['before'], a['after']) not in seen],
              ['unit', 'group', 'before', 'after', 'before_raw', 'after_raw'])
    add_refused(out, refused)
    return certified, accept, refused


def refuse(root, results, commits_path, out):
    """Every changed TU of a roundtrip refuses the kept commits that touch it (no certificate tier)."""
    commits = live_commits(root, commits_path, Path(out) / 'refused.tsv')
    rows = []
    for r in changed_tus(results):
        tu = r.get('source') or r.get('tu') or r.get('path')
        for c in group_of_tu(root, commits, tu):
            rows.append(dict(group=c['group'], commit=c['commit'], tu=tu,
                             diff_class='compile_error' if r.get('error') else 'changed', detail='', files=c['files']))
    add_refused(out, rows)
    return rows


def revert(root, refused_path):
    done = []
    reverted = set(re.findall(r'This reverts commit ([0-9a-f]{40})', git(root, 'log', '--format=%B')))
    ident = ['-c', 'user.name=r', '-c', 'user.email=r@invalid']
    for r in read_tsv(refused_path):
        if not r['commit']:
            continue
        c = git(root, 'rev-parse', r['commit']).strip()
        if c in reverted:
            continue
        reverted.add(c)
        res = subprocess.run(['git', '-C', str(root)] + ident + ['revert', '--no-edit', c], capture_output=True,
                             text=True)
        how = 'git revert'
        if res.returncode != 0:
            git(root, 'revert', '--abort', check=False)
            diff = git(root, 'diff', '-U0', c + '^', c)
            subprocess.run(['git', '-C', str(root), 'apply', '-R', '--unidiff-zero', '--index'], input=diff,
                           text=True, check=True, capture_output=True)
            subject = git(root, 'log', '-1', '--format=%s', c).strip()
            git(root, *ident, 'commit', '-q', '--author', 'r <r@invalid>', '-m', 'Revert "%s"' % subject, '-m',
                'This reverts commit %s.\n\nReversed at zero context: neighbouring sweep commits share its '
                'context lines.' % c)
            how = 'zero-context reverse'
        done.append(dict(group=r['group'], commit=c, how=how))
    return done



MEMOP = re.compile(r'^\s*(lw|lh|lhu|lb|lbu|sw|sh|sb|lwl|lwr|swl|swr)\s+\$(\w+),(-?\d+)\(\$(\w+)\)')
SAVE = re.compile(r'^\s*sw\s+\$(1[6-9]|2[0-3]|30|31),(-?\d+)\(\$sp\)')


def func_symbols(root):
    """C routine name -> the section symbols (func_<addr>) cc1 emits for it (config/names.tsv aliases)."""
    out = collections.defaultdict(set)
    for line in (Path(root) / 'config/names.tsv').read_text(errors='replace').splitlines():
        c = line.split('\t')
        if len(c) > 2 and c[1].startswith('func_') and c[2]:
            out[c[2]].add(c[1])
    return out


def sched2_function(asm, symbols, lit):
    """The round-118 observable for one routine of a cc1 listing: is the integer page kept in a register,
    and is a page-relative access of the prologue block (sched2 block 0) ordered after a prologue save?  A
    register base conflicts with sp-relative saves (memrefs_conflict_p); a %lo/LO_SUM symbol base reduces to
    CONSTANT_P and never does, so such an order cannot come from a symbol spelling."""
    lines = None
    for sym in symbols:
        m = re.search(r'\n%s:\n(.*?)\n\t\.end\t%s\n' % (re.escape(sym), re.escape(sym)), asm, re.S)
        if m:
            lines = m.group(1).split('\n')
            break
    if lines is None:
        return dict(result='routine not found in the listing')
    lit &= 0xFFFFFFFF
    sval = lit - (1 << 32) if lit >= 0x80000000 else lit
    regs = set()
    for l in lines:
        m = re.match(r'^\s*li\s+\$(\w+),(-?\d+)', l)
        if m and int(m.group(2)) == sval:
            regs.add(m.group(1))
        m = re.match(r'^\s*lui\s+\$(\w+),(0x[0-9a-fA-F]+|\d+)', l)
        if m and (lit & 0xFFFF) == 0 and int(m.group(2), 0) == lit >> 16:
            regs.add(m.group(1))
    ops = [i for i, l in enumerate(lines) if MEMOP.match(l) and MEMOP.match(l).group(4) in regs]
    saves = [i for i, l in enumerate(lines) if SAVE.match(l)]
    b0_end = next((i for i, l in enumerate(lines) if re.match(r'^\$L\d+:', l) or
                   re.match(r'^\s*(j|jal|jr|b\w*)\s', l)), len(lines))
    b0_saves = [i for i in saves if i < b0_end]
    b0_ops = [i for i in ops if i < b0_end]
    after = [i for i in b0_ops if b0_saves and i > max(b0_saves)]
    between = [i for i in b0_ops if b0_saves and min(b0_saves) < i < max(b0_saves)]
    if not regs:
        res = 'does not apply: the page is not in a register (folded into each access)'
    elif not ops:
        res = 'does not apply: page register used only through arithmetic (no reg+offset access)'
    elif not b0_saves:
        res = 'does not apply: no prologue saves in block 0 (leaf or late saves); a symbol spelling is untrialled'
    elif after and regs & {SAVE.match(lines[i]).group(1) for i in b0_saves}:
        res = ('confounded: the page register is callee-saved, so its own save orders the access; a named '
               'spelling may be identical (untrialled)')
    elif after:
        res = ('r118 shape observed: a block-0 page access follows the last prologue save (an observation of '
               'the literal compile, not an A/B)')
    elif between:
        res = 'partial: a block-0 page access sits between prologue saves (not after the last)'
    elif b0_ops:
        res = 'does not apply: block-0 page accesses precede the saves'
    else:
        res = 'does not apply: no page access in block 0 (nothing ordered against the saves); a symbol spelling is untrialled'
    return dict(result=res, page_regs=','.join(sorted(regs)), page_ops=len(ops), saves=len(saves),
                block0_page_ops=len(b0_ops), block0_saves=len(b0_saves), after_last_save=len(after),
                note='verdict is per routine and literal; copies and cursors of the page register are not followed')


def sched2(root, page_tsv, out, asm_dir, reuse=False):
    root = Path(root)
    syms = func_symbols(root)
    sites = [r for r in read_tsv(page_tsv) if r.get('two_plus') == 'yes']
    asm_dir = Path(asm_dir)
    asm_dir.mkdir(parents=True, exist_ok=True)
    cache = {}
    rows = []
    for s in sites:
        unit = s['file']
        saved = asm_dir / (unit.replace('/', '__') + '.s')
        if unit not in cache and reuse and saved.exists():
            cache[unit] = saved.read_text()
        if unit not in cache:
            try:
                _, streams = capture(root, unit)
                cache[unit] = streams[0] if streams else ''
            except CaptureError as e:
                cache[unit] = None
                (asm_dir / (unit.replace('/', '__') + '.err')).write_text(str(e))
            if cache[unit] is not None:
                (asm_dir / (unit.replace('/', '__') + '.s')).write_text(cache[unit])
        asm = cache[unit]
        if asm is None:
            r = dict(result='capture failed (no verdict)')
        else:
            r = sched2_function(asm, sorted(syms.get(s['function'], ())) + [s['function']], parse_int(s['literal']))
        rows.append(dict(file=unit, line=s['line'], function=s['function'], local=s['local'], literal=s['literal'],
                         uses=s['page_uses'], unit=unit, evidence=str(asm_dir / (unit.replace('/', '__') + '.s')),
                         **r))
    fields = ['file', 'line', 'function', 'local', 'literal', 'uses', 'unit', 'result', 'page_regs', 'page_ops',
              'saves', 'block0_page_ops', 'block0_saves', 'after_last_save', 'note', 'evidence']
    write_tsv(Path(out), rows, fields)
    return rows


def sentinels(root, spec, dry_run=False):
    """Spell the sentinel families of SPEC (tools/sweeps/fixed_address/sentinels.tsv): per family, one constant macro in its
    owner header and every listed site respelled to it; one commit per family.  A family already done (macro
    defined, no old text left) is skipped; a site whose old text count differs is drift (exit 3)."""
    root = Path(root)
    fams = collections.OrderedDict()
    for r in read_tsv(spec):
        r = {k: v.replace('\\n', '\n') for k, v in r.items()}
        fams.setdefault(r['family'], []).append(r)
    done, applied = [], []
    for fam, rows in fams.items():
        r0 = rows[0]
        hp = root / r0['header']
        htext = hp.read_text()
        defined = re.search(r'^#define %s\b' % re.escape(r0['macro']), htext, re.M) is not None
        new = {}
        left = 0
        for r in rows:
            p = root / r['file']
            text = new.get(r['file']) or p.read_text(errors='surrogateescape')
            n = text.count(r['old'])
            left += n
            if n == 0 and defined:
                continue
            if n != int(r['count']):
                print('fixed_address sentinels: drift in %s (%s: %d sites, spec %s)' % (fam, r['file'], n, r['count']),
                      file=sys.stderr)
                return 3, applied
            new[r['file']] = text.replace(r['old'], r['new'])
        if defined and not left:
            done.append(fam)
            continue
        if not defined:
            block = '/* %s */\n#define %s %s\n' % (r0['comment'], r0['macro'], r0['definition'])
            if r0['anchor'] and r0['anchor'] in htext:
                k = htext.index(r0['anchor']) + len(r0['anchor'])
                k = htext.index('\n', k) + 1
                htext = htext[:k] + block + htext[k:]
            else:
                k = htext.rstrip().rfind('#endif')
                htext = htext[:k] + block + '\n' + htext[k:]
            new[r0['header']] = htext
        if dry_run:
            applied.append(dict(family=fam, commit='(dry-run)', files=','.join(sorted(new))))
            continue
        for f, tx in new.items():
            (root / f).write_bytes(tx.encode('utf-8', 'surrogateescape'))
        git(root, 'add', '--', *sorted(new))
        if set(new) & merged_tus(root):
            subprocess.run([sys.executable, 'tools/typing/refresh_layout_inline.py', '--root', '.', '--base',
                            'HEAD'], cwd=root, check=True, capture_output=True)
            git(root, 'add', '--', 'ledger/layout_inline.jsonl')
        n_sites = sum(int(r['count']) for r in rows)
        git(root, '-c', 'user.name=r', '-c', 'user.email=r@invalid', 'commit', '-q', '-m',
            'sentinels: %s spelled %s (one macro in %s, %d site%s)' % (
                fam, r0['macro'], r0['header'][len('include/'):], n_sites, 's' * (n_sites > 1)),
            '--author', 'r <r@invalid>')
        applied.append(dict(family=fam, commit=git(root, 'rev-parse', 'HEAD').strip(), files=','.join(sorted(new))))
    return 0, applied

RESPELL = ('name_existing', 'new_named_object', 'game_state_member', 'dead_store')


def page_check(worklist, out, decisions=()):
    """Owner 10-13 check per integer page pointer site (keep_literal_bytes): the page local's use count (every
    occurrence that is not an assignment of the page), whether it has the 2+ uses the ruling admits, and the
    sched2 proof state (on record when a decision row names the file and routine; else it can be run: compile the
    unit and check that the page base load follows the prologue saves, as a round-118 lane did)."""
    rows = []
    rec = collections.defaultdict(list)
    for d in decisions:
        rec[(d.get('file'), d.get('routine'))].append(d)
    for s in read_tsv(worklist):
        if s['cls'] != 'keep_literal_bytes':
            continue
        n = int(s.get('page_uses') or 0)
        on = rec.get((s['file'], s['function']))
        rows.append(dict(file=s['file'], line=s['line'], function=s['function'], local=s['local'],
                         literal=s['literal'], page_uses=n, two_plus='yes' if n >= 2 else 'no',
                         sched2_proof='on record: %s' % on[0].get('trial_id', '') if on else 'none on record',
                         sched2_runnable='yes (unit compile + prologue-order check)' if n >= 1 else 'no (no use)',
                         admissible_by_uses='yes' if n >= 2 else 'needs the sched2 proof',
                         reason=s['blocker']))
    write_tsv(Path(out), rows, ['file', 'line', 'function', 'local', 'literal', 'page_uses', 'two_plus',
                                'admissible_by_uses', 'sched2_proof', 'sched2_runnable', 'reason'])
    return rows


def claims(root, commits_path, out, worklist=None):
    """One row per kept site (file, line, address, class): the sites of the live (not reverted, not refused)
    group commits, joined to the classify worklist of the same run (default: beside commits.tsv)."""
    commits = live_commits(root, commits_path, Path(commits_path).with_name('refused.tsv'))
    wl = read_tsv(worklist or Path(commits_path).with_name('worklist.tsv'))
    rows = []
    for c in commits:
        files = set(c['files'].split(','))
        for s in wl:
            if s['group'] == c['group'] and s['file'] in files and s['cls'] in RESPELL:
                rows.append(dict(file=s['file'], line=s['line'], address=s['addresses'] or s['literal'],
                                 cls=s['cls'], spelling=s['spellings'].split('@')[0] or 'dead page store removed',
                                 group=c['group'], commit=c['commit'][:10]))
    rows.sort(key=lambda r: (r['file'], int(r['line'])))
    write_tsv(Path(out) / 'sweep_claims.tsv', rows, ['file', 'line', 'address', 'cls', 'spelling', 'group', 'commit'])
    return rows


def bytes_rows(refused_path, worklist, out, date, trial_id):
    """Proposed BYTES trial ledger rows (bytes_trials.tsv columns) for the respell sites of units refused as
    code_shape: the plain spelling (the named object) changed the unit (result upheld). compile_error rows are
    no trial (the spelling was not visible) and get no row."""
    wl = read_tsv(worklist)
    ref = {}
    for r in read_tsv(refused_path):
        if r['diff_class'] == 'code_shape':
            ref.setdefault(r['tu'], r)
    rows = []
    occ = collections.Counter()
    for s in wl:
        r0 = ref.get(s['file'])
        if r0 is None or s['cls'] not in RESPELL[:3]:
            continue
        code = re.sub(r'/\*.*?\*/', '', s['site_text']).strip()
        occ[(s['file'], code)] += 1
        rows.append(dict(file=s['file'], routine=s['function'], occurrence=str(occ[(s['file'], code)]),
                         site_text=code, plain_spelling=s['spellings'].split('@')[0] +
                         (' (page local dropped)' if s['local'] else ''),
                         unit_result='upheld', date=date, trial_id='%s-%s' % (trial_id, r0['group'].replace(':', '-')),
                         method='per-TU roundtrip (tu_identity --proof tu) of the fixed-address respell, then the '
                                'address-spelling certificate: %s (%s)' % (r0['diff_class'], r0['detail'][:120])))
    write_tsv(Path(out) / 'bytes_trials_PROPOSED.tsv', rows,
              ['file', 'routine', 'occurrence', 'site_text', 'plain_spelling', 'unit_result', 'date', 'trial_id',
               'method'])
    return rows


# ---------------------------------------------------------------------------------------------- main
def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('classify')
    p.add_argument('--census', required=True)
    p.add_argument('--out', required=True)
    p.add_argument('--db', default=str(DEFAULT_DB))
    p.add_argument('--root', default=str(ROOT))
    p = sub.add_parser('apply')
    p.add_argument('--worklist', required=True, help='the classify DIR (worklist.tsv + plan.json) or its worklist')
    p.add_argument('--out', required=True)
    p.add_argument('--dry-run', action='store_true')
    p.add_argument('--exclude-files')
    p.add_argument('--only-folders', nargs='*', default=())
    p.add_argument('--groups')
    p.add_argument('--limit', type=int)
    p.add_argument('--on-drift', choices=('stop', 'skip'), default='stop')
    p.add_argument('--drop-files', help='files (one per line, or a refused.tsv: its tu column) whose edits are left '
                                       'out of their groups (units refused by an earlier round)')
    p.add_argument('--root', default=str(ROOT))
    p = sub.add_parser('certify')
    p.add_argument('--before-root', required=True)
    p.add_argument('--results', required=True)
    p.add_argument('--commits', required=True)
    p.add_argument('--out', required=True)
    p.add_argument('--db', default=str(DEFAULT_DB))
    p.add_argument('--root', default=str(ROOT))
    p = sub.add_parser('refuse')
    p.add_argument('--results', required=True)
    p.add_argument('--commits', required=True)
    p.add_argument('--out', required=True)
    p.add_argument('--root', default=str(ROOT))
    p = sub.add_parser('revert')
    p.add_argument('--refused', required=True)
    p.add_argument('--root', default=str(ROOT))
    p = sub.add_parser('claims')
    p.add_argument('--commits', required=True)
    p.add_argument('--out', required=True)
    p.add_argument('--worklist', help='the run\'s worklist.tsv (default: beside commits.tsv)')
    p.add_argument('--root', default=str(ROOT))
    p = sub.add_parser('pages')
    p.add_argument('--worklist', required=True)
    p.add_argument('--out', required=True)
    p = sub.add_parser('sched2')
    p.add_argument('--pages', required=True, help='the pages TSV')
    p.add_argument('--out', required=True)
    p.add_argument('--asm-dir', required=True)
    p.add_argument('--reuse', action='store_true', help='read listings already in --asm-dir')
    p.add_argument('--root', default=str(ROOT))
    p = sub.add_parser('sentinels')
    p.add_argument('--spec', default=str(HERE / 'sentinels.tsv'))
    p.add_argument('--dry-run', action='store_true')
    p.add_argument('--root', default=str(ROOT))
    p = sub.add_parser('bytes-rows')
    p.add_argument('--refused', required=True)
    p.add_argument('--worklist', required=True)
    p.add_argument('--out', required=True)
    p.add_argument('--date', default='')
    p.add_argument('--trial-id', default='fixed_address')
    a = ap.parse_args(argv)
    if a.cmd == 'classify':
        sites = classify(a.root, a.census, Path(a.out), a.db)
        c = collections.Counter(s.get('cls', '?') for s in sites)
        print(json.dumps(dict(sites=len(sites), classes=dict(c)), sort_keys=True))
        return 0
    if a.cmd == 'apply':
        wd = Path(a.worklist)
        wd = wd if wd.is_dir() else wd.parent
        out = Path(a.out)
        out.mkdir(parents=True, exist_ok=True)
        excl = set(Path(a.exclude_files).read_text().split()) if a.exclude_files else set()
        drop = set()
        if a.drop_files:
            drop = {r['tu'] for r in read_tsv(a.drop_files)} if a.drop_files.endswith('.tsv') else \
                set(Path(a.drop_files).read_text().split())
        rc, commits, skipped = apply(a.root, wd, out, a.dry_run, excl, a.only_folders,
                                     set(a.groups.split(',')) if a.groups else None, a.limit, a.on_drift, drop)
        print(json.dumps(dict(rc=rc, applied=len(commits), skipped=len(skipped))))
        return rc
    if a.cmd == 'certify':
        cert, acc, ref = certify(a.root, a.before_root, a.results, a.commits, Path(a.out), a.db)
        print(json.dumps(dict(certified=len(cert), accept_rows=len(acc), refused=len(ref))))
        return 1 if ref else 0
    if a.cmd == 'refuse':
        rows = refuse(a.root, a.results, a.commits, Path(a.out))
        print(json.dumps(dict(refused=len(rows))))
        return 0
    if a.cmd == 'revert':
        done = revert(a.root, a.refused)
        print(json.dumps(dict(reverted=len(done), how=[d['how'] for d in done])))
        return 0
    if a.cmd == 'claims':
        rows = claims(a.root, a.commits, Path(a.out), a.worklist)
        print(json.dumps(dict(claims=len(rows))))
        return 0
    if a.cmd == 'pages':
        trials = [t for t in read_tsv(BYTES_TRIALS)] if BYTES_TRIALS.is_file() else []
        rows = page_check(Path(a.worklist) / 'worklist.tsv' if Path(a.worklist).is_dir() else a.worklist, a.out,
                          trials)
        print(json.dumps(dict(sites=len(rows), two_plus=sum(r['two_plus'] == 'yes' for r in rows))))
        return 0
    if a.cmd == 'sched2':
        rows = sched2(a.root, a.pages, a.out, a.asm_dir, a.reuse)
        print(json.dumps(dict(collections.Counter(r['result'].split(':')[0] for r in rows)), indent=1))
        return 0
    if a.cmd == 'sentinels':
        rc, applied = sentinels(a.root, a.spec, a.dry_run)
        print(json.dumps(dict(rc=rc, applied=applied)))
        return rc
    if a.cmd == 'bytes-rows':
        rows = bytes_rows(a.refused, a.worklist, Path(a.out), a.date, a.trial_id)
        print(json.dumps(dict(rows=len(rows))))
        return 0


if __name__ == '__main__':
    sys.exit(main())
