"""Private configure checkpoints, bound to content rather than file timestamps.

Only edits to existing source/include files can reuse general checkpoints. An
include closure is reused whenever the configure driver's closure entry point,
the walker's helpers (CLOSURE_AUTHORITIES) and the context are unchanged, even
when ledgers or link configurations changed. Each closure still binds its own
input files. This cache contains recipes, never compile/image proofs or
gate verdicts.
"""
import copy
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import types


def portable(value, root_text):
    """A walker's behaviour as JSON, independent of where its checkout lives and of interpreter state. Marshalled
    code is neither: its bytes embed the absolute co_filename and depend on object reference counts (FLAG_REF), so
    the same include walker hashed differently in a scratch root, and in any run after placement validation ran."""
    if isinstance(value, types.CodeType):
        return ['code', value.co_name, value.co_code.hex(), value.co_argcount, value.co_posonlyargcount,
                value.co_kwonlyargcount, value.co_flags, value.co_names, value.co_varnames, value.co_freevars,
                value.co_cellvars, [portable(c, root_text) for c in value.co_consts]]
    if isinstance(value, (frozenset, set)):
        return [type(value).__name__, sorted(json.dumps(portable(v, root_text)) for v in value)]
    if isinstance(value, tuple):
        return ['tuple', [portable(v, root_text) for v in value]]
    if isinstance(value, dict):
        return ['dict', sorted([repr(k), portable(v, root_text)] for k, v in value.items())]
    return repr(value).replace(root_text, '<root>')


# Configure inputs whose checkpoint guard binds their structure only. Every landing rewrites fields of these that are
# derived from source bytes: the link graph's TU source_sha256 witnesses (and the shard and layout_inline digests in
# its manifest), and layout_inline's member extents, hashes and original include spellings (an #include edit inside
# an inlined fragment rewrites them). Their readers are bound per checkpoint instead:
# - the link graph is a record list (RECORD_LISTS): the 'graph' and 'attestation-model' checkpoints bind it, no other may
#   open it, and what the others take from its model is in their keys. The bootstrap still judges it by its structure;
# - each checkpoint that reads a TU named by layout_inline binds that TU's records with its bytes (see bound()): the
#   extents, hashes and include spellings only select, restore or check bytes of their own TU, so any reader must
#   read that TU.
LAYOUT_INLINE = 'ledger/layout_inline.jsonl'
LAYOUT = 'ledger/layout.jsonl'
INLINE_DERIVED = frozenset(('offset', 'source_sha256', 'bytes', 'inlined_bytes', 'original_includes'))
GRAPH_MANIFEST = 'config/link_graph/graph.json'
_STRUCTURE = {}
# Configure inputs bound per checkpoint, by observed reads, instead of by the guard: the name table changes in most
# batches (per-overlay behaviour names) and no checkpoint reads it today (an audit-hook trace of a cold `generate full`
# saw only top-level readers, which run every configure); a checkpoint that does read it binds its bytes on its own
# record. It stays a configure input, so the unchanged-projection fast path still binds it.
PER_RECORD = frozenset({'config/names.tsv'})
# The row layout and the module graph bootstrap derives from it leave the guard too, so a row-TU rename or move does
# not make configure cold. Their readers bind them per record: source_layout's layout memos record the file in every
# consumer (gate_read_cache.memo_read), the graph attestation binds the layout explicitly, and the module graph is
# read directly (each read is observed). A checkpoint that consumes a row's path without reading the layout reads the
# row through its flat view link, which it binds (view_links).
PER_RECORD |= {'ledger/layout.jsonl', 'ledger/splits/overlay_modules.build.json'}

# The overlay lists most batches change leave the guard as well: a record binds the ones its checkpoint read. Two things
# make that safe, and both are needed for every list named here:
# - every process copy of the list announces its file on each access, not only on the first (mkbuild.announcing);
# - a value derived from the list outside a checkpoint and used inside it is part of the checkpoint's key.
# A new record list needs both, and tools/tests/test_configure_reads.py compares them with a fresh process.
RECORD_LISTS = re.compile(r'config/overlays/(?:\w+\.(?:as_flags|rowbase|rodata_owners)\.jsonl|modules\.json'
                          r'|module_placements\.json)|config/link(?:_graph)?/.+|docs/evidence/.+')
# Lists that are only ever read together: a record binds the whole directory as one input, '\0group:<prefix>'.
GROUP = '\0group:'
GROUPED = ('config/link/', 'config/link_graph/')

# Derived per-entry view links: build_*/layout_flat/<container>/<entry> (one per row TU and per entry directly in
# src/<container>/, a projection of the source tree and the row layout) and build_slus/src/<entry> (one per
# layout_flat/slus entry). The guard context leaves them out (they change with every file added, removed or renamed
# directly in src/<container>/ and with every row-TU rename): a record binds each one it resolved a read through, by
# its target (hash_at), and binds a flat view directory's listing only if it listed that directory.
VIEW_ROOTS = ('build_ovl', 'build_slus')
# Subdirectories a recorded directory listing leaves out, as the input inventory does.
UNLISTED_DIRECTORIES = frozenset({'__pycache__', '.git', 'cache'})


# What an include closure's guard binds besides the configure driver's closure entry point and the context: the
# walker module (also in each record key) and the helpers overlay_module_gate.closure / closure_probes call (path
# resolution of asm/ names, the read and observe layer, the row-relative path helpers the walker module imports).
CLOSURE_AUTHORITIES = ('tools/gate/overlay_module_gate.py', 'tools/gate/asm_paths.py', 'tools/gate/gate_read_cache.py',
                       'tools/source_layout.py', 'tools/build/recipe_cache.py')


def is_view_link(name):
    parts = name.split('/')
    return ((len(parts) == 4 and parts[0] in VIEW_ROOTS and parts[1] == 'layout_flat')
            or (len(parts) == 3 and parts[:2] == ['build_slus', 'src']))


def is_view_listing(name):
    parts = name.split('/')
    return (len(parts) == 3 and parts[0] in VIEW_ROOTS and parts[1] == 'layout_flat') or name == 'build_slus/src'


def guard_links(links):
    """The view links the configure guard context binds: all but the derived per-entry links (is_view_link)."""
    return {n: t for n, t in links.items() if not is_view_link(n)}


def link_digest(root, target):
    """A link's binding: its target, with this checkout's root spelled <root> so copied checkouts agree."""
    for prefix in dict.fromkeys((os.path.abspath(root), os.path.realpath(root))):
        if target == prefix or target.startswith(prefix + os.sep):
            return 'link:<root>' + target[len(prefix):]
    return 'link:' + target


def is_structural(name):
    return name in (LAYOUT_INLINE, GRAPH_MANIFEST) or (name.startswith('config/link_graph/tus.')
                                                        and name.endswith('.jsonl'))


def _records(blob):
    return [json.loads(line) for line in blob.decode().splitlines() if line.strip()]


def structure_of(name, blob):
    """The part of a structural input that its source-derived fields leave out."""
    if name == LAYOUT_INLINE:
        return [{k: v for k, v in r.items() if k not in INLINE_DERIVED} for r in _records(blob)]
    if name == GRAPH_MANIFEST:
        manifest = json.loads(blob)
        for part in manifest.get('tables', {}).get('tus', ()):
            part.pop('sha256', None)
        for derived in (LAYOUT_INLINE, LAYOUT):
            if derived in manifest.get('inputs', {}):
                manifest['inputs'][derived] = None
        return manifest
    # A TU's source path follows the row layout (a row-TU rename rewrites it): the 'graph' checkpoint binds the files,
    # the attestation binds the layout, and the image layout checkpoint keys on every TU's source.
    return [{k: v for k, v in r.items() if k not in ('source_sha256', 'source')} for r in _records(blob)]


def structural_digest(root, name, digest):
    """Guard value of one input: its content digest, or the digest of its structure for is_structural names.

    Falls back to the content digest when the file no longer has that digest or does not parse."""
    if digest is None or root is None or not is_structural(name):
        return digest
    key = (os.path.join(os.fspath(root), name), digest)
    if key not in _STRUCTURE:
        try:
            blob = (Path(root)/name).read_bytes()
            if hashlib.sha256(blob).hexdigest() != digest:
                return digest
            value = 'structure:' + hashlib.sha256(json.dumps(structure_of(name, blob), sort_keys=True).encode()).hexdigest()
        except (OSError, ValueError, KeyError, TypeError, AttributeError):
            return digest
        _STRUCTURE[key] = value
    return _STRUCTURE[key]


def inline_slices(root, digest):
    """{TU: digest of its layout_inline records, in ledger order}, from the ledger bytes with that digest."""
    if digest is None:
        return {}
    blob = (Path(root)/LAYOUT_INLINE).read_bytes()
    if hashlib.sha256(blob).hexdigest() != digest:
        raise ValueError('configure inputs changed during generation: ' + LAYOUT_INLINE)
    groups = {}
    for record in _records(blob):
        groups.setdefault(record.get('tu_new'), []).append(record)
    return {tu: hashlib.sha256(json.dumps(records, sort_keys=True).encode()).hexdigest()
            for tu, records in groups.items() if isinstance(tu, str)}


# Checkpoints around the include walk, whose read cache merges every scan into each observer: observing thousands of
# them would cost more than the walk. They read sources and headers only, and an emitted recipe's key holds its spec.
WALKS = ('closure:', 'emit-recipe:')
USES = '\0uses:'  # gate_read_cache.uses markers
LISTED = '\0listed:'  # gate_read_cache directory-listing markers


def refuse_unbound(key, read, used, bind):
    """Fail (do not store a record that could go stale) when a checkpoint consumed a guard-excluded part of a
    structural input without the binding the guard narrowing relies on:
    - the link graph's source-derived fields: only a checkpoint that binds the graph files (bind=, the 'graph'
      checkpoint) may read them; everyone else gets the graph model from it;
    - layout_inline's extents, hashes and include spellings of a TU (gate_read_cache.uses): the checkpoint must
      have read that TU, so bound() binds its inline slice with it.
    Raising makes a future reader fail loudly in its first cold configure instead of reusing a stale record."""
    graph = sorted(n for n in read if n and n.startswith('config/link_graph/') and not {n, grouped(n)} & bind)
    if graph:
        raise ValueError(f'configure checkpoint {key} read {graph[0]} without binding it; the guard binds only the '
                         "link graph's structure: take the model from the 'graph' checkpoint or bind the files")
    missing = sorted(t for t in used.get(LAYOUT_INLINE, ()) if t and t not in read)
    if missing:
        raise ValueError(f'configure checkpoint {key} used the {LAYOUT_INLINE} extents of {missing[0]} without '
                         'reading that TU; the guard binds only the ledger structure, so the TU must be read (or bound)')


def per_record(name):
    """Inputs the guard leaves to the records that read them (content and presence)."""
    return name.startswith(('src/', 'include/')) or name in PER_RECORD or is_record_list(name)


def is_record_list(name):
    return RECORD_LISTS.fullmatch(name) is not None


def grouped(name):
    """The input a record binds for this one: its group when the file is read only with the rest of its directory."""
    return next((GROUP + p for p in GROUPED if name.startswith(p) or name + '/' == p), name)


def undeclared_lists(key, read, declared):
    """A checkpoint with declared dependencies is not bound to what it reads: refuse a record list it does not name."""
    missing = sorted({grouped(n) for n in read if n and is_record_list(n)} - {grouped(n) for n in declared})
    if missing:
        raise ValueError(f'configure checkpoint {key} read {missing[0]!r} without declaring it; the guard leaves this '
                         'list to the records that read it (recipe_cache.RECORD_LISTS)')


class RecipeCache:
    @staticmethod
    def guard_for(inputs, context):
        # src/ and include/ are not authorities: a record binds each file it read (absent ones as None) and, through
        # gate_read_cache's observer, the directory listing of each such file's parent, and an include closure binds
        # every resolution candidate its walk tried (closure_probes). The context's view links leave out the derived
        # per-entry ones (guard_links): a record binds those it resolved a read through (memo, view_links).
        root = context.get('root')
        authority = {n: (True if n in PER_RECORD else structural_digest(root, n, v))
                     for n, v in inputs.items() if not n.startswith(('src/', 'include/')) and not is_record_list(n)}
        return hashlib.sha256(json.dumps([authority, context], sort_keys=True).encode()).hexdigest()

    @staticmethod
    def closure_guard_for(inputs, context, closure_entry):
        # An include closure reads only source and header bytes, file presence, directory listings and view links,
        # all bound by its own record (found files, resolution misses, links resolved through), and runs the walker,
        # whose module digest and function code are in the record key. Its guard binds the configure driver's entry
        # point, the helpers the walker calls (CLOSURE_AUTHORITIES, this module included, since it decides what a record
        # binds), every toolchain input and the context, not every ledger and link
        # configuration: a batch that changes those regenerates recipes but keeps its include closures.
        closure_inputs = {n: inputs.get(n) for n in CLOSURE_AUTHORITIES}
        # The walk runs the toolchain's preprocessor (gcc -M) for angle-bracket includes: every toolchain input binds.
        closure_inputs.update({n: v for n, v in inputs.items() if n.startswith('toolchain/')})
        closure_inputs['<closure entry>'] = (hashlib.sha256(closure_entry.encode()).hexdigest()
                                             if closure_entry is not None else inputs.get('tools/build/mkbuild.py'))
        return hashlib.sha256(json.dumps([closure_inputs, context], sort_keys=True).encode()).hexdigest()

    def __init__(self, root, inputs, context, saved=None, closure_entry=None):
        self.root = Path(root)
        self.inputs = inputs
        self.digests = dict(inputs)
        self.used = set()
        self.groups = {}
        self.names = {}
        self.closure_entry = closure_entry
        self.guard = self.guard_for(inputs, context)
        # The driver does not implement the include walk: it passes root and
        # starts to module.closure. Bind that entry point separately so edits
        # elsewhere in mkbuild.py need not repeat thousands of identical walks.
        self.closure_guard = self.closure_guard_for(inputs, context, closure_entry)
        records = saved.get('records', {}) if saved else {}
        self.guard_reason = None
        if saved and saved.get('guard') == self.guard:
            self.old = records
        elif saved and saved.get('closure_guard') == self.closure_guard:
            self.old = {k: v for k, v in records.items() if k.startswith('closure:')}
            self.guard_reason = 'authority inputs changed; include closures kept'
        else:
            self.old = {}
            self.guard_reason = 'guard and closure guard changed' if saved else None
        self.records = {}
        self.hits = self.misses = 0
        self.walkers = {}
        self.probes = None
        self.inline = inline_slices(self.root, inputs.get(LAYOUT_INLINE))
        self.real_root = os.path.realpath(self.root)
        self.resolved = {}

    def view_links(self, path):
        """The derived view links (is_view_link) that resolving this absolute path passes through, in order."""
        return self.resolve(os.path.abspath(path))[1]

    def resolve(self, path, depth=0):
        """(physical path, view links traversed) for a normalised absolute path; memoised per prefix (configure
        checks after generation that no link changed)."""
        hit = self.resolved.get(path)
        if hit is not None:
            return hit
        parent, base = os.path.split(path)
        if not base or depth > 40:
            return os.path.realpath(path), ()
        physical_parent, links = self.resolve(parent, depth + 1)
        candidate = os.path.join(physical_parent, base)
        try:
            target = os.readlink(candidate)
        except OSError:  # not a link, or absent
            result = candidate, links
        else:
            prefix = self.real_root + os.sep
            name = candidate[len(prefix):] if candidate.startswith(prefix) else None
            if name is not None and is_view_link(name):
                links = links + (name,)
            joined = target if os.path.isabs(target) else os.path.join(physical_parent, target)
            if '..' in target.split('/'):
                result = os.path.realpath(joined), links
            else:
                physical, more = self.resolve(os.path.normpath(joined), depth + 1)
                result = physical, links + more
        self.resolved[path] = result
        return result

    def name(self, path):
        logical = os.path.abspath(path)
        if logical not in self.names:
            prefix = os.fspath(self.root) + os.sep
            physical = os.path.realpath(logical)
            # An external header still has a content-bound logical name.
            path = physical if physical.startswith(prefix) else logical
            self.names[logical] = path[len(prefix):] if path.startswith(prefix) else None
        return self.names[logical]

    @staticmethod
    def hash_at(root, name):
        if os.path.isabs(name) or '..' in name.split('/'):
            raise ValueError('unsafe checkpoint input: '+name)
        if is_view_link(name) and os.path.islink(root/name):
            return link_digest(root, os.readlink(root/name))
        try:
            return hashlib.sha256((root/name).read_bytes()).hexdigest()
        except FileNotFoundError:
            return None
        except IsADirectoryError:
            # The input inventory never walks these directories (content_cache.inventory): a live checkout's
            # untracked ledger/cache/ must not set its listing apart from a scratch root's.
            names = sorted(n for n in os.listdir(root/name)
                           if n not in UNLISTED_DIRECTORIES or not os.path.isdir(os.path.join(root, name, n)))
            return 'directory:' + hashlib.sha256(json.dumps(names).encode()).hexdigest()

    @staticmethod
    def hashes_at(root, names):
        """hash_at of many names. An include walk binds each path it tried in vain: every directory is listed once here,
        instead of opening tens of thousands of files that do not exist."""
        present, result = {}, {}
        for name in names:
            parent, _, base = name.rpartition('/')
            if parent not in present:
                try:
                    present[parent] = set(os.listdir(root/parent))
                except (FileNotFoundError, NotADirectoryError):
                    present[parent] = ()
            result[name] = RecipeCache.hash_at(root, name) if base in present[parent] else None
        return result

    def current_digest(self, name):
        return self.hash_at(self.root, name)

    def digest(self, name):
        self.used.add(name)
        if name not in self.digests:
            self.digests[name] = self.current_digest(name)
        return self.digests[name]

    def group(self, prefix):
        """One digest for every configure input below a directory whose files are only read together."""
        if prefix not in self.groups:
            members = sorted([n, v] for n, v in self.inputs.items() if n.startswith(prefix))
            self.groups[prefix] = 'group:' + hashlib.sha256(json.dumps(members).encode()).hexdigest()
        return self.groups[prefix]

    def bound(self, name):
        """A record's binding of one input: its digest, plus its layout_inline records when it is a TU named there."""
        if name.startswith(GROUP):
            return self.group(name[len(GROUP):])
        digest = self.digest(name)
        inline = self.inline.get(name)
        return digest if digest is None or inline is None else digest + '+inline:' + inline

    def memo(self, key, produce, dependencies=None, copy_value=True, bind=()):
        """bind names inputs bound to this record by content even though the guard covers them."""
        old = self.old.get(key)
        if old and all(self.bound(n) == d for n, d in old['inputs'].items()):
            self.records[key] = old
            self.hits += 1
            return copy.deepcopy(old['value']) if copy_value else old['value']
        if dependencies is None:
            from gate_read_cache import observing, stamp_of
            with observing() as observed:
                value = produce()
            probes, used, listed, links, groups = {}, {}, set(), set(), set()
            for path, stamp in observed.items():
                if path == '\0volatile':
                    continue
                if path.startswith(LISTED):
                    listed.add(self.name(path[len(LISTED):]))
                    continue
                if path.startswith(USES):
                    source, _, target = path[len(USES):].partition(':')
                    used.setdefault(source, set()).add(self.name(target))
                    continue
                name = self.name(path)
                if (not name or name.startswith(('build/.state/', 'build_slus/build/'))
                        or '__pycache__' in name.split('/') or name.endswith(('.pyc', '.tmp'))):
                    continue
                if grouped(name) != name:
                    groups.add(grouped(name))
                    if name in self.inputs or os.path.isdir(path):
                        continue  # bound with its group; a file the inventory does not know is bound by itself too
                if per_record(name) or name not in self.inputs:
                    probes[name] = (path, stamp)
                physical, through = self.resolve(os.path.abspath(path))
                if through:
                    # read through a view link: bind the link and, as for any read, the listing of the directory
                    # the file is actually in
                    links.update(through)
                    links.add(self.name(os.path.dirname(physical)))
            refuse_unbound(key, set(probes) | {self.name(p) for p in observed if not p.startswith('\0')},
                           used, set(bind))
            # A flat view directory lists every row TU and every entry directly in src/<container>/: as the parent
            # of a path read through it, it would tie the record to all of them. The record binds the link it
            # resolved through instead (the target's own directory listing is bound as that file's parent), and
            # keeps the listing only when it listed the directory itself.
            for name in [n for n in probes if is_view_listing(n) and n not in listed]:
                del probes[name]
            # Bind undeclared review files and absent optional inputs too. Their
            # parent directory name sets catch new siblings outside inventories.
            links.discard(None)
            names = set(probes) | links | groups
            for name in links:
                self.digest(name)
            for name, (path, stamp) in probes.items():
                self.digest(name)
                if stamp_of(path) != stamp:
                    raise ValueError('inputs changed during generation (checkpoint '+key+')')
            cacheable = '\0volatile' not in observed
        else:
            if key.startswith(WALKS):
                value = produce()
                read = None
            else:
                from gate_read_cache import observing
                with observing() as observed:
                    value = produce()
                read = {self.name(p) for p in observed if not p.startswith('\0')}
            paths = list(dependencies(value))
            # a dependency named through a view (an include walk over build_slus/src) binds the links it resolves
            # through as well as the file
            names = ({self.name(p) for p in paths} | {n for p in paths for n in self.view_links(p)}) - {None}
            if read is not None:
                undeclared_lists(key, read, names | set(bind))
            for name in names:
                if is_view_link(name):
                    self.digest(name)
            cacheable = True
        names = set(names) | set(bind)
        if cacheable:
            self.records[key] = dict(inputs={n: self.bound(n) for n in sorted(names)},
                                     value=copy.deepcopy(value))
        self.misses += 1
        return value

    def extra_unchanged(self):
        return not self.extra_changed()

    def extra_changed(self):
        """Names bound by records (outside the configure inputs) whose content changed since they were bound."""
        names = [n for n in self.used if n not in self.inputs]
        current = self.hashes_at(self.root, names)
        return sorted(n for n in names if current[n] != self.digests[n])

    def closure(self, module, root, starts):
        # Do not observe M.closure's invocation-wide read cache: its observer
        # deliberately merges *all* scans. The transitive result is the exact
        # file set; inventory and symlink guards bind all resolution probes.
        functions = {n: v for n, v in vars(module).items()
                     if isinstance(v, types.FunctionType)
                     and (n == 'closure' or v.__module__ == getattr(module, '__name__', None))}
        walker = getattr(module, 'closure')
        self.probes = None
        if not isinstance(walker, types.FunctionType) or not callable(getattr(module, 'closure_probes', None)):
            # without the walker's resolution misses a record cannot bind a header created on its search path
            return sorted(walker(root, starts))
        functions['closure'] = walker
        signature = (getattr(module, '__name__', None), getattr(module, '__file__', None),
                     tuple(sorted((n, id(v), id(v.__code__)) for n, v in functions.items())))
        cached = self.walkers.get(id(module))
        if cached is None or cached[0] is not module or cached[1] != signature:
            source = getattr(module, '__file__', None)
            source_name = None
            if source is not None:
                source_path = Path(source).resolve()
                if not source_path.is_relative_to(self.root.resolve()):
                    self.probes = None
                    return sorted(walker(root, starts))
                source_name = source_path.relative_to(self.root.resolve()).as_posix()
            root_text = os.fspath(self.root.resolve())
            function_code = [(n, hashlib.sha256(json.dumps(portable(v.__code__, root_text)).encode()).hexdigest(),
                              portable(v.__defaults__, root_text), portable(v.__kwdefaults__, root_text))
                             for n, v in sorted(functions.items())]
            identity = [getattr(module, '__name__', type(module).__qualname__), source_name,
                        self.digest(source_name) if source_name else None, function_code]
            fingerprint = hashlib.sha256(json.dumps(identity, sort_keys=True).encode()).hexdigest()
            self.walkers[id(module)] = module, signature, fingerprint
        else:
            fingerprint = cached[2]
        key = 'closure:' + fingerprint + ':' + os.fspath(root.relative_to(self.root)) + ':' + json.dumps(starts)
        def produce():
            found, probes = walk(module, root, starts)
            return dict(found=found, probes=sorted({self.name(p) for p in probes} - {None}))
        value = self.memo(key, produce, lambda value: [root/n for n in value['found']] +
                                                      [self.root/n for n in value['probes']])
        self.probes = value['probes']
        return value['found']

    def closure_probe_names(self):
        """Names (relative to this cache's root) of the last closure()'s resolution misses; None: not cached."""
        return None if self.probes is None else list(self.probes)

    def blob(self):
        # Projected sources repeat across rows: share them on disk and after decode.
        records, artifacts = {}, {}
        for key, record in self.records.items():
            if key.startswith(('row:', 'module:')):
                value = dict(record['value'])
                for name, text in value['artifacts'].items():
                    if name in artifacts and artifacts[name] != text:
                        raise ValueError('conflicting configure artifact: '+name)
                    artifacts[name] = text
                value['artifacts'] = list(value['artifacts'])
                record = dict(record, value=value)
            records[key] = record
        return gzip.compress(json.dumps(dict(codec=3, guard=self.guard, closure_guard=self.closure_guard,
                                             records=records,
                                             artifacts=artifacts),
                                        sort_keys=True, separators=(',', ':')).encode(), compresslevel=1, mtime=0)


def walk(module, root, starts):
    """An include closure's files (relative to root) and absolute resolution-miss paths (module.closure_probes)."""
    return sorted(module.closure(root, starts)), [os.fspath(p) for p in module.closure_probes(root, starts)]


def load(path):
    try:
        saved = json.loads(gzip.decompress(path.read_bytes()))
        if saved.get('codec') != 3:
            return {}
        def restore_entry(entry):
            if entry is not None:
                entry['bindings'] = {int(k):v for k,v in entry['bindings'].items()}
        for key, record in saved['records'].items():
            value = record['value']
            if key.startswith(('row:', 'module:')):
                value['artifacts'] = {n:saved['artifacts'][n] for n in value['artifacts']}
            if key.startswith('row:'):
                restore_entry(value['plan'].get('rebind'))
            elif key.startswith('images:'):
                for _, image in value['images']:
                    for unit in image['units']:
                        restore_entry(unit.get('rebind'))
        return saved
    except (FileNotFoundError, ValueError, OSError, EOFError, KeyError, TypeError):
        return {}
