#!/usr/bin/env python3
"""Check that every declaration of a changed function agrees with its definition.

    decl_agreement.py BASE [HEAD] [--root DIR] [--fail-new] [--fail-knr] [--names f,g] [--no-data]
    decl_agreement.py --data-census [--root DIR]
    decl_agreement.py --unprototyped-census [--root DIR]
    decl_agreement.py --knr-census [--root DIR]
    decl_agreement.py --disagreement-coverage [--root DIR] [--covered TSV]... [--out TSV] [--fail-uncovered]
    decl_agreement.py --headers [--root DIR] [--known TSV] [--out TSV]

GCC only compares a call with the declaration that is visible at the call, so a stale
file-scope or block-scope `extern`/prototype line that disagrees with a retyped
definition keeps compiling with the very warning it already had.  The warning census
cannot see it: the diagnostic text, site and class are unchanged.

For every function whose declaration or definition text differs between BASE and HEAD
(HEAD defaults to the --root working tree), this tool finds every declaration of that
name under src/ and include/ -- prototypes in headers, file-scope prototypes, and
block-scope declarations inside function bodies -- and compares return type and
parameter types with the definition(s) on HEAD after normalisation: whitespace,
parameter names, `struct`/`union`/`enum` keywords, scalar typedef aliases (s32/int,
u8/unsigned char, ...), typedef names of any type (chains such as `typedef s32 Fixed;`, `typedef struct Tag Name;`,
pointer typedefs; a name typedef'd to different types in different headers is not resolved), `unsigned int`/`unsigned`,
array parameters/pointers.  An
empty parameter list `()` is an unprototyped declaration and agrees with any parameter list; when the reference
has parameters it is listed with the kind `unprototyped` (calls through it convert no argument to the parameter
types) and, by the rule below, fails --fail-new when its site did not have that kind on BASE.

A declaration agrees if it matches a non-static definition of the name.  Overlays can define one name in several
files (placed copies, or different routines of one name in several module images); then the declaration is compared
with the definitions of its own image only: the declaring file's own definition, the source a header mirrors, the
definitions in the files that include the header and name the routine, or the definitions built into the same
images as the declaring file (or as the header's includers) by the link graph and the instance ledger.  Where no
image can be told, every definition is the reference and the row says `[reference: any definition (no image
told)]`.  Static definitions are checked only against the declarations in their own file.  With no definition in the tree, the include/sdk prototype
is the reference for a library function (the Psy-Q prototype is the contract), and otherwise
every prototype under include/ is.  --fail-new exits 1 when a disagreement is new since BASE.

A disagreement has kinds: `return` (return type), `count` (parameter count), `parameter N` (the type at
position N) and `unprototyped`, taken against the closest reference (the one with the fewest kinds).  It is NEW when its site (the
file and the name, its line followed through the BASE..HEAD diff, a renamed file or function followed) has a
kind the same site did not have on BASE, or the site did not exist on BASE.  A changed definition or
declaration that leaves the site's kinds equal or fewer is compared per position: when the declared type or the
reference's type at a position the site disagrees in (on BASE or HEAD; `count` compares the two counts) differs
from BASE, the site is printed as CHANGED DISAGREEMENT with both pairs, and it fails --fail-new unless every
changed position now agrees (the declaration got better there).  Otherwise it is ALREADY DISAGREED and does not
fail.  One new disagreement passes: a return type of another width, and nothing else, that a row of
ledger/prototype_floors.jsonl records (its name, a `blocking` entry with this file, the reason `return_width` and
this return type).  It is printed as RECORDED RETURN WIDTH.

A K&R definition (`s32 f(a, b) s16 a; u8 *b; {`) is a definition: its formals' types come from the declaration
list (an undeclared identifier is int) and its reference signature is the PROMOTED one (s8/u8/s16/u16 -> int,
float -> double), which is what the calling convention passes and the only prototype C allows in scope of the
definition.  A prototype that spells the promoted type where the formal is narrower agrees in convention, not in
type: it gets the kind `knr_promotion`, report-only unless --fail-knr (new since BASE, like the other kinds), and
never a `parameter N`; a prototype that spells the narrow type itself agrees (GNU C: a prototype whose type equals
the formal's type before promotion overrides the old-style definition, cdk c-decl.c store_parm_decls), and any
other type is a `parameter N` disagreement.  The
definition's signature text carries `[K&R: declared types]` when a formal is narrowed, so the static proof
(sig_solver.static_unified_proof) never takes it as equal to a prototype.  --knr-census lists them all.

Function-pointer parameters compare by shape: parameter names and the pointer's own name
are dropped, the return and inner parameter types are normalised recursively, and a
typedef of a function pointer resolves to its spelled-out form.

A data pointer agrees with `void *` (C converts silently), so a stale `void *` parameter
left behind by a void * -> record retype is reported separately as `void_pointer_stale`:
a declaration whose parameter is `void *` where the definition takes a specific record
pointer, listed only when the declaration is new on HEAD or the definition changed since
BASE.  The class is report-only unless --fail-void is given.

Data objects get the same treatment (address-named D_ symbols per load region, see RegionModel).  Every `extern` object declaration (file scope and block
scope) and every non-static file-scope definition is grouped by name and compared by element
type and dimensions: `T x[]` agrees with `T x[N]`, qualifiers, struct keywords and scalar
typedefs do not matter, and an extent that is an expression is not evaluated.  Classes:
incompatible type (different element, pointer against array, different rank), size mismatch
(same element, different known extent, or an extent that differs from the size: in
config/slus_006.14.symbols.txt, the only per-object size source) and element type only
(same width, opposite sign, e.g. u8 against s8).  With --fail-new (and in lint_closure) a name
fails when it disagrees on HEAD and it did not on BASE or gained a declared type BASE lacked.
The full list (name, address from config/names.tsv, every declaration site with its type, the
definition, the symbol size) goes to build/decl_data.tsv.

--headers checks the headers of the whole tree: no compile reports two headers that declare one routine
differently when no unit includes both, and a prototype-floor row of the name excuses the site everywhere else.
It compares every prototype under include/ with the definition in the header's own image (without a C definition: with
the routine's main header), lists those whose types differ and exits 1 for one that is not in the known list (config/lint/header_declarations.tsv).
"""
from __future__ import annotations

import argparse
import collections
from pathlib import Path
import re
import subprocess
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import lint_closure as C  # noqa: E402

KEYWORD_HEADS = frozenset('return else do case default goto sizeof typedef'.split())
BASE_TYPES = frozenset('int char short long unsigned signed float double void'.split())
STORAGE = frozenset('extern static inline __inline __inline__ register auto'.split())
TOKEN = re.compile(r'[A-Za-z_]\w*|\.\.\.|\S')
SCALAR_TYPEDEF = re.compile(r'typedef\s+((?:(?:unsigned|signed|short|long|int|char|float|double)\s+)+)([A-Za-z_]\w*)\s*;')
FIXED_ALIASES = {'s8': 'signed char', 'u8': 'unsigned char', 's16': 'short', 'u16': 'unsigned short',
                 's32': 'int', 'u32': 'unsigned', 's64': 'long long', 'u64': 'unsigned long long',
                 'f32': 'float', 'f64': 'double'}
FNPTR_TYPEDEF = re.compile(r'typedef\s+([^;{}()]+?)\(\s*\*\s*([A-Za-z_]\w*)\s*\)\s*\(([^;{}]*)\)\s*;')
FNPTR_SHAPE = re.compile(r'^(.*?)\(\s*\*\s*(?:[A-Za-z_]\w*)?\s*\)\s*\((.*)\)\s*$', re.S)
FNPTR_PREFIX = 'fnptr:'


def typedef_statements(text):
    """[statement text between `typedef` and its `;`], brace bodies collapsed to `{}`; text has no comments."""
    found = []
    for match in re.finditer(r'\btypedef\b', text):
        i, depth, parts, start = match.end(), 0, [], match.end()
        while i < len(text):
            ch = text[i]
            if ch == '{':
                if depth == 0:
                    parts.append(text[start:i]); parts.append('{}')
                depth += 1
            elif ch == '}':
                depth -= 1
                if depth == 0:
                    start = i + 1
            elif ch == ';' and depth == 0:
                parts.append(text[start:i])
                found.append(' '.join(''.join(parts).split()))
                break
            i += 1
    return found


def typedef_alias(statement):
    """(alias name, the spelled-out type it stands for) of one `typedef` statement, or None.

    Covers `typedef u32 Word;`, `typedef struct Tag Name;`, `typedef struct Tag {..} Name;` (Name stands for Tag) and
    pointer typedefs (`typedef u8 *Ptr;`).  Anonymous `typedef struct {..} Name;` needs no alias: Name is the type.
    Function typedefs, arrays, multiple declarators and a name that stands for itself are left alone."""
    if any(c in statement for c in '(),['):
        return None
    tokens = TOKEN.findall(statement)
    if '{}' in statement:
        tokens = [t for t in tokens if t not in ('{', '}')]
    if len(tokens) < 2 or not re.match(r'[A-Za-z_]', tokens[-1]):
        return None
    name, target = tokens[-1], [t for t in tokens[:-1] if t not in ('struct', 'union', 'enum', 'typedef', 'extern')]
    if not target or target[0] == '*' or not all(re.match(r'[A-Za-z_]|\*$', t) for t in target):
        return None
    if name in BASE_TYPES or target == [name]:
        return None
    return name, ' '.join(target)


def expand_aliases(tokens, aliases, depth=0):
    """Replace every typedef name in tokens by the type it stands for, through chains of typedefs."""
    out = []
    for token in tokens:
        if depth < 8 and token in aliases and token not in BASE_TYPES:
            out += expand_aliases(aliases[token].split(), aliases, depth + 1)
        else:
            out.append(token)
    return out


def typedef_declarators(statement):
    """Names a `typedef` statement declares: pointers, arrays, function and function-pointer typedefs, several declarators."""
    names, depth, part, parts = [], 0, [], []
    for ch in statement:
        depth += ch in '([{'
        depth -= ch in ')]}'
        if ch == ',' and depth == 0:
            parts.append(''.join(part)); part = []
        else:
            part.append(ch)
    parts.append(''.join(part))
    for text in parts:
        text = re.sub(r'\[[^\]]*\]', ' ', text)
        text = re.sub(r'\{\}', ' ', text)
        found = re.search(r'\(\s*\*+\s*([A-Za-z_]\w*)\s*\)', text) or re.search(r'([A-Za-z_]\w*)\s*\(', text)
        names += [found[1]] if found else re.findall(r'[A-Za-z_]\w*', text)[-1:]
    return names


def scalar_aliases(root):
    """{typedef name: spelled-out type} from the typedefs under include/ plus the fixed-width set.

    Chains (`typedef s32 Fixed;`), struct tag typedefs (`typedef struct Tag Name;`) and pointer typedefs are included,
    so two spellings of one type agree.  A name that stands for different types in different headers is left out, and so
    is a name that any other typedef under include/ or src/ declares in a shape that is not an alias (an anonymous or
    self-tagged body, a function or array typedef, a multi-declarator statement): it can denote several types."""
    aliases = dict(FIXED_ALIASES)
    texts = [C.strip_comments(path.read_text(errors='replace')) for path in sorted((Path(root) / 'include').rglob('*.h'))]
    seen = collections.defaultdict(list)
    elsewhere = collections.defaultdict(list)       # src/ typedefs: they never define an alias, they only contest one
    other = set()
    for text in texts:
        for statement in typedef_statements(text):
            found = typedef_alias(statement)
            if found:
                seen[found[0]].append(found[1])
            else:
                other.update(typedef_declarators(statement))
    for path in sorted((Path(root) / 'src').rglob('*')):
        if path.suffix not in ('.c', '.h'):
            continue
        raw = path.read_text(errors='replace')
        if 'typedef' not in raw:
            continue
        for statement in typedef_statements(C.strip_comments(raw)):
            found = typedef_alias(statement)
            if found:
                elsewhere[found[0]].append(found[1])
            else:
                other.update(typedef_declarators(statement))
    for name, targets in seen.items():
        aliases.setdefault(name, targets[0])
    for name, targets in seen.items():
        if name in FIXED_ALIASES:
            continue
        spelled = {' '.join(expand_aliases(t.split(), aliases)) for t in targets + elsewhere.get(name, [])}
        if name in other or len(spelled) > 1:
            del aliases[name]
    for text in texts:
        for match in FNPTR_TYPEDEF.finditer(text):
            aliases.setdefault(FNPTR_PREFIX + match[2], function_pointer_form(match[1], match[3], aliases))
    return aliases


def function_pointer_form(ret, params, aliases):
    """Canonical `ret(*)(params)`: names dropped, return and inner parameters normalised."""
    inner = normalize_params(params, aliases)
    shown = '' if inner is None else ('void' if not inner else ','.join(inner))
    return normalize_type(ret, aliases) + '(*)(' + shown + ')'


def scalar_form(words):
    """Canonical spelling of a run of scalar keywords: order and `int` redundancy removed."""
    words = list(words)
    count = collections.Counter(words)
    sign = 'unsigned ' if count['unsigned'] else ''
    if count['char']:
        return ('signed ' if count['signed'] else sign) + 'char'
    if count['float'] or count['double']:
        return 'float' if count['float'] else ('long double' if count['long'] else 'double')
    if count['short']:
        return sign + 'short'
    if count['long'] >= 2:
        return sign + 'long long'
    if count['long']:
        return sign + 'long'
    if count['void']:
        return 'void'
    return sign.strip() or 'int' if not sign else 'unsigned'


def normalize_type(text, aliases):
    """Canonical type string for a parameter or return type; the parameter name is dropped."""
    tokens = [t for t in TOKEN.findall(text) if t not in STORAGE and t not in ('struct', 'union', 'enum')]
    if tokens.count('(') and '*' in tokens:      # function pointer: drop the names, keep the shape
        shape = FNPTR_SHAPE.match(' '.join(tokens))
        if shape:
            return function_pointer_form(shape[1], shape[2], aliases)
        return re.sub(r'\s+', '', ' '.join(tokens))
    if '[' in tokens:                            # arrays decay to pointers; the name precedes '['
        joined, skip = [], 0
        for t in tokens:
            if t == '[':
                skip = 1
                if len(joined) >= 2 and re.match(r'[A-Za-z_]', joined[-1]) and joined[-1] not in BASE_TYPES:
                    joined.pop()
                joined.append('*')
            elif t == ']':
                skip = 0
            elif not skip:
                joined.append(t)
        tokens = joined
    elif len(tokens) >= 2 and re.match(r'[A-Za-z_]', tokens[-1]) and tokens[-1] not in BASE_TYPES \
            and tokens[-1] not in ('const', 'volatile'):
        # drop a trailing parameter name: an identifier after another identifier or '*'
        if re.match(r'[A-Za-z_]', tokens[-2]) or tokens[-2] == '*':
            before = tokens[:-1]
            if not (len(before) == 1 and before[0] in ('const', 'volatile')):
                tokens = before
    tokens = expand_aliases(tokens, aliases)
    quals = sorted(t for t in tokens if t in ('const', 'volatile'))
    stars = ''.join(t for t in tokens if t == '*')
    words = [t for t in tokens if t not in ('const', 'volatile', '*')]
    if len(words) == 1 and FNPTR_PREFIX + words[0] in aliases and not stars:
        return aliases[FNPTR_PREFIX + words[0]]
    resolved = words
    if resolved and all(w in BASE_TYPES for w in resolved):
        base = scalar_form(resolved)
    else:
        base = ' '.join(resolved)
    return ' '.join(quals + [base]) + stars


def split_params(params):
    depth, current, parts = 0, [], []
    for ch in params:
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
        if ch == ',' and depth == 0:
            parts.append(''.join(current))
            current = []
        else:
            current.append(ch)
    parts.append(''.join(current))
    return [p.strip() for p in parts]


def normalize_params(params, aliases):
    """None for an unprototyped `()`; [] for `(void)`; else the list of normalized types."""
    params = params.strip()
    if not params:
        return None
    if params == 'void':
        return []
    return [normalize_type(p, aliases) for p in split_params(params)]


def find_matching(text, start):
    """Index of the ')' matching the '(' at start, or -1."""
    depth = 0
    for i in range(start, len(text)):
        if text[i] == '(':
            depth += 1
        elif text[i] == ')':
            depth -= 1
            if depth == 0:
                return i
    return -1


KNR_IDENTIFIERS = re.compile(r'\s*[A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*\s*$')
KNR_ATTRIBUTE = re.compile(r'__attribute__\s*\(\(.*?\)\)', re.S)
# the default argument promotions (C89 3.3.2.2) a K&R definition's formals get at the call boundary: char and
# short of either sign become int (int holds every value of both, so unsigned short becomes int, not unsigned),
# float becomes double; pointers, int-sized scalars and records by value are unchanged
PROMOTIONS = {'char': 'int', 'signed char': 'int', 'unsigned char': 'int', 'short': 'int', 'unsigned short': 'int',
              'float': 'double'}
PROMOTED_ALIASES = {'s8': 'int', 'u8': 'int', 's16': 'int', 'u16': 'int', 'f32': 'double'}
KNR_KIND = 'knr_promotion'


class KnrEntry(tuple):
    """A K&R (identifier-list) definition as a declarations() entry: the same 6 fields as any entry, the params
    slot holding the PROMOTED formal types (what the calling convention passes and what a prototype in scope of
    the definition must say, C89 3.5.4.3 / gcc "argument doesn't match prototype"), and `declared` the formals'
    own types from the declaration list, in identifier-list order (an undeclared identifier is int)."""
    declared = ()

    def __new__(cls, fields, declared):
        entry = tuple.__new__(cls, fields)
        entry.declared = tuple(declared)
        return entry

    @property
    def narrowed(self):
        """1-based positions whose declared type differs from the promoted one (an s16 formal: int at the call)."""
        return [i + 1 for i, (d, p) in enumerate(zip(self.declared, self[4] or ())) if d != p]


def promote(normalized):
    """The default argument promotion of one normalized type (normalize_type output)."""
    if normalized.endswith('*') or '(' in normalized:
        return normalized
    base = ' '.join(w for w in normalized.split() if w not in ('const', 'volatile'))
    return PROMOTIONS.get(base) or PROMOTED_ALIASES.get(base) or normalized


def knr_declarator_name(part, wanted):
    """The identifier a K&R parameter declarator declares (`*p`, `a[4]`, `(*fn)(int)`), when it is in wanted."""
    pointer = re.search(r'\(\s*\*+\s*([A-Za-z_]\w*)\s*\)', part)
    if pointer:
        return pointer[1] if pointer[1] in wanted else None
    head = part.split('[', 1)[0]
    found = [w for w in re.findall(r'[A-Za-z_]\w*', head)]
    return found[-1] if found and found[-1] in wanted else None


def knr_formals(identifiers, declarations_text, aliases):
    """(declared types, promoted types) of a K&R definition, in identifier-list order, from its identifier list and
    the declaration list between `)` and `{`; None when the text is not exactly such a list (an identifier declared
    twice, a declarator naming no listed identifier, an initializer, braces)."""
    names = [n.strip() for n in identifiers.split(',')]
    if not names or len(set(names)) != len(names) or any(n in BASE_TYPES or n in aliases for n in names):
        return None
    text = KNR_ATTRIBUTE.sub(' ', declarations_text)
    if any(c in text for c in '={}') or not text.strip().endswith(';'):
        return None
    wanted, types = set(names), {}
    for statement in text.split(';')[:-1]:
        parts = split_params(statement)
        if not parts or not parts[0]:
            return None
        first = knr_declarator_name(parts[0], wanted)
        if first is None:
            return None
        at = re.search(r'\(\s*\*+\s*' + re.escape(first) + r'\b', parts[0]) or \
            re.search(r'(?:\*\s*)*\b' + re.escape(first) + r'\b(?!.*\b' + re.escape(first) + r'\b)', parts[0])
        spec = parts[0][:at.start()]
        if not TOKEN.findall(spec):
            return None
        for index, part in enumerate(parts):
            name = first if index == 0 else knr_declarator_name(part, wanted)
            if name is None or name in types:
                return None
            types[name] = normalize_type(part if index == 0 else spec + ' ' + part, aliases)
    declared = [types.get(n, 'int') for n in names]
    return declared, [promote(t) for t in declared]


def declarations(text, names, aliases, *, positions=False):
    """[(name, line, kind, return type, params, static)] for each declaration/definition of a wanted name.

    kind is 'def' when a body follows, 'decl' when ';' follows.  Calls, address-of uses
    and initializers are not declarations: a declaration's head is only type words.
    With positions=True, return offsets in the cleaned text instead of line numbers."""
    clean = '\n'.join(' ' * len(l) if l.lstrip().startswith('#') else l
                      for l in C.strip_comments(text).replace('\\\n', ' \n').split('\n'))
    wanted = '|'.join(re.escape(n) for n in sorted(names))
    if not wanted:
        return []
    found = []
    for match in re.finditer(r'\b(' + wanted + r')\s*\(', clean):
        open_paren = match.end() - 1
        close = find_matching(clean, open_paren)
        if close < 0:
            continue
        tail = clean[close + 1:close + 200].lstrip()
        tail = re.sub(r'^(?:__attribute__\s*\(\(.*?\)\)\s*)+', '', tail)
        knr = None
        if tail and tail[0] not in ';{' and KNR_IDENTIFIERS.match(clean[open_paren + 1:close]):
            # a K&R definition: `T f(a, b) s16 a; u8 *b; {` (the declaration list can be longer than the window)
            brace = clean.find('{', close)
            knr = knr_formals(clean[open_paren + 1:close], clean[close + 1:brace], aliases) if brace > 0 else None
            if knr is None:
                continue
        elif not tail or tail[0] not in ';{':
            continue
        # head: text back to the previous statement boundary
        begin = max(clean.rfind(c, 0, match.start()) for c in ';{}')
        head = clean[begin + 1:match.start()].strip()
        words = TOKEN.findall(head)
        if not words or any(w in KEYWORD_HEADS for w in words) or any(c in head for c in '=(:,?!+-/&|<>%^~'):
            continue
        if not any(re.match(r'[A-Za-z_]', w) and w not in STORAGE for w in words):
            continue
        site = match.start() if positions else clean.count('\n', 0, match.start()) + 1
        if knr is not None:
            found.append(KnrEntry((match[1], site, 'def', normalize_type(head, aliases), knr[1], 'static' in words),
                                  knr[0]))
            continue
        found.append((match[1], site, 'def' if tail[0] == '{' else 'decl',
                      normalize_type(head, aliases),
                      normalize_params(clean[open_paren + 1:close], aliases), 'static' in words))
    return found


def knr_view(declaration, reference):
    """The reference a declaration is compared with: itself, or for a K&R definition (KnrEntry) a plain entry whose
    type at each position is the formal's declared type when the declaration spells that (the GNU C rule: a prototype
    in scope whose type equals the formal's type before promotion overrides the old-style definition, cdk c-decl.c
    store_parm_decls "Adjust argument to match prototype", so the definition is then the prototyped one), else
    the promoted type (what the calling convention passes when no such prototype is in scope).  Limit: the override
    only happens for a prototype in scope at the definition; a narrow declaration in a file the definition's TU
    never includes is taken as agreeing too (no include closure is checked; on MIPS PROMOTE_PROTOTYPES makes both
    callers pass a full register, so only the type spelling differs)."""
    if not isinstance(reference, KnrEntry) or declaration[4] is None or reference[4] is None:
        return reference
    params = [d if i < len(declaration[4]) and compatible(declaration[4][i], d) else p
              for i, (d, p) in enumerate(zip(reference.declared, reference[4]))]
    return tuple(reference[:4]) + (params,) + (reference[5],)


def agrees(declaration, reference):
    reference = knr_view(declaration, reference)
    _, _, _, ret, params, _ = declaration
    _, _, _, ref_ret, ref_params, _ = reference
    if ret != ref_ret:
        return False
    if params is None or ref_params is None:
        return True
    return len(params) == len(ref_params) and all(compatible(a, b) for a, b in zip(params, ref_params))


def compatible(a, b):
    """Same normalized type, or a data pointer against `void *` (C converts those silently)."""
    if a == b:
        return True
    if '(*)(' in a and '(*)(' in b:              # `()` inside a function pointer is unprototyped
        (ret_a, args_a), (ret_b, args_b) = (x[:-1].split('(*)(', 1) for x in (a, b) if x.endswith(')'))
        return ret_a == ret_b and (not args_a or not args_b or args_a == args_b)
    return a.endswith('*') and b.endswith('*') and 'void*' in (a, b) and '(' not in a + b


def disagreement_kinds(declaration, reference):
    """The kinds of a declaration's disagreement with one reference: `return` (return type), `count` (parameter
    count) and `parameter N` (1-based position, over the positions both lists have).  Empty exactly when
    agrees() is true; an unprototyped `()` on either side has no count or parameter kinds."""
    reference = knr_view(declaration, reference)
    kinds = set()
    if declaration[3] != reference[3]:
        kinds.add('return')
    params, ref_params = declaration[4], reference[4]
    if params is not None and ref_params is not None:
        if len(params) != len(ref_params):
            kinds.add('count')
        kinds.update(f'parameter {i + 1}' for i, (a, b) in enumerate(zip(params, ref_params)) if not compatible(a, b))
    return frozenset(kinds)


def site_kinds(entry, reference):
    """disagreement_kinds plus `unprototyped`: a declaration with an empty parameter list `()` (not `(void)`)
    of a routine whose reference has parameters.  C accepts it, and every call through it converts its
    arguments by the default promotions instead of the parameter types."""
    kinds = disagreement_kinds(entry, reference)
    if entry[2] == 'decl' and entry[4] is None and reference[4]:
        kinds |= {'unprototyped'}
    if entry[2] == 'decl' and knr_promoted_positions(entry, reference):
        kinds |= {KNR_KIND}
    return kinds


def knr_pairs(entry, reference):
    """{(position, the K&R formal's declared type)} at the knr_promotion positions: a landing that narrows another
    formal or retypes a narrowed one at a site BASE already had as knr_promotion adds a pair, and is new."""
    if entry[2] != 'decl':
        return frozenset()
    return frozenset((i, reference.declared[i - 1]) for i in knr_promoted_positions(entry, reference))


def knr_promoted_positions(entry, reference):
    """1-based positions where a prototype agrees with a K&R definition only by the default promotions: it spells
    the promoted type (int) where the definition declares a narrower one (s16).  The calling convention agrees
    (ISO C allows only this prototype in scope of that definition), the types do not: the kind `knr_promotion`
    (report-only unless --fail-knr), never `parameter N`.  A prototype spelling the narrow type itself agrees
    (knr_view: GNU C lets it override the old-style definition, which is then the prototyped one, cdk c-decl.c);
    any other type is a `parameter N` disagreement."""
    if not isinstance(reference, KnrEntry) or entry[4] is None or reference[4] is None \
            or len(entry[4]) != len(reference[4]):
        return []
    return [i for i in reference.narrowed if entry[4][i - 1] == reference[4][i - 1]]


def site_types(entry, reference):
    """{kind: (declared, reference)} for every position a kind can name, against one reference: `return`, `count`
    (the two parameter counts) and `parameter N` over the longer list (None where a list has no such position).
    An unprototyped `()` on either side has no count or parameter positions."""
    reference = knr_view(entry, reference)
    types = {'return': (entry[3], reference[3])}
    params, ref_params = entry[4], reference[4]
    if params is not None and ref_params is not None:
        types['count'] = (str(len(params)), str(len(ref_params)))
        for i in range(max(len(params), len(ref_params))):
            types[f'parameter {i + 1}'] = (params[i] if i < len(params) else None,
                                           ref_params[i] if i < len(ref_params) else None)
    return types


def changed_positions(kinds, types, base_kinds, base_types):
    """[(kind, BASE pair, HEAD pair)] for each kind the site has on BASE or HEAD whose (declared, reference) pair
    differs between them: the same kind set can hide another wrong type at a position."""
    out = []
    for kind in sorted((set(kinds) | set(base_kinds)) - {'unprototyped', KNR_KIND}, key=kind_order):
        before, after = (base_types or {}).get(kind), (types or {}).get(kind)
        if before != after:
            out.append((kind, before, after))
    return out


def kind_order(k):
    return (k != 'return', k != 'count', int(k.split()[1]) if k.startswith('parameter ') else 0, k)


def show_pair(kind, pair):
    if pair is None:
        return 'no such position'
    declared, reference = ('none' if t is None else t for t in pair)
    if kind == 'count':
        return f'{declared} parameters against {reference}'
    return f'{declared} against {reference}'


def show_kinds(kinds):
    order = lambda k: (k != 'return', k != 'count', int(k.split()[1]) if k.startswith('parameter ') else 0, k)
    return ', '.join(sorted(kinds, key=order)) or 'none'


def void_stale_params(declaration, reference):
    """Positions where the declaration says `void *` and the definition a specific data pointer."""
    params, ref_params = declaration[4], reference[4]
    if params is None or ref_params is None or len(params) != len(ref_params) or declaration[3] != reference[3]:
        return []
    return [i for i, (a, b) in enumerate(zip(params, ref_params))
            if a in ('void*', 'const void*') and b != a and b.endswith('*') and '(' not in b
            and b.replace('const ', '').replace('volatile ', '') != 'void*']


def show_signature(entry):
    """`ret name(params)`; a K&R definition shows its promoted formals and, when a formal is narrower than its
    promotion, `[K&R: declared types]` after them (so its text never equals a prototype's: the types differ)."""
    name, _, _, ret, params, _ = entry
    inner = '()' if params is None else '(' + (', '.join(params) or 'void') + ')'
    if isinstance(entry, KnrEntry) and entry.narrowed:
        inner += ' [K&R: ' + ', '.join(entry.declared) + ']'
    return f'{ret} {name}{inner}'


def check_tree(root, names, files=None):
    """Disagreements: list of dicts(name, file, line, declared, expected, expected_at)."""
    return scan_tree(root, names, files)[0]


def scan_tree(root, names, files=None, model=None):
    """(disagreements, void candidates): the second list holds declarations that agree only because
    a data pointer converts to `void *`; each row also carries the definition's signature."""
    problems, candidates, _ = scan_sites(root, names, files, model)
    return problems, candidates


ANY_REFERENCE = 'any definition (no image told)'
EVERY_NAME = object()           # scan_sites(names=EVERY_NAME): every routine name declared or defined in the tree


def tree_model(root, model=None):
    """The RegionModel that tells a file's images for the tree at root: model (the repository's, loaded once by
    the caller) re-pointed at root, else the tree's own ledger and link graph, else one with no images (include
    relations only)."""
    root = Path(root)
    if model is not None:
        return model.at(root)
    loaded = RegionModel.load(root) if (root / 'ledger/instance_load_regions.jsonl').is_file() else None
    return loaded or RegionModel([], {}, root)


def own_references(file, name, refs, model, path_map=None):
    """(the definitions a declaration at `file` refers to, how they were told) when the name is defined in
    several files (placed copies or several routines of one name in several images, with different formals):

      own file  the declaring file defines the name itself;
      header    the header mirrors the defining source (include/X/y.h for src/X/y.c);
      includer  files that include the header directly and name the routine define it;
      image     the declaring file (a header: the files that include it and name the routine) is built into
                images (link graph and instance ledger) that hold these definitions and not the others (only
                when one of the declaring images holds a definition: a call from an image without one goes to
                another loaded image; a definition whose own images the link graph does not tell is never
                ruled out);
    else every definition, and the row says so (ANY_REFERENCE).  path_map maps the tree's paths to the paths the
    model knows (a renamed file on BASE)."""
    files = sorted({f for f, _ in refs})
    if len(files) < 2:
        return refs, None
    def pick(chosen, how):
        subset = [(f, e) for f, e in refs if f in chosen]
        return (subset, how) if subset and len(subset) < len(refs) else None
    found = pick({file}, 'own file')
    if found:
        return found
    if file.startswith('include/'):
        mirror = 'src/' + file[len('include/'):-2] + '.c' if file.endswith('.h') else None
        found = mirror and pick({mirror}, 'header of the defining file')
        if found:
            return found
        users = model.includers(file, name) if model is not None else set()
        found = pick(users, 'defined by a file that includes the header')
        if found:
            return found
        declaring = sorted(users)
    else:
        declaring = [file]
    if model is not None and model.instances:
        known = lambda rel: (path_map or {}).get(rel, rel)
        images = {i for rel in declaring for i in model.images_of(known(rel))[0]}
        if images:
            # only when the declaring image holds a definition itself (a call from an image without one goes to
            # another loaded image: the engine, the resident program); a definition whose own images the link
            # graph does not tell (a module without placement) is never ruled out
            hits = {f for f in files if images & model.images_of(known(f))[0]}
            found = hits and pick(hits | {f for f in files if not model.images_of(known(f))[0]},
                                  'image of the declaring file')
            if found:
                return found
    return refs, ANY_REFERENCE


def scan_sites(root, names, files=None, model=None, path_map=None):
    """(disagreements, void candidates, sites): sites maps (file, name) to every declaration and definition of
    the name in that file, in line order, each a dict(line, declared, kinds); kinds are the disagreement kinds
    against the closest reference (the one with the fewest kinds), empty when the site agrees.  A disagreement
    row carries the same `kinds`.  A name defined in several files is compared with the definitions of the
    declaring file's own image (own_references; model: a RegionModel for the images, path_map: see there);
    `reference` in the rows says how they were told, ANY_REFERENCE when no image could be."""
    root = Path(root)
    every = names is EVERY_NAME                   # the whole tree: each file's own names
    names = set() if every else set(names)
    sites = collections.defaultdict(list)
    if not names and not every:
        return [], [], sites
    aliases = scalar_aliases(root)
    needle = None if every else re.compile(r'\b(?:' + '|'.join(re.escape(n) for n in sorted(names)) + r')\s*\(')
    per_name = collections.defaultdict(list)       # name -> [(file, entry)]
    paths = files if files is not None else sorted(
        p.relative_to(root).as_posix() for top in ('src', 'include') if (root / top).is_dir()
        for p in (root / top).rglob('*') if p.suffix in C.SOURCE_SUFFIXES and p.is_file())
    scopes = {}                                   # (file, line) -> enclosing function of a block-scope declaration
    for rel in paths:
        text = (root / rel).read_text(errors='replace')
        if every:
            wanted = set(NAME_PAREN.findall(C.strip_comments(text))) - C.STOP - KEYWORD_HEADS
        elif not needle.search(text):
            continue
        found = declarations(text, wanted if every else names, aliases)
        bodies = function_bodies(text) if any(e[2] == 'decl' for e in found) else []
        for entry in found:
            per_name[entry[0]].append((rel, entry))
            if entry[2] == 'decl':
                scopes[(rel, entry[1])] = enclosing_function(bodies, entry[1])
    problems, candidates = [], []
    tree = None
    for name, entries in sorted(per_name.items()):
        static_files = {f for f, e in entries if e[2] == 'def' and e[5]}
        global_defs = [(f, e) for f, e in entries if e[2] == 'def' and not e[5]]
        if global_defs:
            refs = global_defs
        else:
            # a library function: its include/sdk prototype is the contract (decision 54; owner 11-02);
            # other names without a C definition fall back to every prototype under include/
            refs = [(f, e) for f, e in entries if f.startswith('include/sdk/')] or \
                [(f, e) for f, e in entries if f.startswith('include/')]
        several = global_defs and len({f for f, _ in global_defs}) > 1
        if several and tree is None:
            tree = tree_model(root, model)
        for file, entry in entries:
            told = None
            if file in static_files:
                own = [e for f, e in entries if f == file and e[2] == 'def' and e[5]]
                reference = own
                where = [file] * len(own)
            else:
                chosen, told = own_references(file, name, refs, tree, path_map) if several else (refs, None)
                reference = [e for _, e in chosen]
                where = [f'{f}:{e[1]}' for f, e in chosen]
            # the closest reference: one it agrees with first, then the fewest kinds
            ranked = sorted(range(len(reference)), key=lambda i: (bool(disagreement_kinds(entry, reference[i])),
                                                                  len(site_kinds(entry, reference[i])), i))
            closest = ranked[0] if ranked else None
            kinds = site_kinds(entry, reference[closest]) if ranked else frozenset()
            types = site_types(entry, reference[closest]) if ranked else {}
            at = None if closest is None else (
                where[closest] if ':' in where[closest] else f'{where[closest]}:{reference[closest][1]}')
            # with several candidate definitions, the kinds and types against each (by its file): BASE and HEAD
            # compare per position against the same definition even when the closest one switched
            by_reference = {where[i].split(':')[0]: (site_kinds(entry, reference[i]), site_types(entry, reference[i]))
                            for i in range(len(reference))} if len(reference) > 1 else {}
            sites[(file, name)].append(dict(
                name=name, file=file, line=entry[1], declared=show_signature(entry), kinds=kinds, types=types, entry=entry, defined=bool(global_defs) or file in static_files,
                expected=show_signature(reference[closest]) if ranked else None, expected_at=at, reference=told,
                scope=scopes.get((file, entry[1])), by_reference=by_reference,
                knr=knr_pairs(entry, reference[closest]) if ranked else frozenset()))
            if reference and any(agrees(entry, r) for r in reference):
                stale = [r for r in reference if void_stale_params(entry, r)]
                if stale and entry[2] == 'decl':
                    index = reference.index(stale[0])
                    candidates.append(dict(name=name, file=file, line=entry[1], declared=show_signature(entry),
                                           expected=show_signature(stale[0]), expected_at=where[index],
                                           definition=show_signature(stale[0]), reference=told))
                continue
            if not reference:
                continue
            # the definition shown is the closest one, whose kinds the row carries
            problems.append(dict(name=name, file=file, line=entry[1], declared=show_signature(entry),
                                 expected=show_signature(reference[closest]), expected_at=at,
                                 kinds=kinds, types=types, reference=told))
    for found in sites.values():
        found.sort(key=lambda s: s['line'])
    return problems, candidates, sites


def changed_function_names(root, base, head):
    """Names whose top-level declaration set changed (lint_closure.changed_signatures) plus the names whose
    declarations of any scope changed (declaration_change_names)."""
    rows = C.changes(root, base, head)
    names = set()
    for _, old, new in rows:
        names |= C.changed_signatures(C.show(root, base, old) if old else None,
                                      C.show(root, head, new) if new else None)
    return (names | declaration_change_names(root, base, head, rows)) - C.STOP


NAME_PAREN = re.compile(r'\b([A-Za-z_]\w*)\s*\(')


def declaration_shapes(text):
    """Counter of (name, kind, return, params, static, enclosing function) over the declarations and definitions
    of any scope in a file's text (block-scope `extern` lines included); line numbers are dropped, so a moved line
    is no change, but a block-scope declaration moved into another function is."""
    if not text:
        return collections.Counter()
    names = set(NAME_PAREN.findall(C.strip_comments(text))) - C.STOP - KEYWORD_HEADS
    found = declarations(text, names, {})
    bodies = function_bodies(text) if any(e[2] == 'decl' for e in found) else []
    return collections.Counter((e[0], e[2], e[3], None if e[4] is None else tuple(e[4]), e[5],
                                enclosing_function(bodies, e[1]) if e[2] == 'decl' else None,
                                getattr(e, 'declared', None))       # a K&R definition's declaration list
                               for e in found)


def declaration_change_names(root, base, head, rows=None):
    """Names whose declarations of any scope differ between BASE and HEAD in a changed file: a block-scope
    declaration added, removed or respelled (`s16 f();` for `s16 f(s32 a);`) changes no top-level signature."""
    names = set()
    for _, old, new in rows if rows is not None else C.changes(root, base, head):
        before = declaration_shapes(C.show(root, base, old) if old else None)
        after = declaration_shapes(C.show(root, head, new) if new else None)
        names |= {shape[0] for shape in (before - after) + (after - before)}
    return names - C.STOP


def function_renames(root, base, head_tree=None):
    """{new name: {old names}} for config/names.tsv rows HEAD adds for an address BASE already named.

    A per-image rename keeps the address (func_<addr> column) and gives one image's function a new
    spelling, so a declaration that disagreed on BASE under the old spelling is the same declaration."""
    def pairs(text):
        out = set()
        for raw in text.splitlines():
            cols = raw.split('#', 1)[0].split('\t')
            if len(cols) >= 3 and cols[1].strip() and cols[2].strip():
                out.add((cols[1].strip(), cols[2].strip()))
        return out
    try:
        before = pairs(subprocess.run(['git', '-C', str(root), 'show', f'{base}:config/names.tsv'],
                                      capture_output=True, text=True, check=True).stdout)
    except subprocess.CalledProcessError:
        return {}
    table = Path(head_tree or root) / 'config/names.tsv'
    if not table.is_file():
        table = Path(root) / 'config/names.tsv'
    after = pairs(table.read_text()) if table.is_file() else set()
    by_symbol = collections.defaultdict(set)
    for symbol, name in before:
        by_symbol[symbol].add(name)
    result = collections.defaultdict(set)
    for symbol, name in after - before:
        result[name] |= by_symbol.get(symbol, {symbol}) - {name}      # without a row BASE spelled the symbol itself
    return {k: v for k, v in result.items() if v}


def line_blocks(base_text, head_text):
    """The BASE..HEAD line diff as [(tag, BASE lines [i1, i2), HEAD lines [j1, j2))], 1-based; None when equal."""
    if base_text == head_text:
        return None
    import difflib
    matcher = difflib.SequenceMatcher(None, base_text.splitlines(), head_text.splitlines(), autojunk=False)
    return [(tag, i1 + 1, i2 + 1, j1 + 1, j2 + 1) for tag, i1, i2, j1, j2 in matcher.get_opcodes()]


def function_bodies(text):
    """[(first line, last line, name)] of the function bodies in a file: top-level brace blocks whose head ends
    with a parameter list (attributes and K&R parameter declarations allowed), the name the identifier before it."""
    clean = '\n'.join(' ' * len(l) if l.lstrip().startswith('#') else l
                      for l in C.strip_comments(text).replace('\\\n', ' \n').split('\n'))
    bodies, depth, start = [], 0, None
    for i, ch in enumerate(clean):
        if ch == '{':
            if depth == 0:
                start = i
            depth += 1
        elif ch == '}' and depth:
            depth -= 1
            if depth == 0 and start is not None:
                head = clean[max(clean.rfind(';', 0, start), clean.rfind('}', 0, start)) + 1:start]
                head = re.sub(r'__attribute__\s*\(\(.*?\)\)', ' ', head, flags=re.S)
                match = re.search(r'([A-Za-z_]\w*)\s*$', head[:head.find('(')]) if '(' in head and ')' in head else None
                if match and match[1] not in KEYWORD_HEADS and '=' not in head:
                    bodies.append((clean.count('\n', 0, start) + 1, clean.count('\n', 0, i) + 1, match[1]))
                start = None
    return bodies


def enclosing_function(bodies, line):
    """Name of the function whose body holds the line, None at file scope."""
    for first, last, name in bodies:
        if first <= line <= last:
            return name
    return None


def same_scope(head_site, base_site, function_renames=None):
    """Whether a BASE site can be the same declaration as a HEAD site by where it stands: the same enclosing
    function (or a renamed spelling of it), or a file-scope declaration moved into a function (it then reaches
    fewer calls, never new ones).  A block-scope declaration never pairs with one in another function or with a
    file-scope one: its calls are other calls."""
    head, base = head_site.get('scope'), base_site.get('scope')
    if head == base or base is None:
        return True
    return head is not None and base in (function_renames or {}).get(head, ())


def pair_sites(head_sites, base_sites, blocks, function_renames=None):
    """[BASE site or None] for each HEAD site of one name in one file, following the line diff: a site on an
    unchanged line pairs with the site on the line it came from; inside a changed run the sites of both sides
    pair in order; the sites left on both sides then pair in order when as many are left on each side (a
    declaration moved within the file); a HEAD site left over did not exist on BASE.  Outside unchanged lines
    two sites pair only when they stand in the same enclosing function (same_scope): two routines of one file
    that each declare the name are not mixed up."""
    paired, used = [None] * len(head_sites), set()

    def take(index, match):
        paired[index] = match
        used.add(id(match))

    if blocks is None:
        by_line = {s['line']: s for s in base_sites}
        for index, site in enumerate(head_sites):
            if site['line'] in by_line:
                take(index, by_line[site['line']])
        blocks = ()
    for tag, i1, i2, j1, j2 in blocks:
        heads = [i for i, s in enumerate(head_sites) if j1 <= s['line'] < j2 and paired[i] is None]
        bases = [s for s in base_sites if i1 <= s['line'] < i2 and id(s) not in used]
        if tag == 'equal':
            by_line = {s['line']: s for s in bases}
            for index in heads:
                match = by_line.get(head_sites[index]['line'] - j1 + i1)
                if match is not None:
                    take(index, match)
        elif tag == 'replace':
            for index in heads:
                match = next((s for s in bases if id(s) not in used
                              and same_scope(head_sites[index], s, function_renames)), None)
                if match is not None:
                    take(index, match)
    groups = collections.defaultdict(lambda: ([], []))
    for index, site in enumerate(head_sites):
        if paired[index] is None:
            groups[site.get('scope')][0].append(index)
    for site in base_sites:
        if id(site) not in used:
            groups[site.get('scope')][1].append(site)
    for scope, (left_head, left_base) in groups.items():
        if left_head and len(left_head) == len(left_base):
            for index, site in zip(left_head, left_base):
                paired[index] = site
                used.add(id(site))
    # a file-scope declaration moved into a function, or a function renamed: pair what is left the same way
    left_head = [i for i, p in enumerate(paired) if p is None]
    left_base = [s for s in base_sites if id(s) not in used]
    if left_head and len(left_head) == len(left_base) and all(
            same_scope(head_sites[i], s, function_renames) for i, s in zip(left_head, left_base)):
        for index, site in zip(left_head, left_base):
            paired[index] = site
    return paired


def split_sites(base_tree, head_tree, names, renames=None, function_renames=None, model=None):
    """(HEAD disagreements, HEAD sites): every HEAD site of the names gets `base` (its BASE site: same file,
    following a renamed file and a renamed function, its line followed through the diff) and `base_kinds`.
    model: the repository's RegionModel (images of the files, HEAD paths), see own_references; without one, the
    HEAD tree's own ledger and link graph are read once and serve both sides (a materialised BASE has none, and
    the two sides must tell their references by the same rule)."""
    model = model if model is not None else tree_model(head_tree)
    problems, _, head = scan_sites(head_tree, names, model=model)
    back = {new: old for new, old in (renames or {}).items()}
    spellings = function_renames or {}
    base_names = set(names) | {old for name in names for old in spellings.get(name, ())}
    _, _, base = scan_sites(base_tree, base_names, model=model, path_map={old: new for new, old in back.items()})
    texts = {}

    def text(tree, rel):
        key = (str(tree), rel)
        if key not in texts:
            try:
                texts[key] = (Path(tree) / rel).read_text(errors='replace')
            except OSError:
                texts[key] = ''
        return texts[key]

    for (file, name), sites in head.items():
        base_file = back.get(file, file)
        base_sites = sorted((s for n in [name] + sorted(spellings.get(name, ())) for s in base.get((base_file, n), ())),
                            key=lambda s: s['line'])
        blocks = line_blocks(text(base_tree, base_file), text(head_tree, file)) if base_sites else ()
        for site, before in zip(sites, pair_sites(sites, base_sites, blocks, spellings)):
            site['base'] = before
            site['base_kinds'] = before['kinds'] if before else frozenset()
    return problems, head


def new_problems(base_tree, head_tree, names, renames=None, function_renames=None, model=None):
    """(new, existing): HEAD disagreements split by whether the site gained a disagreement kind.

    A disagreement is NEW when its declaration site (file + name, the line followed through the diff) has a
    kind (return, count, parameter N: disagreement_kinds) that the same site did not have on BASE, or the site
    did not exist on BASE.  A change of the definition or the declaration that leaves the site's set of kinds
    equal or smaller is existing (`base_kinds` and `base_declared` say what BASE had).  renames maps renamed
    files back to their BASE path; function_renames maps a function's new spelling to its BASE spellings
    (function_renames()), so a declaration that only changed its name with its definition's rename is the
    same site."""
    return split_change(base_tree, head_tree, names, renames, function_renames, model)[:2]


def split_change(base_tree, head_tree, names, renames=None, function_renames=None, model=None, knr=None):
    """(new, existing, unprototyped new, unprototyped existing): new_problems' split, plus the declarations that
    agree with their reference only because their parameter list is empty `()` while the reference has
    parameters (kind `unprototyped`, see site_kinds), split by the same rule: new when the site did not have the
    kind on BASE.  A disagreement that is also unprototyped is in the first two lists.

    A site whose kinds are those of BASE or fewer is compared per position (site_types): when the (declared,
    reference) pair of a kind it has on BASE or HEAD differs, the row carries `changed` [(kind, BASE pair, HEAD
    pair)]; it goes to the first list (`changed_fails`) when a changed position still disagrees on HEAD (another
    wrong type at the same position), and stays in the second when every changed position now agrees.

    knr: a list that receives (new, existing) lists of the sites with the kind `knr_promotion` (a prototype that
    agrees with a K&R definition only by the default promotions, knr_promoted_positions), split by the same rule.
    That kind alone never makes a disagreement new: it is report-only unless the caller fails on knr's new list."""
    problems, sites = split_sites(base_tree, head_tree, names, renames, function_renames, model)
    new, existing, unproto_new, unproto_existing = [], [], [], []

    def mark(row, site):
        row['base_kinds'] = site['base_kinds']
        row['base_declared'] = site['base']['declared'] if site['base'] else None
        row['base_types'] = site['base']['types'] if site['base'] else {}
        return bool(row['kinds'] - site['base_kinds'] - {KNR_KIND})

    at = {(s['file'], s['name'], s['line']): s for found in sites.values() for s in found}
    forward = {old: new for new, old in (renames or {}).items()}
    for p in problems:
        site = at[(p['file'], p['name'], p['line'])]
        if mark(p, site):
            new.append(p)
            continue
        # same kinds or fewer: compare the types per position; a position that still disagrees with other types
        # than on BASE fails (CHANGED DISAGREEMENT), one that now agrees is printed and passes.  With several
        # candidate definitions the comparison is against the definition BASE's site was compared with, when
        # HEAD still has it among the candidates (the closest one can switch when the declaration improves).
        kinds, types = p['kinds'], p.get('types')
        before = (site['base'] or {}).get('expected_at')
        same = site.get('by_reference', {}).get(forward.get(before.split(':')[0], before.split(':')[0])) if before else None
        if same:
            kinds, types = same
        changed = changed_positions(kinds, types, p['base_kinds'], p['base_types'])
        if changed:
            p['changed'] = changed
            p['changed_fails'] = any(kind in kinds for kind, _, _ in changed)
        (new if p.get('changed_fails') else existing).append(p)
    flagged = {(p['file'], p['name'], p['line']) for p in problems}
    for key, site in sorted(at.items()):
        if key not in flagged and 'unprototyped' in site['kinds']:
            row = dict(site)
            (unproto_new if mark(row, site) else unproto_existing).append(row)
    if knr is not None:
        knr_new, knr_existing = [], []
        for key, site in sorted(at.items()):
            if KNR_KIND in site['kinds']:
                before = (site['base'] or {}).get('knr', frozenset())
                (knr_new if site.get('knr', frozenset()) - before else knr_existing).append(dict(site))
        knr.extend([knr_new, knr_existing])
    return new, existing, unproto_new, unproto_existing


def void_pointer_stale(base_tree, head_tree, names, renames=None, model=None):
    """HEAD declarations that say `void *` where the definition takes a record pointer, when the
    declaration is new or its definition's signature differs from BASE's."""
    model = model if model is not None else tree_model(head_tree)
    candidates = scan_tree(head_tree, names, model=model)[1]
    if not candidates:
        return []
    back = dict(renames or {})
    base_decls = {(p['file'], p['name'], p['declared']) for p in scan_tree(base_tree, names, model=model)[1]}
    base_sigs = base_signatures(base_tree, names)
    out = []
    for p in candidates:
        declaration_unchanged = (back.get(p['file'], p['file']), p['name'], p['declared']) in base_decls
        definition_changed = p['definition'] not in base_sigs.get(p['name'], ())
        if not declaration_unchanged or definition_changed:
            out.append(p)
    return out


def base_signatures(tree, names):
    """{name: set of definition signatures} for the wanted names under tree."""
    tree = Path(tree)
    aliases = scalar_aliases(tree)
    found = collections.defaultdict(set)
    needle = re.compile(r'\b(?:' + '|'.join(re.escape(n) for n in sorted(names)) + r')\s*\(')
    for top in ('src', 'include'):
        for path in sorted((tree / top).rglob('*')) if (tree / top).is_dir() else ():
            if path.suffix in C.SOURCE_SUFFIXES and path.is_file():
                text = path.read_text(errors='replace')
                if needle.search(text):
                    for entry in declarations(text, set(names), aliases):
                        if entry[2] == 'def':
                            found[entry[0]].add(show_signature(entry))
    return found


def show_reference(p):
    """The row's note on how a name defined in several files got its reference (own_references)."""
    return f" [reference: {p['reference']}]" if p.get('reference') else ''


def format_void(p):
    return (f"VOID POINTER STALE {p['file']}:{p['line']}: {p['name']} declared as `{p['declared']}`, "
            f"definition takes a record pointer `{p['expected']}` ({p['expected_at']}){show_reference(p)}")


def format_problem(p):
    kinds = f" [kinds: {show_kinds(p['kinds'])}]" if 'kinds' in p else ''
    if 'base_kinds' in p:
        kinds += f" [on BASE: {show_kinds(p['base_kinds']) if p.get('base_declared') else 'no such site'}]"
    return (f"STALE DECLARATION {p['file']}:{p['line']}: {p['name']} declared as `{p['declared']}`, "
            f"definition is `{p['expected']}` ({p['expected_at']}){kinds}{show_reference(p)}")


def format_changed(p):
    pairs = '; '.join(f"{kind}: was {show_pair(kind, before)}, now {show_pair(kind, after)}"
                      for kind, before, after in p['changed'])
    verdict = ('failing: a position still disagrees with another type' if p.get('changed_fails')
               else 'not failing: the changed positions now agree')
    return (f"CHANGED DISAGREEMENT {p['file']}:{p['line']}: {p['name']} declared as `{p['declared']}`, "
            f"definition is `{p['expected']}` ({p['expected_at']}) [kinds: {show_kinds(p['kinds'])}; "
            f"on BASE: {show_kinds(p['base_kinds'])}; on BASE `{p.get('base_declared')}`] [{pairs}] [{verdict}]"
            f"{show_reference(p)}")


def format_existing(p):
    if p.get('changed'):
        return format_changed(p)
    changed = '' if p.get('base_declared') == p['declared'] else f"; on BASE `{p.get('base_declared')}`"
    return (f"ALREADY DISAGREED {p['file']}:{p['line']}: {p['name']} declared as `{p['declared']}`, "
            f"definition is `{p['expected']}` ({p['expected_at']}) [kinds: {show_kinds(p['kinds'])}; "
            f"on BASE: {show_kinds(p['base_kinds'])}{changed}]{show_reference(p)}")


def format_unprototyped(p):
    return (f"UNPROTOTYPED DECLARATION {p['file']}:{p['line']}: {p['name']} declared as `{p['declared']}` "
            f"(empty parentheses), definition is `{p['expected']}` ({p['expected_at']}) "
            f"[on BASE: {show_kinds(p['base_kinds']) if p.get('base_declared') else 'no such site'}]"
            f"{show_reference(p)}")


def format_knr(p):
    return (f"K&R PROMOTION {p['file']}:{p['line']}: {p['name']} declared as `{p['declared']}`, the K&R definition "
            f"is `{p['expected']}` ({p['expected_at']}): the calling convention agrees, the declared types do not "
            f"[on BASE: {show_kinds(p['base_kinds']) if p.get('base') else 'no such site'}]{show_reference(p)}")


def recorded_return_widths(problems, tree, root, head='HEAD'):
    """(the problems that stay, those a prototype-floor row records): the site disagrees anew in the return type
    only, both types are integers of different widths, and the row of its name has a `blocking` entry with the
    reason return_width, this file and this return type.  The rows are those of the HEAD tree; a tree without the
    ledger (src/ and include/ taken out of a commit) asks the commit."""
    import json
    if not problems:
        return [], []
    if (Path(tree) / FLOORS).is_file():
        text = (Path(tree) / FLOORS).read_text()
    else:
        text = subprocess.run(['git', '-C', str(root), 'show', f'{head}:{FLOORS}'], capture_output=True, text=True).stdout
    aliases, held = scalar_aliases(tree), set()
    for row in map(json.loads, filter(str.strip, text.splitlines())):
        for b in row.get('blocking') or ():
            if b.get('reason') == 'return_width' and b.get('spelling'):
                words = re.split(r'\b%s\b' % re.escape(row['name']), b['spelling'])[0].split()
                held.add((row['name'], b.get('declaration') or b.get('path'),
                          normalize_type(' '.join(w for w in words if w != 'extern'), aliases)))
    stay, recorded = [], []
    for p in problems:
        anew = {kind for kind, _, _ in p['changed']} if p.get('changed') else p['kinds'] - p.get('base_kinds', frozenset())
        declared, reference = (p.get('types') or {}).get('return', (None, None))
        widths = [SCALAR_SIZE[x] for x in (declared, reference) if x in SIGN_FAMILY]
        ok = anew == {'return'} and len(set(widths)) == 2 and (p['name'], p['file'], declared) in held
        (recorded if ok else stay).append(p)
    return stay, recorded


def report(problems, existing=(), out=None, void=(), fail_void=False, unprototyped=(), unprototyped_existing=(),
           knr=(), knr_existing=(), fail_knr=False, recorded=()):
    out = out or sys.stdout
    for p in recorded:
        print(f"RECORDED RETURN WIDTH {p['file']}:{p['line']}: {p['name']} declared as `{p['declared']}`, definition is "
              f"`{p['expected']}` ({p['expected_at']}) [not failing: {FLOORS} has the row]", file=out)
    for p in problems:
        print(format_changed(p) if p.get('changed') else format_problem(p), file=out)
    for p in existing:
        if 'base_kinds' in p:
            print(format_existing(p), file=out)
    for p in unprototyped:
        print(format_unprototyped(p), file=out)
    for p in void:
        print(format_void(p), file=out)
    for p in knr:
        print(format_knr(p), file=out)
    failing = bool(problems) or bool(unprototyped) or (fail_void and bool(void)) or (fail_knr and bool(knr))
    changed = [p for p in list(problems) + list(existing) if p.get('changed')]
    print(f'declaration agreement {"FAIL" if failing else "PASS"}: '
          f'{sum(1 for p in problems if not p.get("changed"))} new disagreeing '
          f'declarations ({sum(1 for p in existing if not p.get("changed"))} already disagreed on BASE, not failing); '
          f'unprototyped {len(unprototyped)} new ({len(unprototyped_existing)} already on BASE, not failing); '
          f'changed disagreements {len(changed)} ({sum(1 for p in changed if p.get("changed_fails"))} failing); '
          f'void_pointer_stale {len(void)} ({"failing" if fail_void else "report-only"}); '
          f'knr_promotion {len(knr)} new ({"failing" if fail_knr else "report-only"}; '
          f'{len(knr_existing)} already on BASE, not failing)'
          + (f'; recorded return widths {len(recorded)}, not failing' if recorded else ''), file=out)
    return 1 if failing else 0


def check_change(root, base, head_tree, names, renames=None, out=None, base_tree=None, fail_void=False, data=True,
                 fail_knr=False, head='HEAD'):
    """Entry point for lint_closure: exit code 1 when a changed function has a new stale declaration.

    base_tree is an already materialised BASE (lint_closure's); without it BASE is extracted here."""
    import tempfile
    with tempfile.TemporaryDirectory(prefix='decl_agreement.') as temporary:
        if base_tree is None:
            try:
                base_tree = C.materialize(root, base, Path(temporary) / 'base')
            except subprocess.CalledProcessError:     # BASE has no src/ or include/: nothing to compare
                base_tree = Path(temporary) / 'base'
                base_tree.mkdir(exist_ok=True)
        if names:
            model = RegionModel.load(root)
            knr = []
            new, existing, unproto, unproto_existing = split_change(
                base_tree, head_tree, names, renames, function_renames(root, base, head_tree), model, knr=knr)
            void = void_pointer_stale(base_tree, head_tree, names, renames, model)
        else:
            new, existing, unproto, unproto_existing, void, knr = [], [], [], [], (), [(), ()]
        new, recorded = recorded_return_widths(new, head_tree, root, head)
        code = report(new, existing, out, void, fail_void, unproto, unproto_existing, knr[0], knr[1], fail_knr, recorded)
        if data:
            code |= check_data(root, head_tree, base_tree, out, base=base, head=head)
    return code


EMPTY_PARENTHESES = re.compile(r'\b([A-Za-z_]\w*)\s*\(\s*\)\s*;')


def unprototyped_census(root):
    """Every declaration site of the tree with the kind `unprototyped` (agreeing or not otherwise), in file order."""
    root = Path(root)
    names = set()
    for rel in data_files(root):
        text = (root / rel).read_text(errors='replace')
        if '()' in text.replace(' ', ''):
            names.update(EMPTY_PARENTHESES.findall(C.strip_comments(text)))
    _, _, sites = scan_sites(root, names - C.STOP)
    return sorted((s for found in sites.values() for s in found if 'unprototyped' in s['kinds']),
                  key=lambda s: (s['file'], s['line']))


FLOORS = 'ledger/prototype_floors.jsonl'


def covering_rows(paths):
    """[(name, file or None, source)] from holds or accept TSVs: a header row names its columns (the name in
    `name` or `function`, the site in `file` or `site`, `path:line` or a path); without one, column 1 is the name
    and column 2 the site.  Lines starting with `#` are comments."""
    rows = []
    for path in paths or ():
        lines = [l for l in Path(path).read_text(errors='replace').splitlines() if l.strip() and not l.startswith('#')]
        if not lines:
            continue
        head = [c.strip().lower() for c in lines[0].split('\t')]
        named = next((head.index(k) for k in ('name', 'function') if k in head), None)
        if named is not None:
            sited = next((head.index(k) for k in ('file', 'site') if k in head), None)
            lines = lines[1:]
        else:
            named, sited = 0, 1
        for line in lines:
            cells = line.split('\t')
            name = cells[named].strip() if named < len(cells) else ''
            site = cells[sited].strip() if sited is not None and sited < len(cells) else ''
            if name:
                rows.append((name, site.split(':')[0] or None, str(path)))
    return rows


def disagreement_coverage(root, covered=(), model=None):
    """Every declaration site of the tree that disagrees with its reference (check_tree over every name), each
    with how it is written down: a prototype-floor row of the name (ledger/prototype_floors.jsonl; `floor_site`
    says whether the row's blocking entries cite the site's file), else a holds or accept row that names the
    routine (and, when the row gives a site, its file).  A site with neither is UNCOVERED."""
    import json
    root = Path(root)
    floors = {}
    if (root / FLOORS).is_file():
        for line in (root / FLOORS).read_text().splitlines():
            if line.strip():
                row = json.loads(line)
                floors[row['name']] = {b.get('declaration') or b.get('path') for b in row.get('blocking') or ()}
    given = covering_rows(covered)
    problems = scan_sites(root, EVERY_NAME, model=model)[0]
    for p in problems:
        cited = floors.get(p['name'])
        p['floor'] = cited is not None
        p['floor_site'] = bool(cited) and p['file'] in cited
        held = [src for name, site, src in given if name == p['name'] and (site is None or site == p['file'])]
        p['covered_by'] = 'floor' if p['floor'] else (held[0] if held else '')
    return sorted(problems, key=lambda p: (p['file'], p['line']))


def print_disagreement_coverage(root, covered=(), out_path=None, fail=False):
    rows = disagreement_coverage(root, covered, RegionModel.load(root))
    uncovered = [p for p in rows if not p['covered_by']]
    for p in uncovered:
        print(f"UNCOVERED DISAGREEMENT {p['file']}:{p['line']}: {p['name']} declared as `{p['declared']}`, "
              f"definition is `{p['expected']}` ({p['expected_at']}) [kinds: {show_kinds(p['kinds'])}]"
              f"{show_reference(p)}")
    if out_path:
        out_path = Path(out_path)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        with out_path.open('w') as stream:
            stream.write('site\tname\tdeclared\tdefinition\tdefinition_at\tkinds\treference\tfloor_row\t'
                         'floor_cites_site\tcovered_by\tstatus\n')
            for p in rows:
                stream.write('\t'.join([f"{p['file']}:{p['line']}", p['name'], p['declared'], p['expected'],
                                        p['expected_at'], show_kinds(p['kinds']), p.get('reference') or '',
                                        'yes' if p['floor'] else 'no', 'yes' if p['floor_site'] else 'no',
                                        p['covered_by'], 'covered' if p['covered_by'] else 'UNCOVERED']) + '\n')
    floor = [p for p in rows if p['floor']]
    print(f"disagreement coverage {'FAIL' if fail and uncovered else 'PASS'}: {len(rows)} disagreeing declaration "
          f"sites of {len({p['name'] for p in rows})} names; floor rows (by name) {len(floor)} "
          f"({sum(1 for p in floor if p['floor_site'])} citing the site's file); holds or accept rows "
          f"{sum(1 for p in rows if p['covered_by'] and not p['floor'])}; UNCOVERED {len(uncovered)} sites of "
          f"{len({p['name'] for p in uncovered})} names ({'failing' if fail else 'report-only'})")
    return 1 if fail and uncovered else 0


KNOWN_HEADERS = 'config/lint/header_declarations.tsv'


def header_conflicts(root, model=None):
    """[dict(name, site, against, against_at, how, kinds)]: a prototype in a header whose types differ from the routine's
    definition in the declaring header's own image (scan_sites, own_references).  how: `definition`; `definition, image
    not told` when the name has several definitions and no image could be told (the closest one is shown); `header` for
    a routine without a C definition, whose prototypes are compared with each other: the SDK header's is the main one,
    else the most frequent, else the first by path.  An empty parameter list `()` is no difference by itself."""
    undefined, conflicts = collections.defaultdict(list), []

    def add(site, against, at, how, kinds):
        if kinds:
            conflicts.append(dict(name=site['name'], site=site, against=against, against_at=at, how=how, kinds=kinds))

    for (file, name), sites in scan_sites(root, EVERY_NAME, model=model)[2].items():
        if not file.startswith('include/'):
            continue
        for s in sites:
            if s['entry'][2] != 'decl' or s['scope'] is not None:
                continue
            if s['defined']:
                how = 'definition, image not told' if s['reference'] == ANY_REFERENCE else 'definition'
                add(s, s['expected'], s['expected_at'], how, s['kinds'] - {'unprototyped', KNR_KIND})
            else:
                undefined[name].append(s)
    for sites in undefined.values():
        count = collections.Counter(s['declared'] for s in sites)
        main = min(sites, key=lambda s: (not s['file'].startswith('include/sdk/'), -count[s['declared']], s['file'], s['line']))
        for s in sites:
            add(s, main['declared'], f"{main['file']}:{main['line']}", 'header', disagreement_kinds(s['entry'], main['entry']))
    return sorted(conflicts, key=lambda c: (c['name'], c['site']['file'], c['site']['line']))


def print_header_conflicts(root, known=None, out_path=None):
    """Exit code 1 for a conflict that is not in the known list, or that differs in more kinds than its row says; a
    known row without a conflict is named only."""
    known = Path(known) if known else Path(root) / KNOWN_HEADERS
    listed = {}
    for line in known.read_text().splitlines() if known.is_file() else ():
        if line.strip() and not line.startswith('#'):
            name, header, _, kinds = line.split('\t')[:4]
            listed.setdefault((name, header), set()).update(kinds.split(', '))
    conflicts = header_conflicts(root, RegionModel.load(Path(root)))
    key = lambda c: (c['name'], c['site']['file'])
    new = [c for c in conflicts if not c['kinds'] <= listed.get(key(c), set())]
    for c in new:
        site = c['site']
        print(f"HEADER DECLARATION {site['file']}:{site['line']}: `{site['declared']}`, but the {c['how']} at "
              f"{c['against_at']} is `{c['against']}` [kinds: {show_kinds(c['kinds'])}]")
    settled = sorted(set(listed) - {key(c) for c in conflicts})
    for row in settled:
        print(f"SETTLED, remove from the known list: {' '.join(row)}")
    if out_path:
        out_path = Path(out_path)
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_text(''.join('\t'.join((*key(c), c['how'], show_kinds(c['kinds']), c['site']['declared'],
                                               c['against'], c['against_at'].rsplit(':', 1)[0])) + '\n' for c in conflicts))
    by_how = collections.Counter(c['how'] for c in conflicts)
    print(f"header declarations {'FAIL' if new else 'PASS'}: {len(conflicts)} prototypes of "
          f"{len({c['name'] for c in conflicts})} routines disagree ({', '.join(f'{n} with the {h}' for h, n in sorted(by_how.items())) or 'none'}); "
          f"{len(new)} not in the known list; {len(settled)} known rows settled")
    return 1 if new else 0


def knr_census(root):
    """(K&R definitions, declaration sites of their names with their kinds): every identifier-list definition of
    the tree (file, line, name, declared and promoted formals) and every declaration of those names."""
    root = Path(root)
    aliases = scalar_aliases(root)
    defs = []
    for rel in data_files(root):
        if not rel.endswith('.c'):
            continue
        text = (root / rel).read_text(errors='replace')
        names = set(NAME_PAREN.findall(C.strip_comments(text))) - C.STOP - KEYWORD_HEADS
        if not re.search(r'\)\s*[A-Za-z_][^;{}()]*;', text):
            continue
        defs += [(rel, e) for e in declarations(text, names, aliases) if isinstance(e, KnrEntry)]
    _, _, sites = scan_sites(root, {e[0] for _, e in defs})
    return defs, sorted((s for found in sites.values() for s in found if s['line'] and
                         not any(s['file'] == f and s['line'] == e[1] for f, e in defs)),
                        key=lambda s: (s['file'], s['line']))


def print_knr_census(root):
    defs, sites = knr_census(root)
    for rel, e in defs:
        print(f"K&R DEFINITION {rel}:{e[1]}\t{e[0]}\t{show_signature(e)}\tdeclared ({', '.join(e.declared) or 'void'})"
              f"\tnarrowed positions {','.join(map(str, e.narrowed)) or 'none'}")
    for s in sites:
        print(f"SITE {s['file']}:{s['line']}\t{s['name']}\t{s['declared']}\t{s['expected']}\t{s['expected_at']}\t"
              f"{show_kinds(s['kinds'])}")
    print(f"K&R definitions: {len(defs)} ({sum(1 for _, e in defs if e.narrowed)} with a formal narrower than its "
          f"promotion); declaration sites {len(sites)}: {sum(1 for s in sites if KNR_KIND in s['kinds'])} "
          f"{KNR_KIND}, {sum(1 for s in sites if s['kinds'] - {KNR_KIND, 'unprototyped'})} disagreeing, "
          f"{sum(1 for s in sites if 'unprototyped' in s['kinds'])} unprototyped")
    return 0


def print_unprototyped_census(root):
    found = unprototyped_census(root)
    for s in found:
        print(f"{s['file']}:{s['line']}\t{s['name']}\t{s['declared']}\t{s['expected']}\t{s['expected_at']}\t"
              f"{show_kinds(s['kinds'])}")
    print(f'unprototyped declarations: {len(found)} sites of {len({s["name"] for s in found})} names '
          f'({sum(1 for s in found if s["kinds"] != {"unprototyped"})} also disagree otherwise)')
    return 0


def main(argv=None):
    import tempfile
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('base', nargs='?')
    parser.add_argument('head', nargs='?')
    parser.add_argument('--root', type=Path, default=HERE.parents[1])
    parser.add_argument('--fail-new', action='store_true', help='exit 1 when a disagreement is new since BASE')
    parser.add_argument('--fail-void', action='store_true',
                        help='also exit 1 for void_pointer_stale declarations (report-only by default)')
    parser.add_argument('--no-data', action='store_true', help='skip the data-object declaration pass')
    parser.add_argument('--data-census', action='store_true',
                        help='no BASE: list every data name with disagreeing declarations in --root, write '
                             'build/decl_data.tsv and print the top names')
    parser.add_argument('--unprototyped-census', action='store_true',
                        help='no BASE: list every declaration of the tree with empty parentheses whose reference '
                             'has parameters (kind unprototyped) and print the count')
    parser.add_argument('--disagreement-coverage', action='store_true',
                        help='no BASE: list every declaration of the tree that disagrees with its reference and is '
                             'covered by no prototype-floor row of its name and no --covered row (UNCOVERED '
                             'DISAGREEMENT), and print the count line (report-only unless --fail-uncovered)')
    parser.add_argument('--headers', action='store_true',
                        help='no BASE: list the prototypes in headers that differ from the definition in their own '
                             'image, or from each other; exit 1 for one that is not in the known list')
    parser.add_argument('--known', metavar='TSV',
                        help=f'with --headers: the known list (default {KNOWN_HEADERS})')
    parser.add_argument('--covered', action='append', default=[], metavar='TSV',
                        help='with --disagreement-coverage: a holds or accept TSV whose rows cover a routine '
                             '(column name or function; file or site optional); repeatable')
    parser.add_argument('--out', type=Path, help='with --disagreement-coverage or --headers: write every site here (TSV)')
    parser.add_argument('--fail-uncovered', action='store_true',
                        help='with --disagreement-coverage: exit 1 when a site is UNCOVERED')
    parser.add_argument('--names', help='comma-separated function names instead of the BASE..HEAD diff')
    parser.add_argument('--fail-knr', action='store_true',
                        help='also exit 1 for new knr_promotion sites (a prototype that agrees with a K&R definition '
                             'only by the default promotions; report-only by default)')
    parser.add_argument('--knr-census', action='store_true',
                        help='no BASE: list every K&R definition of the tree, its declared and promoted formals, and '
                             'every declaration of those names with its kinds')
    args = parser.parse_args(argv)
    root = args.root.resolve()
    if args.data_census:
        return print_data_census(root)
    if args.disagreement_coverage:
        return print_disagreement_coverage(root, args.covered, args.out, args.fail_uncovered)
    if args.headers:
        return print_header_conflicts(root, args.known, args.out)
    if args.unprototyped_census:
        return print_unprototyped_census(root)
    if args.knr_census:
        return print_knr_census(root)
    if not args.base:
        parser.error('BASE is required unless --data-census')
    with tempfile.TemporaryDirectory(prefix='decl_agreement.') as temporary:
        head_tree = C.materialize(root, args.head, Path(temporary) / 'head') if args.head else root
        names = set(args.names.split(',')) if args.names else changed_function_names(root, args.base, args.head)
        renames = {new: old for status, old, new in C.changes(root, args.base, args.head) if status == 'R'}
        print(f'{len(names)} changed function declarations checked')
        code = check_change(root, args.base, head_tree, names, renames, fail_void=args.fail_void,
                            data=not args.no_data, fail_knr=args.fail_knr, head=args.head or 'HEAD')
    return code if args.fail_new or args.fail_void or args.fail_knr else 0


# ---------------------------------------------------------------------------------------------
# Data objects: every `extern` object declaration and every non-static file-scope definition
# of a name, compared by element type and total size.

EXTERN_STATEMENT = re.compile(r'(?<![\w.>])extern\s+([^;{}]*);')
DEFINITION_LINE = re.compile(
    r'^(?!extern\b|static\b|typedef\b|return\b|#)([A-Za-z_][^;(){}=\n]*?)\b([A-Za-z_]\w*)\s*((?:\[[^\]\n]*\]\s*)*)(?:=|;)',
    re.M)
STATIC_LINE = re.compile(r'^static\b[^;(){}=\n]*?\b([A-Za-z_]\w*)\s*(?:\[[^\]\n]*\]\s*)*(?:=|;)', re.M)
FNPTR_OBJECT = re.compile(r'^(.*?)\(\s*\*\s*([A-Za-z_]\w*)\s*\)\s*\((.*)\)\s*$', re.S)
QUALIFIERS = frozenset('const volatile register auto'.split())
SCALAR_SIZE = {'char': 1, 'signed char': 1, 'unsigned char': 1, 'short': 2, 'unsigned short': 2, 'int': 4,
               'unsigned': 4, 'long': 4, 'unsigned long': 4, 'long long': 8, 'unsigned long long': 8,
               'float': 4, 'double': 8, 'long double': 8}
SIGN_FAMILY = {'char': 'b', 'signed char': 'b', 'unsigned char': 'b', 'short': 'h', 'unsigned short': 'h',
               'int': 'w', 'unsigned': 'w', 'long': 'w', 'unsigned long': 'w'}
INTEGER = re.compile(r'^(?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*$')
SYMBOL_SIZE = re.compile(r'^(\w+)\s*=\s*(0[xX][0-9a-fA-F]+)\s*;\s*//.*?\bsize:(0[xX][0-9a-fA-F]+|\d+)', re.M)
CLASS_ORDER = ('incompatible type', 'size mismatch', 'element type only')


def clean_text(text):
    return '\n'.join(' ' * len(l) if l.lstrip().startswith('#') else l
                     for l in C.strip_comments(text).replace('\\\n', ' \n').split('\n'))


def parse_dims(text):
    """Tuple of dimensions: int, None for `[]`, or the expression text when it is not a literal."""
    dims = []
    for part in re.findall(r'\[([^\]]*)\]', text):
        part = part.strip()
        dims.append(None if not part else int(part.rstrip('uUlL'), 0) if INTEGER.match(part) else part)
    return tuple(dims)


def object_declarators(statement, aliases):
    """[(name, element type, dims)] of an extern statement, or [] for function declarations."""
    statement = statement.strip()
    shape = FNPTR_OBJECT.match(statement)
    if shape:
        return [(shape[2], function_pointer_form(re.sub(r'\bstruct\b', '', shape[1]), shape[3], aliases), ())]
    if '(' in statement:
        return []
    chunks = split_params(statement)
    base, stars_base, out = None, 0, []
    for index, chunk in enumerate(chunks):
        tokens = [t for t in TOKEN.findall(chunk) if t not in QUALIFIERS]
        end = tokens.index('[') if '[' in tokens else len(tokens)
        head = tokens[:end]
        ids = [i for i, t in enumerate(head) if re.match(r'[A-Za-z_]', t)]
        if not ids:
            return []
        name_at = ids[-1]
        name = head[name_at]
        before = head[:name_at]
        if index == 0:
            words = [t for t in before if t != '*']
            if not words or any(w in STORAGE and w != 'extern' for w in words):
                words = [w for w in words if w not in STORAGE]
            base = [w for w in words if w != 'extern']
            if not base:
                return []
            stars = before.count('*')
        else:
            stars = before.count('*')
        element = normalize_type(' '.join(base) + ' ' + '*' * stars, aliases)
        out.append((name, element, parse_dims(''.join(tokens[end:]))))
    return out


def element_size(element):
    if element.endswith('*') and '(' not in element:
        return 4
    return SCALAR_SIZE.get(element)


def total_size(element, dims):
    size = element_size(element)
    if size is None or any(not isinstance(d, int) for d in dims):
        return None
    for d in dims:
        size *= d
    return size


def dims_compatible(a, b):
    if a == b:
        return True
    if len(a) == 1 and a[0] is None or len(b) == 1 and b[0] is None:
        return True                              # `T x[]` agrees with any T extent
    if len(a) != len(b):
        return False
    return all(x == y or x is None or y is None or isinstance(x, str) or isinstance(y, str)
               for x, y in zip(a, b))


def data_class(a, b):
    """Disagreement class between two (element, dims) types, or None when they agree."""
    (elem_a, dims_a), (elem_b, dims_b) = a, b
    if elem_a != elem_b:
        family = SIGN_FAMILY.get(elem_a)
        if family is None or family != SIGN_FAMILY.get(elem_b):
            return 'incompatible type'
        return 'element type only' if dims_compatible(dims_a, dims_b) else 'size mismatch'
    if dims_compatible(dims_a, dims_b):
        return None
    sizes = total_size(elem_a, dims_a), total_size(elem_a, dims_b)
    if len(dims_a) != len(dims_b) and sizes[0] is not None and sizes[0] == sizes[1]:
        return 'incompatible type'
    return 'size mismatch'


def show_type(element, dims):
    return element + ''.join('[' + ('' if d is None else str(d)) + ']' for d in dims)


def scan_data_text(text, aliases):
    """(declarations, definitions, statics): declarations [(name, line, element, dims)],
    definitions the same for non-static file-scope definitions, statics the set of static names."""
    clean = clean_text(text)
    decls, defs = [], []
    if 'extern' in clean:
        for match in EXTERN_STATEMENT.finditer(clean):
            line = clean.count('\n', 0, match.start(1)) + 1
            for name, element, dims in object_declarators(match[1], aliases):
                decls.append((name, line, element, dims))
    for match in DEFINITION_LINE.finditer(clean):
        words = [t for t in TOKEN.findall(match[1]) if t not in QUALIFIERS]
        if not words or any(w in KEYWORD_HEADS for w in words):
            continue
        stars = match[1].count('*')
        base = [w for w in words if w != '*']
        if not base:
            continue
        element = normalize_type(' '.join(base) + ' ' + '*' * stars, aliases)
        line = clean.count('\n', 0, match.start(2)) + 1
        defs.append((match[2], line, element, parse_dims(match[3])))
    statics = {m[1] for m in STATIC_LINE.finditer(clean)}
    return decls, defs, statics


def symbol_sizes(root):
    """{name: (address text, size)} from the SLUS symbol list; the only per-object size source."""
    path = Path(root) / 'config/slus_006.14.symbols.txt'
    if not path.is_file():
        return {}
    return {m[1]: (m[2].lower(), int(m[3], 0)) for m in SYMBOL_SIZE.finditer(path.read_text(errors='replace'))}


def name_addresses(root):
    """{name: address} from config/names.tsv (new and old spelling) and the SLUS symbol list."""
    out = {}
    path = Path(root) / 'config/names.tsv'
    if path.is_file():
        for line in path.read_text(errors='replace').splitlines():
            parts = line.split('\t')
            if len(parts) >= 3 and parts[0].startswith('0x'):
                # placed copy (copy_of=): its canonical row binds the name
                if not (len(parts) > 3 and parts[3].strip().startswith('copy_of=')):
                    out.setdefault(parts[2], parts[0])
                out.setdefault(parts[1], parts[0])
    for name, (address, _) in symbol_sizes(root).items():
        out.setdefault(name, address)
    return out


def data_files(root):
    import os
    root = str(root)
    out = []
    for top in ('src', 'include'):
        for directory, _, names in os.walk(os.path.join(root, top)):
            rel = os.path.relpath(directory, root).replace(os.sep, '/')
            out += [f'{rel}/{n}' for n in names if n.endswith(C.SOURCE_SUFFIXES)]
    return sorted(out)


def parse_data_files(root, files=None, reuse=None):
    """{file: (text hash, declarations, definitions, statics)}; a file whose text hash matches an
    entry of `reuse` (a previous parse made with the same aliases) is not parsed again."""
    root = Path(root)
    aliases = scalar_aliases(root)
    reuse = reuse if reuse and reuse['aliases'] == aliases else dict(files={})
    parsed = {}
    for rel in files if files is not None else data_files(root):
        try:
            text = (root / rel).read_text(errors='replace')
        except OSError:
            continue
        digest = hash(text)
        old = reuse['files'].get(rel)
        parsed[rel] = old if old and old[0] == digest else (digest, *scan_data_text(text, aliases))
    return dict(aliases=aliases, files=parsed)


ADDRESS_NAME = re.compile(r'D_([0-9A-Fa-f]{8})$')
OVERLAY_CONTAINERS = ('town', 'dungeon', 'main', 'ovmovie')
# dungeon/bank_d0a0 holds second sources of town engine bodies that are byte-identical placed copies of them (the
# rest of the bank is not); their declarations are the town engine's
ENGINE_BASE = 0x80088760
ENGINE_COPIES = frozenset((
    'src/dungeon/actor/track_player_and_dispatch_handler.c', 'src/dungeon/level/townmap.c',
    'src/dungeon/system/resource.c', 'src/dungeon/system/upload_town_movie_pixel_data.c'))
FILE_START = re.compile(r'^\s*file_start:\s*(0[xX][0-9A-Fa-f]+|\d+)', re.M)


def name_address(name):
    """Load address of an address-named symbol (D_80123456), KSEG1 and kuseg aliases folded onto 0x8xxxxxxx; else None."""
    match = ADDRESS_NAME.match(name)
    if not match:
        return None
    address = int(match[1], 16)
    if address < 0x00200000:
        address += 0x80000000
    elif 0xA0000000 <= address < 0xC0000000:
        address -= 0x20000000
    return address


class _TreeReader:
    """The files RegionModel reads: root's working tree, or (rev) one commit's through git objects."""

    def __init__(self, root, rev=None):
        self.root, self.rev, self._texts = Path(root), rev, {}

    def text(self, rel):
        if rel not in self._texts:
            if self.rev is None:
                try:
                    self._texts[rel] = (self.root / rel).read_text(errors='replace')
                except OSError:
                    self._texts[rel] = None
            else:
                done = subprocess.run(['git', '-C', str(self.root), 'show', '%s:%s' % (self.rev, rel)],
                                      capture_output=True)
                self._texts[rel] = done.stdout.decode(errors='replace') if done.returncode == 0 else None
        return self._texts[rel]

    def glob(self, folder, pattern):
        """sorted root-relative paths of folder's files matching pattern (no recursion)"""
        import fnmatch
        if self.rev is None:
            d = self.root / folder
            return [f'{folder}/{p.name}' for p in sorted(d.glob(pattern))] if d.is_dir() else []
        done = subprocess.run(['git', '-C', str(self.root), 'ls-tree', '--name-only', f'{self.rev}:{folder}'],
                              capture_output=True, text=True)
        names = done.stdout.split() if done.returncode == 0 else []
        return [f'{folder}/{n}' for n in sorted(names) if fnmatch.fnmatch(n, pattern)]


class RegionModel:
    """Which declarations of an address-named symbol can be the same object.

    An address is reused by every image that loads over it (61 town scene images at 0x80016000, the 0x80024000
    effect slots, the species banks), so the same D_ name in two images is two objects; an address no loaded
    image covers (the resident program, the bss above the banks) is one object for every file that can see it.
    The load region of a declaration is therefore the loaded image that holds the declaring file's code and covers
    the address:

    * an image is a record of ledger/instance_load_regions.jsonl (container, disc offset, size, load base);
    * a file's disc offsets come from every translation unit built from it (config/link_graph/tus.*.jsonl): the
      unit's `allocations`, its placement entries, or its gate_config's `file_start`; the images that contain
      those offsets are the file's images (a placed copy lists several);
    * an address that no image is ever loaded over is `resident` (the executable, the bss above the banks): compared
      across every file that declares it; an address past the end of the file's own images but inside another
      image's window stays with the file's images;
    * a file with no resolvable offset (a check image outside the instance ledger, a header) is `unplaced/<top>`,
      the old per-top-directory key; a header's declarations belong to every region of the name.

    Declaring files that share an image are one object; one file placed in several images joins them.
    Without the instance ledger the model is inactive and group_data keeps the per-top-directory key."""

    def __init__(self, instances, file_offsets, root=None):
        self.root = Path(root) if root else None
        self._closure = {}
        self._reverse = None
        self._tokens = {}
        self.file_vmas = {}
        self.instances_raw = instances
        self.engine_views = {n: True for n, i in enumerate(instances) if str(i.get('view', '')).endswith('/engine')}
        self.instances = [(i['container'], int(i['foff']), int(i['size']), int(i['base'])) for i in instances]
        self.file_offsets = file_offsets
        self._by_container = collections.defaultdict(list)
        for index, (container, foff, size, base) in enumerate(self.instances):
            self._by_container[container].append((foff, foff + size, index))
        self._cache = {}

    @classmethod
    def load(cls, root, rev=None):
        """The model of root's working tree, or (rev) of the ledger and link graph one commit holds (git objects)."""
        import json
        root = Path(root)
        reader = _TreeReader(root, rev)
        text = reader.text('ledger/instance_load_regions.jsonl')
        if text is None:
            return None
        instances = []
        for line in text.splitlines():
            if line.strip():
                instances.append(json.loads(line))
        offsets = collections.defaultdict(set)
        graph = root / 'config/link_graph'
        instances += cls.view_images(graph, instances, reader=reader)
        yaml_cache = {}

        def number(value):
            return int(value, 16) if isinstance(value, str) else value

        def container_of(tu):
            head = tu['id'].split('/')[0]
            if head in OVERLAY_CONTAINERS:
                return head
            match = re.match(r'(?:module/)?(town|dungeon|main|ovmovie)_', tu['id'])
            if match:
                return match[1]
            source = tu.get('source', '').split('/')
            return source[1] if len(source) > 1 and source[1] in OVERLAY_CONTAINERS else None

        tus = {}
        for path in reader.glob('config/link_graph', 'tus.*.jsonl'):
            for line in reader.text(path).splitlines():
                if line.strip():
                    tu = json.loads(line)
                    tus[tu['id']] = tu
        vmas = {}
        placed = collections.defaultdict(list)
        for path in reader.glob('config/link_graph', 'entries.*.jsonl'):
            for line in reader.text(path).splitlines():
                if '"kind":"tu"' in line.replace('": "', '":"'):
                    row = json.loads(line)
                    if row.get('kind') == 'tu' and 'foff' in row.get('attributes', {}):
                        placed[row['tu']].append((row['view'].split('/')[0], number(row['attributes']['foff'])))
        for tu_id, tu in tus.items():
            source = tu.get('source')
            if not source:
                continue
            container = container_of(tu)
            found = set(placed.get(tu_id, ()))
            for allocation in tu.get('allocations', ()):
                found.add((container, number(allocation['foff'])))
            gate = (tu.get('recipe_witness') or {}).get('gate_config')
            if gate and not found:
                if gate not in yaml_cache:
                    match = FILE_START.search(reader.text(gate) or '')
                    yaml_cache[gate] = int(match[1], 0) if match else None
                if yaml_cache[gate] is not None:
                    found.add((container, yaml_cache[gate]))
            offsets[source] |= {f for f in found if f[0]}
            named = re.search(r'/(?:D|func)_([0-9A-Fa-f]{8})$', tu_id)
            if named and container:
                vmas.setdefault(source, set()).add((container, int(named[1], 16)))
        model = cls(instances, offsets, root)
        model.file_vmas = vmas
        return model

    @staticmethod
    def view_images(graph, instances, minimum=0x1000, reader=None):
        """Images the instance ledger lacks, from the link graph's views: an image-sized view (engine, bank,
        image, region, selector or xfer view of at least `minimum` bytes with a load address) whose disc range
        no ledger instance of its container overlaps becomes an instance (container, foff, size, vma)."""
        import json
        found = []
        if reader is None:
            paths = [(p, p.read_text) for p in (sorted(graph.glob('views.*.jsonl')) if graph.is_dir() else ())]
        else:
            paths = [(p, lambda p=p: reader.text(p)) for p in reader.glob('config/link_graph', 'views.*.jsonl')]
        for path, read in paths:
            for line in read().splitlines():
                if not line.strip():
                    continue
                row = json.loads(line)
                view = row.get('id', '')
                container, _, leaf = view.partition('/')
                attributes = row.get('attributes') or {}
                if container not in OVERLAY_CONTAINERS or not re.match(r'(engine|bank_|image_|region_|selector_|xfer_)', leaf):
                    continue
                try:
                    foff, size, vma = (int(attributes[k], 0) if isinstance(attributes[k], str) else attributes[k]
                                       for k in ('foff', 'size', 'vma'))
                except (KeyError, TypeError, ValueError):
                    continue
                if size < minimum or any(i['container'] == container and int(i['foff']) < foff + size
                                         and foff < int(i['foff']) + int(i['size']) for i in instances):
                    continue
                found.append(dict(container=container, foff=foff, size=size, base=vma, view=view))
        return found

    def at(self, tree, aliases=None):
        """The same ledger read for another source tree (a materialised src/ and include/ carries no ledger).
        aliases ({BASE path: HEAD path}) places a BASE tree's exactly moved files where this model places their HEAD
        paths (check_data passes only the pairs the BASE link graph placed exactly there)."""
        other = RegionModel(self.instances_raw, self.file_offsets, tree)
        other.file_vmas = self.file_vmas
        other._cache = self._cache
        if aliases:
            offsets, vmas = dict(self.file_offsets), dict(self.file_vmas)
            for old, new in aliases.items():
                if new in offsets and old not in offsets:
                    offsets[old] = offsets[new]
                if new in vmas and old not in vmas:
                    vmas[old] = vmas[new]
            other.file_offsets, other.file_vmas, other._cache = offsets, vmas, {}
        return other

    def images_of(self, rel):
        """(instance indexes holding the file's code, whether every code placement was resolved)."""
        if rel in self._cache:
            return self._cache[rel]
        indexes, resolved = set(), bool(self.file_offsets.get(rel))
        for container, offset in self.file_offsets.get(rel, ()):
            hit = [i for lo, hi, i in self._by_container.get(container, ()) if lo <= offset < hi]
            indexes.update(hit)
            resolved = resolved and bool(hit)
        if not resolved:
            # an engine unit whose gate row carries no disc offset of its own: its function address is in the
            # engine's window (the engines have no ledger instance)
            for container, vma in self.file_vmas.get(rel, ()):
                indexes.update(i for i, (c, _, size, base) in enumerate(self.instances)
                               if c == container and self.engine_views.get(i) and base <= vma < base + size)
        self._cache[rel] = (indexes, resolved)
        return self._cache[rel]

    def label(self, index):
        container, foff, _, _ = self.instances[index]
        return f'{container}/{foff:#x}'

    def programs(self, rel):
        """Programs (town, dungeon, main) the file's code is built into; none for resident executable code."""
        found = sorted({container for container, _ in self.file_offsets.get(rel, ())})
        top = rel.split('/')[1] if rel.count('/') > 1 else ''
        return found or ([top] if top in OVERLAY_CONTAINERS else [])

    def uncovered(self, programs, address):
        """No image is loaded over the address: below the engines it is the resident executable's (one object for
        every program that declares it); above, it is data or bss of the file's own program."""
        if address < ENGINE_BASE:
            return [('resident',)]
        if not programs:
            return [('slus',)]
        return [('program', p) for p in programs]

    def engine_image(self, container, address):
        for i, (c, foff, size, base) in enumerate(self.instances):
            if c == container and getattr(self, 'engine_views', {}).get(i) and base <= address < base + size:
                return i
        return None

    def regions(self, rel, address):
        """Region nodes of one declaration of the object at `address`: ('image', index), ('program', name),
        ('resident',) for executable code with no unit placement, ('header',) for a header declaration."""
        if rel.startswith('include/'):
            return [('header',)]
        if rel in ENGINE_COPIES:
            engine = self.engine_image('town', address)
            if engine is not None:
                return [('image', engine)]
        indexes, _ = self.images_of(rel)
        programs = self.programs(rel)
        if not indexes:
            engines = [self.engine_image(p, address) for p in programs]
            if any(e is not None for e in engines):
                return [('image', e) for e in engines if e is not None]
            if self.covered(address) and programs:
                return [('unplaced', rel.split('/')[1])]
            return self.uncovered(programs, address)
        inside = [('image', i) for i in sorted(indexes)
                  if self.instances[i][3] <= address < self.instances[i][3] + self.instances[i][2]]
        if inside:
            return inside
        # past the end of the file's own image: still that image's data when another image is loaded over the
        # address (ledger sizes cover the code); with none, the object belongs to the program
        return [('image', i) for i in sorted(indexes)] if self.covered(address) else self.uncovered(programs, address)

    def includers(self, header, name=None):
        """Every file under src/ that includes the header by name (an umbrella header would reach everything)."""
        if self._reverse is None:
            direct = collections.defaultdict(set)
            for rel in data_files(self.root):
                try:
                    text = (self.root / rel).read_text(errors='replace')
                except OSError:
                    continue
                for included in re.findall(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', text, re.M):
                    for candidate in (f'include/{included}', f'{rel.rsplit("/", 1)[0]}/{included}', f'src/{included}'):
                        if (self.root / candidate).is_file():
                            direct[candidate].add(rel)
                            break
            self._reverse = direct
        if header not in self._closure:
            self._closure[header] = {r for r in self._reverse.get(header, ()) if r.startswith('src/')}
        files = self._closure[header]
        if name is None:
            return files
        return {r for r in files if self.uses(r, name)}

    def uses(self, rel, name):
        """Whether the file's text (comments stripped) names the symbol."""
        if rel not in self._tokens:
            try:
                self._tokens[rel] = set(re.findall(r'[A-Za-z_]\w*', clean_text((self.root / rel).read_text(errors='replace'))))
            except OSError:
                self._tokens[rel] = set()
        return name in self._tokens[rel]

    def covered(self, address):
        return any(base <= address < base + size for _, _, size, base in self.instances)


def region_label(model, nodes):
    images = sorted({n[1] for n in nodes if n[0] == 'image'})
    if images:
        first = model.label(min(images, key=lambda i: model.instances[i][1]))
        return first + (f'+{len(images) - 1}' if len(images) > 1 else '')
    programs = sorted({n[1] for n in nodes if n[0] in ('program', 'unplaced')})
    if programs:
        return 'program/' + '+'.join(programs)
    return 'resident'


def group_data(parse, model=None):
    """{name: {'decls': [(file, line, element, dims)], 'defs': [...], 'region': label}} from a parse.

    Named symbols are compared across the whole tree.  An address-named symbol (D_80123456) is compared only among
    the declarations that can be the same object: with a RegionModel (the instance ledger of the tree), those that
    share a load region (see RegionModel); without one, those under one top directory of src/."""
    found = collections.defaultdict(lambda: dict(decls=[], defs=[]))

    def legacy_key(name, rel):
        return f'{name}@{rel.split("/")[1]}' if name.startswith('D_') and rel.count('/') > 1 else name

    pending = collections.defaultdict(list)
    for rel, (_, decls, defs, statics) in parse['files'].items():
        for role, rows in (('decls', decls), ('defs', defs)):
            for name, line, element, dims in rows:
                if name in statics:
                    continue
                entry = (rel, line, element, dims)
                if model is None:
                    found[legacy_key(name, rel)][role].append(entry)
                elif name_address(name) is None:
                    found[name][role].append(entry)
                else:
                    pending[name].append((role, entry))
    for name, rows in pending.items():
        address = name_address(name)
        parent = {}

        def find(node):
            while parent.setdefault(node, node) != node:
                parent[node] = parent[parent[node]]
                node = parent[node]
            return node

        placed = [(role, entry, model.regions(entry[0], address)) for role, entry in rows]
        for _, _, nodes in placed:
            for node in nodes[1:]:
                parent[find(node)] = find(nodes[0])
            find(nodes[0])
        components = collections.defaultdict(list)
        headers, resident = [], []
        for role, entry, nodes in placed:
            if nodes == [('header',)]:
                headers.append((role, entry, nodes))
            elif nodes == [('slus',)]:
                resident.append((role, entry, nodes))
            else:
                components[find(nodes[0])].append((role, entry, nodes))
        loose = []
        for role, entry, nodes in headers:
            reached = {find(node) for rel in model.includers(entry[0], name) for node in model.regions(rel, address)
                       if node in parent}
            owners = [root_node for root_node in components if root_node in reached]
            for root_node in owners:
                components[root_node].append((role, entry, nodes))
            if not owners:
                loose.append((role, entry, nodes))
        # executable code outside every overlay (slus) sees the engine images and the programs, like a header
        for role, entry, nodes in resident:
            for root_node in components:
                if root_node[0] == 'program' or (root_node[0] == 'image' and model.engine_views.get(root_node[1])):
                    components[root_node].append((role, entry, nodes))
        if loose or (resident and not components):
            components[('resident',)] += loose + (resident if not components else [])
        for root_node, items in components.items():
            label = region_label(model, [n for _, _, ns in items for n in ns])
            key = f'{name}@{label}'
            for role, entry, _ in items:
                found[key][role].append(entry)
            found[key]['region'] = label
    return found


def scan_data_tree(root, files=None):
    return group_data(parse_data_files(root, files), RegionModel.load(root))


def data_disagreements(found, symbols=None):
    """{name: dict(klass, types, rows)} for each name whose declarations or definition disagree.

    types is the set of distinct (element, dims); rows [(role, site, type)] lists every declaration,
    each definition and the symbol-list size."""
    symbols = symbols or {}
    out = {}
    for name, entry in found.items():
        refs = [(f, l, e, d) for f, l, e, d in entry['defs']]
        decls = entry['decls']
        types = {(e, d) for _, _, e, d in decls + refs}
        klass = None
        ordered = sorted(types, key=lambda t: show_type(*t))
        rank = lambda c: CLASS_ORDER.index(c)
        for i, a in enumerate(ordered):
            for b in ordered[i + 1:]:
                c = data_class(a, b)
                if c and (klass is None or rank(c) < rank(klass)):
                    klass = c
        symbol = symbols.get(name.split('@')[0])
        if symbol and klass is None:
            for e, d in ordered:
                size = total_size(e, d)
                if size is not None and size != symbol[1] and not (d and d[-1] is None):
                    klass = 'size mismatch'
        if klass is None:
            continue
        rows = [('def', f'{f}:{l}', show_type(e, d)) for f, l, e, d in refs]
        rows += [('decl', f'{f}:{l}', show_type(e, d)) for f, l, e, d in decls]
        if symbol:
            rows.append(('symbol', 'config/slus_006.14.symbols.txt', f'{symbol[1]} bytes'))
        out[name] = dict(klass=klass, types=types, rows=rows, region=entry.get('region', ''))
    return out


def address_of(name, addresses):
    name = name.split('@')[0]
    if name in addresses:
        return addresses[name]
    match = re.match(r'D_([0-9A-Fa-f]{8})$', name)
    return '0x' + match[1].upper() if match else ''


def write_data_list(path, disagreements, addresses):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('w') as stream:
        stream.write('name\taddress\tclass\trole\tsite\ttype\tregion\n')
        for name in sorted(disagreements):
            row = disagreements[name]
            for role, site, shown in row['rows']:
                stream.write(f'{name}\t{address_of(name, addresses)}\t{row["klass"]}\t{role}\t{site}\t{shown}\t{row.get("region", "")}\n')


def new_data_disagreements(head, base):
    """Names that disagree on HEAD and either did not on BASE or gained a type BASE lacked."""
    return sorted(n for n, row in head.items() if n not in base or row['types'] - base[n]['types'])


def former_data_names(base_tree, head_tree):
    """{new name: {spellings it can have on BASE}} for the config/names.tsv rows HEAD adds: the row's symbol, and the
    names BASE gave that symbol."""
    def pairs(tree):
        table = Path(tree) / 'config/names.tsv'
        rows = [raw.split('\t') for raw in table.read_text().splitlines()] if table.is_file() else []
        return {(r[1].strip(), r[2].strip()) for r in rows if len(r) > 2 and not r[0].startswith('#')}
    before, result = pairs(base_tree), collections.defaultdict(set)
    for symbol, name in pairs(head_tree) - before:
        result[name] |= {symbol} | {n for s, n in before if s == symbol}
    return result


def only_respelled(name, head_parse, base_parse, former):
    """Whether every declaration of a disagreeing name stood in the same file on BASE under a former spelling, with the
    same dimensions, and no declared type of BASE became two: then only names changed and no disagreement is new."""
    if '@' in name:
        return False
    names, became = {name} | former.get(name, set()), {}
    for rel, (_, decls, defs, _) in head_parse['files'].items():
        now = sorted(((dims, element) for n, _, element, dims in decls + defs if n == name), key=repr)
        if not now:
            continue
        old = base_parse['files'].get(rel)
        was = sorted(((dims, element) for n, _, element, dims in old[1] + old[2] if n in names), key=repr) if old else []
        if len(was) != len(now):
            return False
        for (dims, element), (new_dims, new_element) in zip(was, now):
            if dims != new_dims or became.setdefault(element, new_element) != new_element:
                return False
    return True


def data_census(root, tsv=None, files=None, parse=None, model=None):
    """(disagreements by name, scanned names) for the tree; writes the list when tsv is given."""
    model = model or RegionModel.load(root)
    found = group_data(parse or parse_data_files(root, files), model)
    result = data_disagreements(found, symbol_sizes(root))
    if tsv is not None:
        write_data_list(tsv, result, name_addresses(root))
    return result, found


def moved_load_regions(root, base, head, model):
    """{BASE path: HEAD path} of the exact moves BASE..head (tools/lint/exact_moves.py) whose BASE link graph places
    the old path exactly where the model (HEAD's link graph) places the new one: the same disc offsets and the same
    named addresses. Only these keep their load regions on BASE; a move into another image, or a moved file whose
    allocation changed, is compared as it is."""
    if model is None or base is None:
        return {}
    try:
        from . import exact_moves as em
    except ImportError:
        import exact_moves as em
    moves = em.exact_moves(root, base, head)
    if not moves:
        return {}
    at_base = RegionModel.load(root, rev=base)
    if at_base is None:
        return {}
    kept = {}
    for old, new in moves.items():
        placed = model.file_offsets.get(new)
        if (placed and at_base.file_offsets.get(old) == placed and old not in model.file_offsets
                and at_base.file_vmas.get(old) == model.file_vmas.get(new)):
            kept[old] = new
    return kept


def check_data(root, head_tree, base_tree, out=None, base=None, head='HEAD'):
    """Return code for the data pass: 1 when a name's data declarations disagree newly since BASE. With base, an
    exactly moved file that the BASE link graph placed where HEAD's places its new path keeps its load regions on BASE
    (moved_load_regions)."""
    out = out or sys.stdout
    head_parse = parse_data_files(head_tree)
    model = RegionModel.load(root)
    head_census, _ = data_census(head_tree, tsv=Path(root) / 'build/decl_data.tsv', parse=head_parse,
                                 model=model and model.at(head_tree))
    aliases = moved_load_regions(root, base, head, model)
    base_parse = parse_data_files(base_tree, reuse=head_parse)
    base_census, _ = data_census(base_tree, parse=base_parse, model=model and model.at(base_tree, aliases))
    new = [n for n in new_data_disagreements(head_census, base_census)
           if not only_respelled(n, head_parse, base_parse, former_data_names(base_tree, head_tree))]
    for name in new:
        row = head_census[name]
        region = f' [region {row["region"]}]' if row.get('region') else ''
        print(f'DATA DISAGREEMENT {name}: {row["klass"]}{region}', file=out)
        for role, site, shown in row['rows']:
            print(f'    {role} {site}: {shown}', file=out)
    by_class = collections.Counter(row['klass'] for row in head_census.values())
    print(f'data declaration agreement {"FAIL" if new else "PASS"}: {len(new)} new disagreeing data names '
          f'({len(head_census) - len(new)} already disagreed on BASE, not failing; '
          f'{len(head_census)} disagreeing names on HEAD: ' + ', '.join(f'{by_class[c]} {c}' for c in CLASS_ORDER) + ')', file=out)
    return 1 if new else 0


def print_data_census(root, limit=20):
    result, found = data_census(root, tsv=root / 'build/decl_data.tsv')
    by_class = collections.Counter(row['klass'] for row in result.values())
    print(f'{len(result)} of {len(found)} data names disagree: ' +
          ', '.join(f'{by_class[c]} {c}' for c in CLASS_ORDER) + '; list in build/decl_data.tsv')
    ranked = sorted(result.items(), key=lambda kv: (-len(kv[1]['types']), -len(kv[1]['rows']), kv[0]))
    for name, row in ranked[:limit]:
        print(f'{name}\t{row["klass"]}\t{row.get("region") or "whole tree"}\t{len(row["types"])} types: ' +
              ' | '.join(sorted(show_type(*t) for t in row['types'])))
    return 0


if __name__ == '__main__':
    sys.exit(main())
