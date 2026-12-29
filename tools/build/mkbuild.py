#!/usr/bin/env python3
"""Experimental make projection of the registered recipes and load-image graph.

No gate receipts or production authority are written. Generated files, objects,
imports and linked images live in build/; only this generator is source.
"""
import argparse
import bisect
from collections import Counter
import copy
from contextlib import contextmanager
import hashlib
import inspect
import json
import mmap
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.link.graph import Graph, number
from tools.link.combined import selected_images, object_metadata, slus_origins
from tools.link.prepare import load_gate, linklist_snapshot
from tools.build import content_cache, compile_tools, name_inputs, object_cache, slus_rodata_trim, cover as cover_list
from tools.build.recipe_cache import (RecipeCache, load as load_recipe_cache, is_structural, structural_digest,
                                      guard_links, per_record, GROUP)

STATE = ROOT / 'build/.state'
GENERATION_WRITES = None
RECIPE_CACHE = None
COMPILE_IMPORTS = None
CONTAINERS = {'main': 'MAIN_MAIN.BIN', 'town': 'TOWN_TOWN.BIN',
              'dungeon': 'DUNGEON_DUNGEON.BIN', 'ovmovie': 'OVMOVIE.BIN'}


def rel(path):
    # Paths passed here are already rooted; avoid constructing several pathlib
    # objects per recipe/input in the 18,000-row enumeration.
    value = os.path.abspath(path)
    prefix = os.fspath(ROOT) + os.sep
    if not value.startswith(prefix):
        raise ValueError('path outside build root: ' + value)
    return value[len(prefix):]


def sha(blob):
    return hashlib.sha256(blob).hexdigest()


def write(path, blob):
    path = Path(path)
    if GENERATION_WRITES is not None:
        GENERATION_WRITES.add(rel(path))
    if isinstance(blob, str):
        blob = blob.encode()
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_bytes() != blob:
        temporary = path.with_name(path.name + '.tmp')
        temporary.write_bytes(blob)
        temporary.replace(path)


def stamp(kind):
    """Content digest of a stamp's inputs: a stamp only changes when its inputs' bytes do."""
    names = read(STATE/(kind+'.list'))
    if kind == 'compiletools':
        compile_tools.verify(ROOT, names)
    inputs = hash_inputs(names)
    if kind == 'compiletools' and 'tools/build/mkbuild.py' in inputs:
        inputs['tools/build/mkbuild.py'] = compile_tools.semantic_digest(ROOT, 'tools/build/mkbuild.py')
    return json.dumps(dict(kind=kind, inputs=inputs), sort_keys=True, indent=1) + '\n'


def write_stamp(kind):
    write(STATE/(kind+'.ok'), stamp(kind))


def put(path, value):
    write(path, json.dumps(value, sort_keys=True, indent=2) + '\n')


def read(path):
    return json.loads(Path(path).read_text())


def run(argv, **kw):
    result = subprocess.run(list(map(str, argv)), cwd=kw.pop('cwd', ROOT),
                            capture_output=True, text=True,
                            pass_fds=tuple([int(os.environ['AZURE_COMPILE_SLOT_FD'])]) if os.environ.get('AZURE_COMPILE_SLOT_FD') else (), **kw)
    if result.returncode:
        raise ValueError(shlex.join(map(str, argv)) + '\n' + result.stderr[-5000:])
    return result.stdout


# The landing's accounting step (land_make.accounting) rewrites ledger/levels.jsonl AFTER configure, so every landing
# commit carries levels the build state never saw. The module L3/placement screens read it only inside configure
# checkpoints, so it is bound per checkpoint (like an undeclared probe) instead of content-guarding all of them: a
# levels-only change regenerates just the checkpoints whose screens read it.
RECORD_BOUND = {'ledger/levels.jsonl'}
# The ledger files and directories configure and bootstrap may read (relative to ledger/; a directory ends in '/').
# Every other ledger file is a review record nothing in configure or bootstrap reads, so it is outside the input
# inventory and the checkpoint guard: an edit to it leaves configure warm. Evidence: no module in the conservative
# import closure of tools/build, tools/gate, tools/link and tools/fidelity names any other ledger entry, and a
# configure fails if anything opens one (unread_inputs_enforced, in process and in python subprocesses), so a new
# reader must add its file here instead of reading it unbound. ledger/cache/ stays outside the inventory as before.
# levels.jsonl is read but bound per record (RECORD_BOUND). The review ledgers an strace and audit-hook trace of a
# forced bootstrap and of a cold `generate full` saw opened only to hash them (unions, fields, bridge_casts,
# prototype_floors, records.json) are named by the build tools only to keep them out.
CONFIGURE_LEDGERS = frozenset({
    'rows.jsonl', 'layout.jsonl', 'layout_inline.jsonl', 'tu_layout.jsonl', 'modules.jsonl', 'containers.jsonl',
    'instance_load_regions.jsonl', 'levels.jsonl', 'baseline.jsonl', 'gate.jsonl', 'gate_slus.jsonl', 'census.jsonl',
    'module_recipe_census.jsonl', 'module_split_fingerprint.jsonl', 'pins.jsonl',
    'pins_sample.jsonl', 'pins_site.jsonl', 'pins_strip.jsonl', 'pins_subsets.jsonl', '.ignore',
    'splits/', 'modules/', 'sweeps/', 'evidence/', 'agents/'})
_CONFIGURE_LEDGER_DIRS = tuple(n for n in CONFIGURE_LEDGERS if n.endswith('/'))


def unread_ledger(name):
    """True for a ledger file configure and bootstrap never read (outside CONFIGURE_LEDGERS and ledger/cache/)."""
    if not name.startswith('ledger/'):
        return False
    relative = name[len('ledger/'):].rstrip('/')
    # A configure directory itself (a recorded listing opens it) is read like its files.
    return not (relative in CONFIGURE_LEDGERS or relative + '/' in CONFIGURE_LEDGERS or relative == 'cache'
                or relative.startswith(_CONFIGURE_LEDGER_DIRS + ('cache/',)))


_UNREAD_ACTIVE = []


def _unread_audit(event, args):
    if not _UNREAD_ACTIVE or event != 'open' or not args or isinstance(args[0], int) or args[0] is None:
        return
    try:
        path = os.fsdecode(args[0])
    except TypeError:
        return
    if 'ledger' in path:
        physical = os.path.realpath(path)
        root = _UNREAD_ACTIVE[-1]
        if physical.startswith(root) and unread_ledger(physical[len(root):]):
            raise ValueError('configure read ' + rel(physical) + ', which CONFIGURE_LEDGERS leaves out of the '
                             'configure and bootstrap inputs; add it there before reading it')


UNREAD_HOOK = Path(__file__).resolve().parent/'unread_hook'


@contextmanager
def unread_inputs_enforced():
    """While active, opening a ledger file outside CONFIGURE_LEDGERS raises, in this process and in its python
    subprocesses (the environment carries the root and the allowed entries and puts
    tools/build/unread_hook/sitecustomize.py on PYTHONPATH): nothing binds their content. The variables are not
    AZURE_*, so they are not part of the configure environment."""
    if not _UNREAD_ACTIVE and not getattr(_unread_audit, 'installed', False):
        sys.addaudithook(_unread_audit)
        _unread_audit.installed = True
    root = os.path.realpath(ROOT) + os.sep
    _UNREAD_ACTIVE.append(root)
    saved = {k: os.environ.get(k) for k in ('MKBUILD_UNREAD_ROOT', 'MKBUILD_CONFIGURE_LEDGERS', 'PYTHONPATH')}
    os.environ['MKBUILD_UNREAD_ROOT'] = root
    os.environ['MKBUILD_CONFIGURE_LEDGERS'] = os.pathsep.join(sorted(CONFIGURE_LEDGERS | {'cache/'}))
    if UNREAD_HOOK.is_dir():
        os.environ['PYTHONPATH'] = os.pathsep.join([str(UNREAD_HOOK)] + ([saved['PYTHONPATH']] if saved['PYTHONPATH'] else []))
    try:
        yield
    finally:
        _UNREAD_ACTIVE.pop()
        for k, v in saved.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v


def configure_inputs(extra=(), inventory_receipt=None):
    # Landing/accounting code and ordinary documentation cannot alter a recipe.
    # Review inputs are added explicitly below, including reviews outside docs/.
    irrelevant = {'tools/build/land_make.py', 'tools/build/make_evidence.py'}
    names = content_cache.inventory(ROOT, ('src', 'include', 'config', 'tools/build',
                                          'tools/gate', 'tools/link', 'tools/fidelity'), irrelevant)
    if inventory_receipt is not None:
        inventory_receipt.update(names)
    names.update(['tools/common.py', 'tools/source_layout.py', 'tools/row_db.py',
                  'tools/overlay_module_evidence.py'])
    manifest = content_cache.load(ROOT/'config/overlays/modules.json')
    names.update(n for m in manifest.get('modules', ()) for n in m.get('review_inputs', ()))
    ledgers = {n for n in content_cache.inventory(ROOT, ('ledger',), RECORD_BOUND) if not unread_ledger(n)}
    names.update(ledgers)
    if inventory_receipt is not None:
        inventory_receipt.update(ledgers)
    names.update('work/disc/containers/' + name for name in CONTAINERS.values())
    names.update(['work/disc/extract/SLUS_006.14', 'baserom/slus_006.14'])
    names.update(['toolchain/genuine/bin/wibo', 'toolchain/genuine/psyq/psyq4.4/ASPSX.EXE'])
    names.update(['ledger/rows.jsonl', 'ledger/layout.jsonl', 'ledger/layout_inline.jsonl',
                  'ledger/tu_layout.jsonl', 'ledger/modules.jsonl', 'ledger/containers.jsonl',
                  'ledger/instance_load_regions.jsonl'])
    names.update(n for n in extra if n not in irrelevant and n not in RECORD_BOUND and not unread_ledger(n)
                 and not n.startswith(('build/.state/', 'build_slus/build/partition_sources/')))
    return names


def configure_links(views=True):
    result = content_cache.links(ROOT, ('src', 'include', 'config', 'tools', 'ledger'))
    if views:
        result.update(content_cache.links(ROOT, ('build_ovl', 'build_slus'), prune=('build', 'work')))
    return result


# Variables of the landing wrapper and the proof tools that no configure or bootstrap producer reads (only
# tools/build/land_make.py, which configure_inputs leaves out, and tools/lanes read them). Bound into the guard
# context they made the first configure of every run cold whenever its environment differed from the last one: the
# landing sets the native port and code map knobs, a proof or a manual make does not.
UNREAD_ENVIRONMENT = frozenset({'AZURE_NATIVE_PORT', 'AZURE_CODEMAP_REFRESH', 'AZURE_CODEMAP_TIMEOUT',
                                'AZURE_SCRUB_PATTERNS', 'AZURE_PROVE_JOBS', 'AZURE_SEED_BUILD'})


def configure_environment():
    return {k:v for k,v in os.environ.items() if k not in UNREAD_ENVIRONMENT
            and ((k.startswith(('AZURE_', 'MASPSX_')) and not k.startswith(('AZURE_OBJECT_', 'AZURE_COMPILE_')))
                 or k in ('RAW', 'EXP', 'SRCROOT', 'CPATH', 'C_INCLUDE_PATH', 'CPLUS_INCLUDE_PATH', 'OBJC_INCLUDE_PATH'))}


def guard_changes(previous, inputs, context):
    """Why the checkpoint guard of the last configure no longer holds: root, environment, view links and the
    authority inputs (content-bound configure inputs outside src/ and include/) whose bytes changed."""
    reasons = []
    if previous.get('root') != context['root']:
        reasons.append('root %s -> %s' % (previous.get('root'), context['root']))
    if previous.get('environment') != context['environment']:
        old, new = previous.get('environment') or {}, context['environment']
        reasons.append('environment ' + ', '.join(sorted(k for k in set(old) | set(new) if old.get(k) != new.get(k))))
    if guard_links(previous.get('links', {})) != context['links']:
        reasons.append('view links')
    old_inputs = previous.get('inputs') or {}
    changed = sorted(n for n in set(old_inputs) | set(inputs) if not per_record(n) and not is_structural(n)
                     and old_inputs.get(n) != inputs.get(n))
    if changed:
        reasons.append('%d authority input(s): %s%s' % (len(changed), ', '.join(changed[:6]),
                                                       ', ...' if len(changed) > 6 else ''))
    return reasons


def bootstrap_source_inputs():
    """Sources the module manifests name, recorded in bootstrap.json (None: a manifest is missing).

    View projection/export depends on names and layout, not ordinary TU bytes. An strace of a forced bootstrap
    (every producer and subprocess) shows that the only source bytes it reads are the overlay module loader's
    storage-slot validation (overlay_native_allocations.slot_literal, whose value validate discards); the SLUS
    module/partition producers and every view producer read none. Configure's 'modules' checkpoint repeats that
    validation with each source it reads bound to its record, so a body edit of an existing source cannot change a
    view output and any validation failure still fails configure. Unknown/missing manifests keep the full path.
    """
    overlay = ROOT/'config/overlays/modules.json'
    slus = ROOT/'config/slus_modules.json'
    if not overlay.is_file() or not slus.is_file():
        return None
    from tools.gate.source_layout import slus_source
    def strings(value):
        if isinstance(value, str):
            yield value
        elif isinstance(value, dict):
            for v in value.values():
                yield from strings(v)
        elif isinstance(value, list):
            for v in value:
                yield from strings(v)
    names = set()
    for manifest in ('config/overlays/modules.json', 'config/overlays/module_placements.json',
                     'config/slus_modules.json', 'config/slus_partitions.json'):
        path = ROOT/manifest
        if not path.is_file():
            continue
        for name in strings(read(path)):
            if not name.startswith(('src/', 'include/')):
                continue
            names.add(name)
            resolved = (ROOT/name).resolve()
            if resolved.is_relative_to(ROOT):
                names.add(rel(resolved))
            if manifest.startswith('config/slus_') and name.startswith('src/'):
                names.add(rel(slus_source(name, ROOT)))
    return sorted(names)


def bootstrap_inputs():
    # Native review notes are mirrored wholesale into the proof view. Keep
    # their export inventory in bootstrap, rather than the recipe guard.
    return configure_inputs() | content_cache.inventory(ROOT, ('tools/learnings',))


def export_layout():
    if not (ROOT/'tools/build/export_gate_tools.py').is_file():
        return {}
    from tools.build.export_gate_tools import inputs
    files, directories = inputs(ROOT)
    return dict(files=sorted(map(str, files)), directories=sorted(map(str, directories)))


def bootstrap(snapshot=None):
    with unread_inputs_enforced():
        _bootstrap_cached(snapshot)


def _bootstrap_cached(snapshot=None):
    # The generate CLI calls bootstrap immediately before generation. Reuse
    # hashes whose inode, size, mtime and ctime are still identical; Snapshot
    # re-reads any path changed by bootstrap or another process.
    if snapshot is None:
        snapshot = content_cache.Snapshot(ROOT)
    marker = STATE/'bootstrap.json'
    before = snapshot.hashes(bootstrap_inputs())
    structure = {n: structural_digest(ROOT, n, v) for n, v in before.items() if is_structural(n)}
    tool_layout = export_layout()
    input_links = configure_links(views=False)
    all_links = configure_links()
    previous = content_cache.load(marker)
    valid = (previous.get('root') == str(ROOT) and previous.get('environment') == configure_environment()
            and previous.get('export_layout') == tool_layout
            and previous.get('links') == all_links and previous.get('outputs')
            and all(v is not None for v in previous['outputs'].values())
            and snapshot.hashes(previous['outputs']) == previous['outputs'])
    if valid and previous.get('inputs') == before:
        print('Build views unchanged (content verified)', flush=True)
        return
    old = previous.get('inputs', {})
    changed = {n for n in set(old) | set(before) if old.get(n) != before.get(n)}
    sensitive = previous.get('source_sensitive')
    old_structure = previous.get('structure', {})
    def view_neutral(n):
        if n.startswith(('src/', 'include/')):
            return True  # body edit of an existing file (bootstrap_source_inputs)
        # The bootstrap producers read layout_inline only for its member -> TU mapping and never open the link graph
        # (strace of a forced bootstrap), so edits that keep their structure leave every view output as it is.
        return is_structural(n) and old_structure.get(n) is not None and old_structure.get(n) == structure.get(n)
    projected = {'/'.join(n.split('/')[:3]) for n in old if n.startswith('src/')}
    def presence_neutral(n):
        """A source or header added or removed where no view producer looks. The producers list only the entries
        layout_flat projects (every src/<dir>/<entry>, which build_slus/src and its src/*.c glob mirror) and
        include/ only as one directory link; they test the existence of the module manifests' sources and of
        ledger/tu_layout.jsonl's move targets. A file below a projected entry that existed before and still does
        is invisible to them."""
        parts = n.split('/')
        if n in sensitive or n in moved:
            return False
        if parts[0] == 'include':
            return True
        entry = '/'.join(parts[:3])
        return parts[0] == 'src' and len(parts) >= 4 and entry in projected and (ROOT/entry).is_dir()
    moved = set()
    if valid and sensitive is not None and set(old) != set(before):
        from tools.gate.source_layout import tu_moves
        moved = {n for pair in tu_moves(ROOT).items() for n in pair}
    def neutral(n):
        if old.get(n) is not None and before.get(n) is not None:
            return view_neutral(n)
        return presence_neutral(n)
    if valid and sensitive is not None and all(neutral(n) for n in changed):
        # Every view output is current. The name/authority/link guards prove
        # that these particular body edits cannot change bootstrap's outputs.
        # Generate independently checks production recipe/module read sets.
        if (before != snapshot.hashes(before) or all_links != configure_links()
                or tool_layout != export_layout()):
            raise ValueError('bootstrap inputs changed during generation')
        put(STATE/'setup.ok', dict(inputs_sha256=sha(json.dumps(before, sort_keys=True).encode())))
        outputs = dict(previous['outputs'])
        outputs['build/.state/setup.ok'] = sha((STATE/'setup.ok').read_bytes())
        content_cache.save(marker, dict(root=str(ROOT), environment=configure_environment(), links=all_links,
                                       inputs=before, outputs=outputs, source_sensitive=sensitive, export_layout=tool_layout,
                                       structure=structure))
        added = sum(n not in old for n in before) + sum(n not in before for n in old)
        print('Build views unchanged (source-only edit%s; content verified)'
              % (f', {added} source/header file(s) added or removed below the projected entries' if added else ''),
              flush=True)
        return
    _bootstrap()
    outputs = content_cache.inventory(ROOT, ('build_ovl/tools', 'build_slus/config/generated', 'build_slus/asm', 'build_slus/assets'))
    outputs.update(['build_slus/build.ninja', 'build_slus/build/slus_006.14.ld', 'build/.state/setup.ok'])
    after = snapshot.hashes(bootstrap_inputs())
    # The module graph is a bootstrap output, included in the next input snapshot.
    graph_output = 'ledger/splits/overlay_modules.build.json'
    if {k:v for k,v in before.items() if k != graph_output} != {k:v for k,v in after.items() if k != graph_output}:
        raise ValueError('bootstrap inputs changed during generation')
    if input_links != configure_links(views=False) or tool_layout != export_layout():
        raise ValueError('bootstrap input links changed during generation')
    put(STATE/'setup.ok', dict(inputs_sha256=sha(json.dumps(after, sort_keys=True).encode())))
    content_cache.save(marker, dict(root=str(ROOT), environment=configure_environment(), links=configure_links(),
                                    inputs=after, outputs=snapshot.hashes(outputs),
                                    source_sensitive=bootstrap_source_inputs(), export_layout=tool_layout,
                                    structure={n: structural_digest(ROOT, n, v) for n, v in after.items() if is_structural(n)}))


def _bootstrap():
    run(['bash', 'tools/build/mk_slus_root.sh'])
    view = ROOT / 'build_slus'
    split_script = view/'build/slus_006.14.ld'
    # By content: a checkout or a copy can bring another split with an older time than the script made from the last one.
    split_of = view/'build/slus_006.14.split_sha256'
    # The symbol list too: splat reads it for the names in the pieces and in the lists of undefined symbols.
    wanted = sha(b'\0'.join((ROOT/'config'/n).read_bytes() for n in ('slus_006.14.yaml', 'slus_006.14.symbols.txt')))
    if not split_script.exists() or not split_of.exists() or split_of.read_text() != wanted:
        split_of.unlink(missing_ok=True)
        for made in ('asm', 'assets'):          # splat leaves the pieces of the last split, configure.py links every piece it finds
            shutil.rmtree(view/made, ignore_errors=True)
        run(['.venv/bin/splat', 'split', 'config/slus_006.14.yaml'], cwd=view)
        split_of.parent.mkdir(parents=True, exist_ok=True)
        split_of.write_text(wanted)
    run(['python3', 'tools/configure.py'], cwd=view)
    run(['bash', 'tools/build/mk_ovl_root.sh'])
    STATE.mkdir(parents=True, exist_ok=True)
    write(ROOT / 'build/.ignore', '*\n')
    write(ROOT / 'build/.gitignore', '*\n')


def make_path(value):
    if any(c in value for c in '\n\r:#$%\\ '):
        raise ValueError('unsupported make path: ' + value)
    return value


def rule(targets, deps, command):
    targets = list(map(make_path, targets))
    deps = sorted(set(map(make_path, deps)))
    op = ' &:' if len(targets) > 1 else ':'
    return (' '.join(targets) + op + ' ' + ' '.join(deps) + '\n\t@' +
            command.replace('$', '$$') + '\n\n')


def ninja_edges(text):
    """Read the deliberately small Ninja dialect emitted by configure.py.

    Expand its commands verbatim; do not maintain a second SLUS compiler table.
    Reject new syntax rather than silently dropping dependencies.
    """
    rules, globals_, edges = {}, {}, []
    current = None
    for line in text.splitlines():
        if not line or line.startswith('#') or line.startswith('default '):
            continue
        if line.startswith('  '):
            key, value = line.strip().split(' =', 1)
            value = value.lstrip()
            current[key] = value
        elif line.startswith('rule '):
            current = rules.setdefault(line[5:], {})
        elif line.startswith('build '):
            outputs, rest = line[6:].split(': ', 1)
            tokens = rest.split()
            edge = dict(outputs=outputs.split(), rule=tokens.pop(0), explicit=[], deps=[], vars={})
            implicit = False
            for token in tokens:
                if token in ('|', '||'):
                    implicit = True
                else:
                    edge['deps'].append(token)
                    if not implicit:
                        edge['explicit'].append(token)
            edges.append(edge)
            current = edge['vars']
        elif ' = ' in line:
            key, value = line.split(' = ', 1)
            globals_[key] = value
            current = globals_
        else:
            raise ValueError('unsupported Ninja syntax: ' + line[:100])
    for edge in edges:
        variables = dict(globals_, **edge['vars'], **{'in': ' '.join(edge['explicit']),
                         'out': ' '.join(edge['outputs'])})
        def expand(value):
            return re.sub(r'\$(?:\{(\w+)\}|(\w+)|(.))',
                          lambda m: expand(variables.get(m[1] or m[2], '')) if m[1] or m[2] else m[3], value)
        edge['command'] = '' if edge['rule'] == 'phony' else expand(rules[edge['rule']]['command'])
    return edges


def one_script_command(command):
    argv = shlex.split(command)
    transformed, fragments = [], []
    cursor = 0
    while cursor < len(argv):
        if argv[cursor] == '-T':
            fragments.append('build_slus/' + argv[cursor+1])
            if len(fragments) == 1:
                transformed += ['-T', '../build/.state/link/slus_slus_bin/image.ld']
            cursor += 2
        else:
            transformed.append(argv[cursor])
            cursor += 1
    if not fragments:
        raise ValueError('SLUS recipe has no linker script')
    return transformed, fragments


def slus_script():
    graph = Graph(ROOT/'config/link_graph')
    fragments = read(STATE/'slus_scripts.json')
    if fragments[0] != graph.manifest['build']['slus']['recipe']:
        raise ValueError('SLUS recipe differs from graph registration')
    text = ['/* Generated from link graph SLUS recipe; original fragment order. */']
    for name in fragments:
        text += ['/* ' + name + ' */', (ROOT/name).read_text()]
    write(STATE/'link/slus_slus_bin/image.ld', '\n'.join(text)+'\n')


def name_dependency(output, names):
    # Compile/link products own these witnesses. They are not configure outputs:
    # the first real compile discovers its assembly vocabulary after configure.
    path = STATE/'name-inputs'/(sha(output.encode())[:24]+'.json')
    name_inputs.refresh(path, names, ROOT)
    return rel(path)


@contextmanager
def name_trace(path, merge=False):
    trace = Path(path).with_name(Path(path).name + '.trace')
    trace.unlink(missing_ok=True)
    keys = ('CCPROC_NAMES_TRACE', 'CCPROC_CONFIG_ROOT', 'CCPROC_NAMES_MERGE')
    previous = {k: os.environ.pop(k, None) for k in keys}
    os.environ.update(CCPROC_NAMES_TRACE=str(trace), CCPROC_CONFIG_ROOT=str(ROOT),
                      CCPROC_NAMES_MERGE='1' if merge else '0')
    try:
        yield str(trace)
        value = name_inputs.verify(trace, name_inputs.table(ROOT/'config/names.tsv'), ROOT)
        name_inputs.write(path, value)
    finally:
        trace.unlink(missing_ok=True)
        for key, value in previous.items():
            os.environ.pop(key, None)
            if value is not None:
                os.environ[key] = value


def slus_compile_one(path):
    object_cache.compile_recipe(ROOT, path, lambda: slus_compile_uncached(path))


def slus_compile_uncached(path):
    spec = read(path)
    (ROOT/spec['output']).parent.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ)
    for key in ('AZURE_MASPSX', 'AZURE_MASPSX_COMPANION'):
        env.pop(key, None)
    if spec.get('name_input'):
        with name_trace(ROOT/spec['name_input']) as trace:
            env.update({key: os.environ[key] for key in ('CCPROC_CONFIG_ROOT', 'CCPROC_NAMES_MERGE')})
            env['CCPROC_NAMES_TRACE'] = trace
            run(['bash', '-c', spec['command']], cwd=ROOT/'build_slus', env=env)
    else:
        run(['bash', '-c', spec['command']], cwd=ROOT/'build_slus', env=env)
    target = ROOT/spec['output']
    target.touch()  # Acknowledge the witness published by this compile.
    put(target.with_suffix('.proof.json'), dict(object_sha256=sha(target.read_bytes()),
        recipe_sha256=sha(Path(path).read_bytes()), inputs=hash_inputs(spec['dependencies']),
        compiler_imports=compiler_imports()))
    print('CC' if spec.get('name_input') else 'AS', spec['output'], flush=True)


def slus_rules(headers):
    edges = ninja_edges((ROOT / 'build_slus/build.ninja').read_text())
    # A cold checkout has not rendered partition bodies yet. Use the registered
    # producer verbatim before scanning includes; it validates coverage and
    # preserves content-identical output mtimes. The emitted make edge remains.
    for edge in edges:
        if edge['rule'] == 'partition_render':
            run(['bash', '-c', edge['command']], cwd=ROOT/'build_slus')
            if GENERATION_WRITES is not None:
                GENERATION_WRITES.update('build_slus/' + n for n in edge['outputs'])
    output, cc = [], 0
    names = name_inputs.table(ROOT/'config/names.tsv')
    for edge in edges:
        if edge['rule'] == 'sha1':
            continue
        deps = ['build_slus/' + d for d in edge['deps']]
        if edge['rule'] in ('cc', 'as'):
            deps += ['build/.state/compiletools.ok']
            import overlay_module_gate as M
            starts = [d for d in edge['explicit'] if d.endswith(('.c', '.s'))]
            deps += ['build_slus/' + d for d in include_closure(M, ROOT/'build_slus', starts)]
        if edge['rule'] == 'cc':
            cc += 1
        targets = ['build_slus/' + t for t in edge['outputs']]
        directories = sorted({str(Path(t).parent) for t in targets})
        if edge['rule'] == 'phony':
            output.append(' '.join(targets) + ': ' + ' '.join(sorted(set(deps))) + '\n')
            continue
        if edge['rule'] == 'link':
            argv, fragments = one_script_command(edge['command'])
            put(STATE/'slus_scripts.json', fragments)
            script = 'build/.state/link/slus_slus_bin/image.ld'
            output.append(rule([script], fragments + ['config/link_graph/graph.json'], 'python3 tools/build/mkbuild.py slus_script'))
            deps.append(script)
            edge['command'] = shlex.join(argv + ['-Map', 'build/slus_006.14.map'])
        if edge['rule'] == 'cc':
            # Ninja's module manifest dependency covers every module. Bind the
            # selected row and run the postprocessor against that same slice.
            manifest = 'build_slus/config/slus_modules.json'
            if manifest in deps:
                from tools.build.retail_spans import load_json
                doc = load_json(ROOT/manifest, ROOT)
                selected = [m for m in doc['modules'] if m['source'] in edge['explicit']]
                if len(selected) != 1:
                    raise ValueError('SLUS compile has no unique manifest row')
                module_path = ROOT/'build_slus/config/generated'/('make_module_'+sha(targets[0].encode())[:24]+'.json')
                put(module_path, dict(doc, modules=selected))
                deps = [n for n in deps if n != manifest] + [rel(module_path)]
                edge['command'] = edge['command'].replace('config/slus_modules.json',
                    module_path.relative_to(ROOT/'build_slus').as_posix())
            ccver = edge['vars']['ccver']
            deps += ['toolchain/compilers/gcc-' + ccver + '/' + tool for tool in ('gcc', 'cc1', 'cpp')]
            name_input = name_dependency(targets[0], names)
            deps.append(name_input)
            recipe_path = STATE/'slus-recipes'/(sha(targets[0].encode())[:24]+'.json')
            put(recipe_path, dict(command=edge['command'], name_input=name_input,
                                 output=targets[0], dependencies=sorted(set(deps))))
            deps.append(rel(recipe_path))
            output.append(rule(targets, deps,
                               f'python3 tools/build/mkbuild.py slus_compile {rel(recipe_path)}'))
            continue
        if edge['rule'] == 'as':
            recipe_path = ROOT/'build/.state/slus-recipes'/(sha(targets[0].encode())[:24]+'.json')
            put(recipe_path, dict(command=edge['command'], output=targets[0], dependencies=sorted(set(deps))))
            output.append(rule(targets, deps + [rel(recipe_path)],
                               f'python3 tools/build/mkbuild.py slus_compile {rel(recipe_path)}'))
            continue
        clean_env = 'env -u AZURE_MASPSX -u AZURE_MASPSX_COMPANION '
        command = 'mkdir -p ' + shlex.join(directories) + '; cd build_slus && ' + clean_env + 'bash -c ' + shlex.quote(edge['command'])
        output.append(rule(targets, deps, command))
    output.append(rule(['build/slus_slus_bin.bin'], ['build_slus/build/slus_006.14'],
                       'python3 tools/build/mkbuild.py slus'))
    return output, cc


def module_allocations(m, G):
    if G.Z.enabled(m):
        return [{k: a[k] for k in ('section', 'foff', 'vma', 'size', 'link_alignment')}
                for a in m['allocations']]
    first = G.module_first(m)
    prefix = sum(a['size'] for a in m['owned_data'])
    result = []
    if prefix:
        result.append(dict(section='.rodata', foff=first['foff'], vma=first['vma'],
                           size=prefix, link_alignment=4))
    result.append(dict(section='.text.*', foff=first['foff'] + prefix,
                       vma=first['vma'] + prefix, size=G.module_size(m) - prefix, link_alignment=4))
    return result


@contextmanager
def immutable_selection(gate):
    """Memoize read-only recipe tables inside one content-guarded generation.

    The production rowbase selector is called once per distinct interval, at a
    representative offset with identical interval membership. Its return value
    and validation remain authoritative. Nothing is persisted as gate evidence.
    """
    import gate_read_cache as cache
    records_original, delta_original = cache.read_records, gate._rowbase_proven_delta
    decoded, hashes, boundaries, answers = {}, {}, {}, {}
    def records(path):
        cache.memo_read(path)
        key = Path(path).absolute()
        if key not in decoded:
            hashes[key] = sha(key.read_bytes())
            decoded[key] = records_original(path)
        return decoded[key]
    def delta(family, offset):
        path = gate.cfg_path(f'config/overlays/{family}.rowbase.jsonl')
        cache.memo_read(path)
        if family not in boundaries:
            edges = {0}
            if path.exists():
                for r in records(path):
                    edges.update((number(r['foff_start']), number(r['foff_end'])))
            boundaries[family] = sorted(edges)
        edge = boundaries[family][bisect.bisect_right(boundaries[family], offset)-1]
        key = (family, edge)
        if key not in answers:
            answers[key] = delta_original(family, edge)
        return answers[key]
    cache.read_records, gate._rowbase_proven_delta = records, delta
    try:
        yield
    finally:
        cache.read_records, gate._rowbase_proven_delta = records_original, delta_original
        if any(sha(path.read_bytes()) != expected for path,expected in hashes.items()):
            raise ValueError('recipe selection inputs changed during generation')


INPUT_DIGESTS = {}

def hash_inputs(paths):
    result = {}
    for name in sorted(set(paths)):
        path = ROOT/name
        st = path.stat()
        stamp = (st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns)
        previous = INPUT_DIGESTS.get(str(path))
        if previous is None or previous[0] != stamp:
            previous = (stamp, sha(path.read_bytes()))
            INPUT_DIGESTS[str(path)] = previous
        result[name] = previous[1]
    return result


def genuine_status():
    paths = ['toolchain/genuine/bin/wibo', 'toolchain/genuine/psyq/psyq4.4/ASPSX.EXE']
    missing = [p for p in paths if not (ROOT/p).is_file()]
    if missing:
        return dict(mode='maspsx_only', missing=missing,
                    description='maspsx only; genuine ASPSX unavailable: ' + ', '.join(missing) + '; provision with tools/setup.sh --psyq DIR')
    return dict(mode='genuine_aspsx_verified', tools=hash_inputs(paths),
                description='native TUs use the canonical whole-TU genuine ASPSX 2.79 comparison; final ELF objects use maspsx')


def attest_graph(graph, registry):
    """Refresh source/layout witnesses; retain independent graph extent/cell guards."""
    sys.path.insert(0, str(ROOT/'tools'))
    from gate.source_layout import row_relative
    inputs = hash_inputs(graph.manifest.get('inputs', {}))
    for path in ('ledger/containers.jsonl', 'ledger/splits/slus.jsonl', 'ledger/instance_load_regions.jsonl'):
        if inputs[path] != graph.manifest['inputs'][path]:
            raise ValueError('graph layout authority changed: ' + path)
    tus, placements = {}, {}
    modules = {m['key']: m for m in read(ROOT/'config/overlays/modules.json')['modules']}
    for key, tu in graph.tus.items():
        if key.startswith('module/'):
            m = modules[key[7:]]
            if tu['recipe_witness'] != m['recipe']:
                raise ValueError('graph TU/cell disagrees: ' + key)
            source, recipe = m['source'], m['recipe']
            home = key
        else:
            row = registry[key]
            home = row.get('source_row') or key
            if tu['recipe_witness'].get('cfg') != row['cfg']:
                raise ValueError('graph TU/cell disagrees: ' + key)
            source = row_relative(registry[home], ROOT)
            recipe = {k: registry[home].get(k) for k in ('cfg', 'row_asflags', 'gate_config')}
        if not (ROOT/source).resolve().is_relative_to(ROOT):
            raise ValueError('graph TU escapes checkout: ' + key)
        tus[key] = dict(home=home, source=source, source_sha256=sha((ROOT/source).read_bytes()), recipe=recipe)
    for key, entry in graph.entries.items():
        if entry['kind'] != 'tu':
            continue
        a = entry['attributes']
        witness = entry.get('recipe_witness', graph.tus[entry['tu']]['recipe_witness'])
        row = registry[a['row']]
        if (row['foff'], row['size'], row['cfg']) != (number(a['foff']), number(a['size']), witness['cfg']):
            raise ValueError('live registry differs from graph placement: ' + a['row'])
        if row.get('row_asflags') != witness.get('row_asflags'):
            raise ValueError('live assembler flags differ from graph placement: ' + a['row'])
        placements[key] = dict(row=row['id'], home=row.get('source_row') or row['id'],
                               cfg=row['cfg'], row_asflags=row.get('row_asflags'))
    return dict(schema='azure-clean.live-graph.v1', inputs=inputs, tus=tus, placements=placements)


def build_native(spec, target):
    """Use the existing native builder, including its real ASPSX leg, once per TU."""
    import tempfile
    import types
    load_gate(ROOT)
    import overlay_module_gate as M
    # Keep the SDK's short DOS paths and every temporary file in this checkout.
    proxy = types.SimpleNamespace(TemporaryDirectory=lambda **kw: tempfile.TemporaryDirectory(prefix='g', dir=STATE/'tmp'))
    old_m, old_z = M.tempfile, M.Z.tempfile
    old_gate_tool = M.gate_tool
    M.gate_tool = lambda root, name: Path(root)/'tools/build/ccproc.py' if name == 'ccproc.py' else old_gate_tool(root, name)
    M.tempfile = M.Z.tempfile = proxy
    try:
        receipt, _ = M.build(spec['module'], STATE/'native'/spec['module']['key'], ROOT, artifact_only=True)
    finally:
        M.tempfile, M.Z.tempfile = old_m, old_z
        M.gate_tool = old_gate_tool
    if receipt['genuine']['result'] != 'MATCH':
        raise ValueError('canonical genuine ASPSX comparison failed')
    shutil.copyfile(STATE/'native'/spec['module']['key']/'module.o', target)


def extend_checks(images, recipes, row_plans, registry, modules, module_jobs, docs, gate):
    """Every compiled recipe gets a byte-checked placement, including diagnostic layouts."""
    by_extent = {}
    for row in registry.values():
        if row.get('foff') is not None:
            by_extent.setdefault((row['container'], row['foff'], row['size']), []).append(row)
    for family in CONTAINERS:
        for line in (ROOT/'ledger/splits'/(family+'.jsonl')).read_text().splitlines():
            r = json.loads(line)
            if r.get('result') == 'MATCH' and r.get('source_kind') in {'platform_asm', 'game_asm'}:
                row = dict(r, id=family+'/'+r['func_vram'], container=family)
                by_extent.setdefault((family, r['foff'], r['size']), []).append(row)
    row_lookup = dict(registry)
    row_lookup.update((r['id'],r) for values in by_extent.values() for r in values)
    def unit_rows(family, unit):
        if not unit.get('module'):
            return [r['id'] for r in by_extent.get((family, unit['off'], unit['size']), [])]
        import overlay_module_gate as M
        m = modules[unit['module']]
        delta = unit['allocations'][0]['foff']-module_allocations(m, M)[0]['foff']
        return [r['id'] for a in M.all_members(m)
                for r in by_extent.get((family, a['foff']+delta, a['size']), [])]
    for spec in images.values():
        for u in spec['units']:
            u['rows'] = unit_rows(spec['image'].split('/')[0], u)
    used = {u['recipe'] for spec in images.values() for u in spec['units']}
    outside = []
    for key in sorted(set(recipes)-used):
        recipe = recipes[key]
        if 'module' in recipe:
            m = recipe['module']
            import overlay_module_gate as M
            family = m['container']
            allocations = module_allocations(m, M)
            start = min(a['foff'] for a in allocations)
            end = max(a['foff']+a['size'] for a in allocations)
            unit = dict(recipe=key, allocations=allocations, imports={a['symbol']:a['vma'] for a in m['imports']}, module=m['key'])
        else:
            family, start, size = next(k for k,v in row_plans.items() if v['recipe'] == key)
            plan = row_plans[(family,start,size)]
            vma = plan['recipe_vma']
            if vma is None:
                rows = by_extent.get((family,start,size), [])
                if not rows:
                    raise ValueError('extra recipe has no registered placement: ' + key)
                window = gate.load_yaml(ROOT/rows[0]['gate_config'])['standalone_build']['window']
                vma = number(window['vram_start']) + start-number(window['file_start'])
            end = start+size
            unit = dict(plan, off=start, size=size, vma=vma)
        unit['rows'] = unit_rows(family, unit)
        rows = [row_lookup[r] for r in unit['rows']]
        containing = sorted(image for image,doc in docs.items() if doc['container'] == family
                            and number(doc['foff']) <= start and end <= number(doc['foff'])+number(doc['size']))
        if any(r.get('source_row') for r in rows):
            category = 'placement-only view'
        elif containing:
            category = 'alternate bank layout'
        else:
            category = 'diagnostic/relink copy window'
        image = family+'/check_'+key
        tag = image.replace('/', '_')
        images[tag] = dict(image=image, tag=tag, container='work/disc/containers/'+CONTAINERS[family],
                           start=start, size=end-start, vma=None, units=[unit], output='build/'+tag+'.bin',
                           document={}, check_recipe=key)
        outside.append(dict(recipe=key, rows=unit['rows'], windows=sorted({r['gate_config'] for r in rows}),
                            classification=category, source=recipe['source'], graph_views=containing,
                            why='registered MATCH recipe has no allocation in the 402 selected load extents',
                            image=image, start=start, size=end-start, resolution='compile, link and compare this extra layout with the disc extent'))
    return outside


def extend_placement_checks(images, recipes, row_plans, registry, modules, module_jobs, placements, gate):
    """Cover remaining registered placements even when their recipe was checked elsewhere."""
    import overlay_module_gate as M
    covered = {r for image in images.values() for u in image['units'] for r in u.get('rows', [])}
    candidates = []
    for m in modules.values():
        candidates.append((m, M.all_members(m), module_allocations(m,M), m['imports']))
    for p in placements:
        m = modules[p['module']]
        delta = p['projected'][0]['foff']-M.module_first(m)['foff']
        vdelta = p['projected'][0]['vma']-M.module_first(m)['vma']
        allocations = p.get('allocations') or [dict(a,foff=a['foff']+delta,vma=a['vma']+vdelta) for a in module_allocations(m,M)]
        candidates.append((m,p['projected'],allocations,p['imports']))
    checks, holds = [], []
    for rid,row in sorted(registry.items()):
        if row['kind'] != 'overlay' or rid in covered:
            continue
        family, start, size = row['container'],row['foff'],row['size']
        plan = row_plans.get((family,start,size))
        if plan:
            vma = plan['recipe_vma']
            if vma is None:
                window = gate.load_yaml(ROOT/row['gate_config'])['standalone_build']['window']
                vma = number(window['vram_start'])+start-number(window['file_start'])
            unit = dict(plan,off=start,size=size,vma=vma,rows=[rid])
            end = start+size
        else:
            candidate = next((c for c in candidates if any(a['id']==rid for a in c[1])),None)
            if candidate is None:
                holds.append(dict(row=rid,reason='no production ordinary recipe or complete native placement',window=row['gate_config']))
                continue
            m,members,allocations,imports = candidate
            start = min(a['foff'] for a in allocations);end = max(a['foff']+a['size'] for a in allocations)
            unit = dict(recipe=module_jobs[m['key']],module=m['key'],allocations=allocations,
                        imports={a['symbol']:a['vma'] for a in imports},rows=[a['id'] for a in members])
        covered.update(unit['rows'])
        image = family+'/check_place_'+sha(rid.encode())[:24];tag=image.replace('/','_')
        images[tag] = dict(image=image,tag=tag,container='work/disc/containers/'+CONTAINERS[family],start=start,size=end-start,
                           vma=None,units=[unit],output='build/'+tag+'.bin',document={})
        checks.append(dict(image=image,start=start,size=end-start,recipe=unit['recipe'],rows=unit['rows'],
                           windows=sorted({registry[r]['gate_config'] for r in unit['rows']}),reason='recipe proven elsewhere; this registered placement was outside the selected extents'))
    if holds:
        put(STATE/'placement_holds.json',holds)
        raise ValueError('unproven registered placements: '+', '.join(r['row'] for r in holds[:10]))
    return checks


def include_closure(module, root, starts):
    return RECIPE_CACHE.closure(module, root, starts) if RECIPE_CACHE is not None else module.closure(root, starts)


def include_closure_probed(module, root, starts):
    """(closure files, ROOT-relative resolution misses). A checkpoint that records an include closure in its value
    binds the misses too: the configure guard no longer binds source/include presence (recipe_cache.guard_for)."""
    found = include_closure(module, root, starts)
    probes = RECIPE_CACHE.closure_probe_names() if RECIPE_CACHE is not None else None
    if probes is None:
        probes = sorted({rel(Path(os.path.realpath(p))) for p in module.closure_probes(root, starts)
                         if Path(os.path.realpath(p)).is_relative_to(ROOT)})
    return found, probes


# The configure guard leaves the name table to the records that read it (recipe_cache.PER_RECORD). The module
# loaders' storage validators read it through a process memo (overlay_native_allocations._source_aliases), so only
# the first reader observes it: every module checkpoint binds it explicitly.
NAME_TABLE = ('config/names.tsv',)
GRAPH_INPUTS = (GROUP + 'config/link_graph/',)
# linklist_snapshot decodes the link lists before the two table loaders run, and hands the placements their modules: both
# records bind these lists explicitly, whether or not the loader opens them itself.
TABLE_INPUTS = NAME_TABLE + ('config/overlays/modules.json', GROUP + 'config/link/')


def checkpoint(key, produce, dependencies=None, copy_value=True, bind=()):
    return RECIPE_CACHE.memo(key, produce, dependencies, copy_value, bind) if RECIPE_CACHE is not None else produce()


@contextmanager
def announcing(gate):
    """Every process copy of a record list (recipe_cache.RECORD_LISTS) names its file on each access.

    The gate modules keep decoded lists for the whole process, and linklist_snapshot freezes the link lists, the
    module table and the placements. Only the first checkpoint that needs one would open the file; the others have to
    record it as well. The gate modules themselves stay as they are: their bytes are part of every module's
    certificate. Entered inside linklist_snapshot, so that it covers the frozen loaders."""
    import gate_read_cache as cache
    import linklist
    import overlay_as_flags as flags
    import overlay_module_gate as M
    import overlay_module_placements as P
    import rowbase_identity as regions
    overlays = gate.ROOT/'config/overlays'
    def announced(function, paths):
        def call(*args, **kwargs):
            for path in paths(*args, **kwargs):
                cache.memo_read(path)
            return function(*args, **kwargs)
        return call
    patches = [(linklist, '_stamp', lambda paths: list(paths)), (flags, '_stamp', lambda path: [path]),
               (regions, '_stamp', lambda path: [path]),
               (gate, 'rodata_owner', lambda family, foff: [overlays/f'{family}.rodata_owners.jsonl']),
               (linklist, 'load', lambda root: [linklist.link_dir(root)]),
               (M, 'load_modules', lambda *a, **k: [overlays/'modules.json']),
               (P, 'load', lambda *a, **k: [overlays/'module_placements.json', overlays/'modules.json'])]
    originals = [(module, name, getattr(module, name)) for module, name, _ in patches]
    try:
        for module, name, paths in patches:
            setattr(module, name, announced(getattr(module, name), paths))
        yield
    finally:
        for module, name, function in originals:
            setattr(module, name, function)


def digest_of(*values):
    """A checkpoint key's part for values that were derived outside the checkpoint and are used inside it."""
    return sha(json.dumps(values, sort_keys=True, default=lambda v: rel(v) if isinstance(v, Path) else repr(v)).encode())[:24]


@contextmanager
def cached_selection(gate):
    """Retain authoritative module validation until one of its reads changes."""
    import overlay_module_gate as M
    import overlay_module_placements as P
    module_load, placement_load = M.load_modules, P.load
    M.load_modules = lambda root=M.ROOT: checkpoint('modules', lambda: module_load(root), bind=TABLE_INPUTS) if Path(root) == gate.ROOT else module_load(root)
    P.load = lambda root, modules=None: checkpoint('placements', lambda: placement_load(root, modules), bind=TABLE_INPUTS) if Path(root) == gate.ROOT else placement_load(root, modules)
    try:
        with linklist_snapshot(gate), announcing(gate):
            yield
    finally:
        M.load_modules, P.load = module_load, placement_load


def generate(full=False, snapshot=None):
    with unread_inputs_enforced():
        _generate_cached(full, snapshot)


def _generate_cached(full=False, snapshot=None):
    global GENERATION_WRITES, RECIPE_CACHE
    # Lazy producer imports must not create bytecode directories inside the
    # observed read set. Source/configuration bytes remain the authority.
    sys.dont_write_bytecode = True
    if snapshot is None:
        snapshot = content_cache.Snapshot(ROOT)
    marker = STATE/'configure.json'
    previous = content_cache.load(marker)
    before_inventory = set()
    names = configure_inputs(previous.get('inputs', ()), before_inventory)
    # The CLI verifies/synchronizes views before generation. Bind the actual
    # executed copies before any producer can import them, including a cold run.
    if (ROOT/'tools/build/mkbuild.py').is_file():
        names.update(compile_tools.inputs(ROOT))
    names.add('build_slus/build.ninja')
    before = snapshot.hashes(names)
    input_links = configure_links()
    observed_now = RecipeCache.hashes_at(ROOT, previous.get('observed', {}))
    # The derived per-entry view links (build_*/layout_flat/<container>/<entry>, build_slus/src/<entry>) are bound by
    # the records that resolve a read through them (recipe_cache.is_view_link), not by the guard context.
    context = dict(schema=1, root=str(ROOT), environment=configure_environment(), links=guard_links(input_links))
    try:
        current_names = name_inputs.table(ROOT/'config/names.tsv')
        for n in previous.get('name_inputs', ()):
            name_inputs.verify(ROOT/n, current_names, ROOT)
        runtime_valid = True
    except (FileNotFoundError, ValueError, KeyError, TypeError):
        runtime_valid = False
    compatible = (previous.get('root') == str(ROOT) and previous.get('environment') == context['environment']
                  and guard_links(previous.get('links', {})) == context['links'])
    outputs_valid = (compatible and previous.get('outputs')
                     and all(v is not None for v in previous['outputs'].values())
                     and snapshot.hashes(previous['outputs']) == previous['outputs'])
    if (not full and outputs_valid and runtime_valid and previous.get('inputs') == before
            and previous.get('links') == input_links and observed_now == previous.get('observed', {})):
        print('Make projection unchanged (inputs and generated bytes verified)', flush=True)
        return
    load_gate(ROOT)
    import overlay_module_gate as M
    cache_path = STATE/'configure-cache.json.gz'
    saved = load_recipe_cache(cache_path) if not full and outputs_valid and rel(cache_path) in previous['outputs'] else {}
    RECIPE_CACHE = RecipeCache(ROOT, before, context, saved,
                               closure_entry=inspect.getsource(include_closure))
    RECIPE_CACHE.digests.update(observed_now)
    cache = RECIPE_CACHE
    GENERATION_WRITES = set()
    try:
        with M.closure_snapshot():
            _generate()
        outputs = GENERATION_WRITES
        outputs.add(rel(cache_path))
        print(f'Configure checkpoints: {RECIPE_CACHE.hits} reused, {RECIPE_CACHE.misses} regenerated', flush=True)
        if previous and RECIPE_CACHE.guard_reason:
            # One line naming why records regenerate, so a cold configure is attributable (include closures keep
            # their own narrower guard: recipe_cache.CLOSURE_AUTHORITIES).
            print('Configure guard changed since the last configure: ' + '; '.join(
                guard_changes(previous, before, context) or [RECIPE_CACHE.guard_reason]), flush=True)
    finally:
        GENERATION_WRITES = None
        RECIPE_CACHE = None
    after_links = configure_links()
    changed = ([n for n, v in snapshot.hashes(names).items() if before.get(n) != v]
               + sorted(n for n in set(input_links) | set(after_links) if input_links.get(n) != after_links.get(n))
               + cache.extra_changed())
    if changed:
        raise ValueError('configure inputs changed during generation: ' + ', '.join(changed[:5])
                         + (f' and {len(changed) - 5} more' if len(changed) > 5 else ''))
    index = read(STATE/'index.json')
    # Projected sources are replayed with write(), even on
    # checkpoint hits. They are already in outputs; do not parse 8,859 recipes.
    after_inventory = set()
    names = configure_inputs(index['inputs'], after_inventory) | {'build_slus/build.ninja'}
    if before_inventory != after_inventory:
        raise ValueError('configure input inventory changed during generation')
    final_inputs = {n: before[n] for n in names if n in before}
    final_inputs.update(snapshot.hashes(names - set(before)))
    # A cold tree discovers compiler/recipe inputs while enumerating. Bind the
    # completed inventory now so its first later source edit can reuse it.
    cache.guard = cache.guard_for(final_inputs, context)
    cache.closure_guard = cache.closure_guard_for(final_inputs, context, cache.closure_entry)
    write(cache_path, cache.blob())
    content_cache.save(marker, dict(root=str(ROOT), environment=configure_environment(), links=after_links,
                                   inputs=final_inputs, outputs=snapshot.hashes(outputs), name_inputs=index.get('name_inputs', []),
                                   observed={n:cache.digests[n] for n in cache.used if n not in final_inputs and n not in outputs}))


def _generate():
    print('Reading link graph and live registry', flush=True)
    def graph_model():
        g = Graph(ROOT / 'config/link_graph')
        return dict(manifest=g.manifest, files=g.files, tus=g.tus, entries=g.entries,
                    docs=g.documents(validate=True))
    from types import SimpleNamespace
    # This checkpoint and the attestation bind the link graph's bytes (recipe_cache.RECORD_LISTS). Every other reader gets
    # the model from here and has what it uses of it in its key: the documents, the container sizes, the TU sources.
    model = checkpoint('graph', graph_model, copy_value=False, bind=GRAPH_INPUTS)
    graph = SimpleNamespace(**{k:v for k,v in model.items() if k != 'docs'})
    registry = {r['id']: r for r in map(json.loads, (ROOT/'ledger/rows.jsonl').read_text().splitlines())}
    # Source bytes do not choose a graph recipe/placement. Reuse the validated
    # structure, then refresh EVERY live source/input digest from this snapshot.
    # It resolves every row TU's source through the row layout, which the guard leaves to the records that read it.
    attestation = checkpoint('attestation-model', lambda: attest_graph(graph, registry),
                             lambda value: [ROOT/'ledger/layout.jsonl', ROOT/'config/overlays/modules.json'], bind=GRAPH_INPUTS)
    if RECIPE_CACHE is not None:
        attestation['inputs'] = {n: RECIPE_CACHE.digest(n) for n in graph.manifest.get('inputs', {})}
        for tu in attestation['tus'].values():
            tu['source_sha256'] = RECIPE_CACHE.digest(tu['source'])
    put(STATE/'graph_attestation.json', attestation)
    docs = model['docs']
    gate = load_gate(ROOT)
    import linklist
    import overlay_module_gate as M
    import overlay_module_placements as P
    recipes, row_plans, images = {}, {}, {}
    capture = {}
    replayed = {}
    def replay(name, text):
        if name in replayed:
            if replayed[name] != text:
                raise ValueError('conflicting configure artifact: '+name)
            return
        write(ROOT/name, text)
        replayed[name] = text
    registered_extents = {(r['container'], r.get('foff'), r['size']): r for r in registry.values()}
    phase_cache = {}
    sdk = genuine_status()
    print('Assembler: ' + sdk['description'], flush=True)
    STATE.mkdir(parents=True, exist_ok=True)

    def record(argv, **kwargs):
        source = Path(argv[1]).resolve()
        if not source.is_relative_to(ROOT):
            raise ValueError('source escapes root')
        if kwargs.get('env'):
            raise ValueError('unhandled compiler environment: ' + ', '.join(sorted(kwargs['env'])))
        spec = dict(source=rel(source), wrapper=rel(argv[0]), args=list(map(str, argv[3:])))
        if source.parent.name.endswith('.member') and source.is_relative_to(STATE):
            # T1 member projection: the gate wrote this unit from its home's span in the owner TU.
            # Bind the owner TU and inline ledger, and re-project at compile time (compile_one).
            sys.path.insert(0, str(ROOT/'tools'))
            from gate.source_layout import row_relative
            home = capture.get('home') or family + '/' + source.stem
            spec['projection'] = dict(home=home, owner=str(row_relative(registry[home], ROOT)))
        key = sha(json.dumps(spec, sort_keys=True).encode())[:24]
        spec['output'] = 'build/obj/' + key + '.o'
        spec['declaration_context_sha256'] = sha(source.read_bytes())
        recipes.setdefault(key, spec)
        capture['key'] = key
        return subprocess.CompletedProcess(argv, 0)

    def rebound(root, entry, obj, log=None):
        capture['rebind'] = entry
        return {}

    print('Validating immutable home/module recipe tables', flush=True)
    with immutable_selection(gate), cached_selection(gate):
        print('Selecting registered source rows', flush=True)
        modules = {m['key']: m for m in M.load_modules(gate.ROOT)}
        placements = P.load(gate.ROOT, list(modules.values()))
        module_rows = {(m['container'], a['foff'], a['size']) for m in modules.values() for a in M.all_members(m)}
        module_rows.update((p['container'], a['foff'], a['size']) for p in placements for a in p['projected'])
        matches = {}
        for family, filename in CONTAINERS.items():
            sb = dict(matched_sources=[dict(name=family, results=f'overlays/{family}/overlay_first_pass_results.json',
                       source_dir=f'overlays/{family}/first_pass_matched', skip_rerun=True)])
            def select():
                import dataclasses
                table, _ = gate.load_matches(sb, 0, graph.files[family]['size'], family=family)
                return [dict(dataclasses.asdict(m), source=str(m.source)) for m in table.values()]
            # The selector tests each matched source with exists() (unobserved) through the flat view: bind the
            # flat directory's listing, which the guard context no longer binds (recipe_cache.is_view_link).
            flat = RECIPE_CACHE.name(os.path.realpath(gate.ROOT/sb['matched_sources'][0]['source_dir'])) if RECIPE_CACHE is not None else None
            values = checkpoint('matches:'+family+':'+digest_of(graph.files[family]), select, copy_value=False, bind=[flat] if flat else ())
            matches[family] = {(v['start'], v['size']): gate.MatchEntry(**dict(v, source=Path(v['source']))) for v in values}
            check_constant_claims(family, [(off, size, family + '/' + m.source.stem) for (off, size), m in matches[family].items()
                                           if (family, off, size) not in module_rows], constant_claims(family, modules.values(), placements))
        old_run, old_rebind, old_copy = gate.run, linklist.rebind_object, linklist.copy_link_object
        old_placement = linklist.placement
        gate.run, linklist.rebind_object = record, rebound
        linklist.copy_link_object = lambda *a, **k: {}  # applied at the image link (_image_one), not per recipe
        try:
            # One enumeration per physical row, independent of the number of views.
            for family, table in matches.items():
                print('Enumerating', family, len(table), 'rows', flush=True)
                for (off, size), match in table.items():
                    if (family, off, size) in module_rows:
                        continue
                    place = old_placement(gate.ROOT, family, off, row=family+'/'+match.source.stem) if match.source_kind == 'c' else None
                    def enumerate_row():
                        nonlocal capture
                        capture = {}
                        # The row's own link-list entry is in the checkpoint's key; any other look-up binds the lists.
                        linklist.placement = lambda root, container, foff, row=None: (
                            place if match.source_kind == 'c' and (linklist.family(container), foff) == (family, off)
                            else old_placement(root, container, foff, row))
                        if place and place['row'] != place['home']:
                            capture['home'] = place['home']
                        segment = gate.Segment(0, match.source_kind, off, off+size,
                            match.link_vram or off, '.text.*', name=match.func, match=match)
                        if match.source_kind == 'c':
                            gate.compile_c_segments([segment], STATE / 'enumerate', overlay=family)
                        else:
                            gate.compile_asm_segments([segment], STATE / 'enumerate')
                        key = capture['key']
                        spec = recipes[key]
                        artifacts = {}
                        if spec.get('projection'):
                            artifacts[spec['source']] = (ROOT/spec['source']).read_text()
                        plan = dict(recipe=key, rebind=capture.get('rebind'), func=match.func,
                                    source_stem=match.source.stem, recipe_vma=match.link_vram, kind=match.source_kind)
                        return dict(key=key, spec=spec, plan=plan, artifacts=artifacts)
                    cached = checkpoint(f'row:{family}:{off}:{size}:' + digest_of(vars(match), place), enumerate_row, copy_value=False)
                    recipes.setdefault(cached['key'], dict(cached['spec']))
                    for name, text in cached['artifacts'].items():
                        replay(name, text)
                    row_plans[(family, off, size)] = cached['plan']
        finally:
            gate.run, linklist.rebind_object, linklist.copy_link_object = old_run, old_rebind, old_copy
            linklist.placement = old_placement
        module_jobs = {}
        def enumerate_module(key, m):
            nonlocal capture
            capture = {}
            source = gate.ROOT / m['source']
            text = source.read_text() + '\n' + '\n'.join((gate.ROOT / a['source']).read_text() for a in m['members'])
            flags = M.module_cflags(m)
            if M.Z.enabled(m):
                # Root-relative (compiles run with cwd = ROOT): recipe keys, seeded objects and the shared object
                # cache stay valid across scratch roots; genuine-ASPSX modules build through M.build anyway.
                flags += ['-I' + rel((gate.ROOT/a['source']).parent.resolve()) for a in m['members']]
            record([gate.ROOT/'tools/cc.sh', source, 'unused', M.module_compiler(m), ' '.join(flags), ''])
            job = capture['key']
            recipes[job]['module'] = m
            recipes[job]['assembler'] = sdk['mode']
            recipes[job]['declaration_context_sha256'] = sha(text.encode())
            return dict(key=job, spec=recipes[job], artifacts={})
        for key, m in modules.items():
            cached = checkpoint('module:'+key+':'+digest_of(m), lambda: enumerate_module(key, m), copy_value=False, bind=NAME_TABLE)
            recipes[cached['key']] = dict(cached['spec'])
            for name, text in cached['artifacts'].items():
                replay(name, text)
            module_jobs[key] = cached['key']
        def compose_images():
            images = {}
            for image in selected_images(docs) + ['main/main_bin', 'ovmovie/ovmovie_bin']:
                family = image.split('/')[0]
                doc = docs.get(image, dict(foff=0, size=graph.files[family]['size'], vma=None, entries=[]))
                start, size = number(doc['foff']), number(doc['size'])
                end = start + size
                units, consumed = [], set()
                # Native complete TUs supersede their row members, including separated allocations.
                candidates = [(m, M.all_members(m), module_allocations(m, M), m['imports'])
                              for m in modules.values() if m['container'] == family]
                candidates += [(modules[p['module']], p['projected'],
                    p.get('allocations') or [dict(a, foff=a['foff'] + p['projected'][0]['foff'] - M.module_first(modules[p['module']])['foff'],
                        vma=a['vma'] + p['projected'][0]['vma'] - M.module_first(modules[p['module']])['vma'])
                        for a in module_allocations(modules[p['module']], M)], p['imports'])
                    for p in placements if p['container'] == family]
                for m, members, allocations, imports in candidates:
                    if not all(start <= a['foff'] and a['foff'] + a['size'] <= end for a in allocations):
                        continue
                    consumed.update((a['foff'], a['size']) for a in members)
                    units.append(dict(recipe=module_jobs[m['key']], allocations=allocations,
                                      imports={a['symbol']: a['vma'] for a in imports}, module=m['key']))
                # Follow the production MATCH selector inside each graph load extent.
                for (off, nbytes), match in matches[family].items():
                    if not (start <= off and off+nbytes <= end) or (off, nbytes) in consumed:
                        continue
                    plan = row_plans.get((family, off, nbytes))
                    if plan is None:
                        raise ValueError('partial native TU in image: ' + image)
                    vma = plan['recipe_vma']
                    if vma is None:
                        # MAIN has several file-to-RAM phases: use its registered window.
                        registered = registered_extents.get((family, off, nbytes), {})
                        phase = registered.get('gate_config')
                        if not phase and family in {'main', 'ovmovie'}:
                            phase = 'config/overlays/' + ('main_boot' if family == 'main' else 'ovmovie') + '.overlay.yaml'
                        if doc['vma'] is not None:
                            vma = number(doc['vma']) + off - start
                        elif phase:
                            if phase not in phase_cache:
                                phase_cache[phase] = gate.load_yaml(ROOT/phase)['standalone_build']['window']
                            w = phase_cache[phase]
                            vma = number(w['vram_start']) + off - number(w['file_start'])
                        elif doc['vma'] is not None:
                            vma = number(doc['vma']) + off - start
                        else:
                            raise ValueError('source row has no registered load phase')
                    units.append(dict(plan, off=off, size=nbytes, vma=vma))
                tag = image.replace('/', '_')
                spec = dict(image=image, tag=tag, container='work/disc/containers/' + CONTAINERS[family],
                            start=start, size=size, vma=None if doc['vma'] is None else number(doc['vma']),
                            units=units, output='build/' + tag + '.bin', document=doc)
                images[tag] = spec
            outside = extend_checks(images, recipes, row_plans, registry, modules, module_jobs, docs, gate)
            placement_checks = extend_placement_checks(images, recipes, row_plans, registry, modules, module_jobs, placements, gate)
            return dict(images=list(images.items()), outside=outside, placement_checks=placement_checks)
        # The image documents name each TU's source, which the guard's link-graph structure leaves out: key on them.
        tu_sources = sorted((k, t['source']) for k, t in graph.tus.items())
        layout_key = sha(json.dumps([[list(k),v] for k,v in row_plans.items()] + [module_jobs, tu_sources, list(modules.values()), placements, docs, graph.files], sort_keys=True).encode())
        layout = checkpoint('images:'+layout_key, compose_images, copy_value=False)
        images, outside, placement_checks = dict(layout['images']), layout['outside'], layout['placement_checks']
    put(STATE/'outside_recipes.json', outside)
    put(STATE/'placement_checks.json', placement_checks)
    put(STATE/'row_plans.json', [dict(container=f, off=o, size=n, **v) for (f,o,n),v in row_plans.items()])
    # Keep the full header/pipeline stamps as independently checked witnesses;
    # schedule objects from their actual include closure and compiler tools.
    headers = sorted(rel(p) for p in (ROOT/'include').rglob('*') if p.is_file())
    headers += sorted(rel(p) for directory in (ROOT/'src').iterdir() if directory.is_dir() for p in directory.rglob('*.h') if p.is_file())
    pipeline = sorted(rel(p) for d in ('tools/build', 'tools/gate', 'tools/link')
                      for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in ('.py', '.sh'))
    pipeline += ['config/names.tsv']
    pipeline += sorted(rel(p) for p in (ROOT/'tools/fidelity').glob('*.py'))
    pipeline += ['tools/overlay_module_evidence.py']
    pipeline += sorted(rel(p) for p in (ROOT/'tools/maspsx').rglob('*.py') if p.is_file())
    compiletools = compile_tools.inputs(ROOT)
    linktools = [n for n in pipeline if n != 'config/names.tsv'
                 and (not n.startswith('tools/build/') or n in ('tools/build/mkbuild.py', 'tools/build/slus_rodata_trim.py'))]
    out = ['# Generated by tools/build/mkbuild.py; private, no authority switch.\n']
    # Link inputs read by image_one (symbol catalogs, rowbase/rodata-owner/link-list/graph tables).
    linkinputs = sorted(rel(p) for d in ('config/overlays', 'config/link', 'config/link_graph')
                        for p in (ROOT/d).rglob('*') if p.is_file())
    linkinputs += sorted(rel(p) for p in (ROOT/'config').glob('*.txt'))
    stamp_inputs = [('headers', headers), ('pipeline', pipeline), ('linkinputs', linkinputs),
                    ('compiletools', compiletools), ('linktools', linktools)]
    for kind, names in stamp_inputs:
        put(STATE/(kind+'.list'), names)
        out.append(rule(['build/.state/'+kind+'.ok'], names + ['build/.state/'+kind+'.list'],
                        'python3 tools/build/mkbuild.py stamp '+kind))
    sr, slus_cc = slus_rules(headers)
    out += sr
    def emit_recipe(key, spec, path):
        # A projected unit is rewritten by every configure; its real inputs are the owner TU and the
        # inline ledger (added below), and compile_one re-derives it, so it is not a make prerequisite.
        unit = [] if spec.get('projection') else [spec['source']]
        unit_exclude = {spec['source']} if spec.get('projection') else set()
        deps = [rel(path), *unit, 'build/.state/compiletools.ok']
        if 'module' in spec:
            deps += [a['source'] for a in spec['module']['members']] + spec['module']['headers'] + spec['module']['review_inputs']
            deps += [a['declaration'] for a in spec['module']['imports'] if 'declaration' in a]
            if M.N.text_imports(spec['module']):
                deps.append('work/disc/containers/' + CONTAINERS[spec['module']['container']])
            if spec['assembler'] == 'genuine_aspsx_verified':
                deps += ['toolchain/genuine/bin/wibo', 'toolchain/genuine/psyq/psyq4.4/ASPSX.EXE']
        if spec.get('projection'):
            deps += [spec['projection']['owner'], spec['projection_input']]
        if spec.get('name_input'):
            deps.append(spec['name_input'])
        starts = [spec['source']] + ([a['source'] for a in spec['module']['members']] if 'module' in spec else [])
        found, probes = include_closure_probed(M, ROOT, starts)
        deps += [n for n in found if (ROOT/n).is_file() and n not in unit_exclude]
        if spec['args']:
            deps += ['toolchain/compilers/gcc-' + spec['args'][0] + '/' + tool for tool in ('gcc','cc1','cpp')]
        spec['dependencies'] = sorted(set(deps))
        put(path, spec)
        return dict(dependencies=spec['dependencies'], probes=probes,
                    rule=rule([spec['output']], deps, f'python3 tools/build/mkbuild.py compile {rel(path)}'))
    names = name_inputs.table(ROOT/'config/names.tsv')
    inline_records = None
    for key, spec in recipes.items():
        if spec['wrapper'].endswith('cc.sh'):
            spec['name_input'] = name_dependency(spec['output'], names)
        if spec.get('projection'):
            if inline_records is None:
                inline_records = {}
                for row in read_json_lines(ROOT/'ledger/layout_inline.jsonl'):
                    inline_records.setdefault(row['member_id'], []).append(row)
            spec['projection_input'] = projection_dependency(spec['projection']['home'], key, inline_records)
        path = STATE/'recipes'/(key+'.json')
        emitted = checkpoint('emit-recipe:'+key+':'+digest_of(spec),
                             lambda: emit_recipe(key, spec, path),
                             lambda value: [ROOT/n for n in value['dependencies'] + value['probes']
                                            if n != rel(path) and not n.startswith('build/.state/')],
                             copy_value=False)
        spec['dependencies'] = emitted['dependencies']
        GENERATION_WRITES.add(rel(path))
        out.append(emitted['rule'])
    def emit_image(tag, spec, path):
        put(path, spec)
        deps = [rel(path), spec['container'], spec['name_input'], 'build/.state/linktools.ok', 'build/.state/linkinputs.ok'] + [recipes[u['recipe']]['output'] for u in spec['units']]
        return rule([spec['output']], deps, f'python3 tools/build/mkbuild.py image {rel(path)}')
    for tag, spec in images.items():
        spec['name_input'] = name_dependency(spec['output'], names)
        path = STATE/'images'/(tag+'.json')
        fragment = checkpoint('emit-image:'+tag+':'+digest_of(spec), lambda: emit_image(tag, spec, path), lambda value: [], copy_value=False)
        GENERATION_WRITES.add(rel(path))
        out.append(fragment)
    outputs = ['build/slus_slus_bin.bin'] + [s['output'] for s in images.values()]
    out += ['.PHONY: images\nimages: ' + ' '.join(outputs + [r['output'] for r in recipes.values()] +
            ['build/.state/'+kind+'.ok' for kind, _ in stamp_inputs]) + '\n']
    index = dict(schema='azure-clean.make-build.v1', files=graph.files,
                 images=[dict(image='slus/slus_bin', output=outputs[0], file='slus', start=0, size=graph.files['slus']['size'])] +
                        [dict(image=s['image'], output=s['output'], file=s['image'].split('/')[0], start=s['start'], size=s['size']) for s in images.values()],
                 overlay_recipes=len(recipes), slus_c_recipes=slus_cc, ordinary_rows=len(row_plans),
                 native_modules=len(module_jobs), graph_attestation_sha256=sha(json.dumps(attestation, sort_keys=True).encode()), assembler=sdk, check_images=len(outside), placement_check_images=len(placement_checks), physical_overlay_sources=len({r['source'] for r in recipes.values()}))
    index['stamp_kinds'] = [kind for kind, _ in stamp_inputs]
    slus_recipes = [n for n in GENERATION_WRITES if n.startswith('build/.state/slus-recipes/')]
    index['slus_recipes'] = sorted(slus_recipes)
    index['name_inputs'] = sorted({s['name_input'] for s in images.values()} |
        {s['name_input'] for s in recipes.values() if s.get('name_input')} |
        {read(ROOT/n)['name_input'] for n in slus_recipes if read(ROOT/n).get('name_input')})
    # Publish the completed index once. An intermediate index would rewrite
    # identical final bytes on every full enumeration.
    source_deps = []
    metadata = sorted(rel(p) for d in ('config/link_graph', 'config/link', 'config/overlays')
                      for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in ('.json', '.jsonl', '.yaml', '.txt'))
    metadata += sorted(rel(p) for p in (ROOT/'config').glob('*.txt'))
    metadata += sorted({p for m in modules.values() for p in m['review_inputs']})
    metadata += ['ledger/modules.jsonl']
    metadata += ['config/frozen_raw.jsonl', 'ledger/rows.jsonl', 'ledger/layout.jsonl', 'ledger/layout_inline.jsonl', 'config/names.tsv']
    metadata += sorted(rel(p) for p in (ROOT/'ledger/splits').glob('*.jsonl'))
    # Bind the remake inputs into the file's bytes. A real metadata change then
    # acknowledges itself without an unconditional mtime-only touch.
    remake_inputs = sorted(set(source_deps + metadata + pipeline))
    out += ['# Remake inputs SHA-256: ' + sha(json.dumps(hash_inputs(remake_inputs), sort_keys=True).encode()) + '\n']
    out += ['build/build.mk: ' + ' '.join(remake_inputs) + '\n']
    from tools.gate.source_layout import slus_source
    slus_sources = [rel(slus_source(source, ROOT)) for m in read(ROOT/'config/slus_modules.json')['modules']
                    for source in [m['source']]+[a['source'] for a in m['members']]]
    index['inputs'] = sorted(set(slus_sources + metadata + pipeline + headers + ['config/slus_modules.json', 'config/slus_partitions.json', 'ledger/tu_layout.jsonl', 'ledger/layout_inline.jsonl', 'ledger/splits/slus.build.ninja'] + [r['source'] for r in recipes.values()] + [d for r in recipes.values() for d in r['dependencies'] if d.startswith('src/')] + [t['source'] for t in attestation['tus'].values()] + [a['source'] for m in modules.values() for a in M.all_members(m)]))
    index['inputs'] = sorted(set(index['inputs']) | set(graph.manifest.get('inputs', {})) |
                             {d for r in recipes.values() for d in r['dependencies'] if d.startswith('toolchain/')} |
                             {d for n in slus_recipes for d in read(ROOT/n)['dependencies'] if d.startswith('toolchain/')} |
                             set(index['name_inputs']) | set(compiletools))
    put(STATE/'index.json', index)
    write(ROOT/'build/build.mk', ''.join(out))
    print(f'Generated {len(outputs)} images, {len(recipes)} overlay recipes, {slus_cc} SLUS C recipes', flush=True)


def compiler_imports():
    if COMPILE_IMPORTS is None:
        return []  # Library callers/tests do not run a compile subcommand.
    candidates = set(COMPILE_IMPORTS)
    candidates.update(getattr(m, '__file__', '') or '' for m in list(sys.modules.values()))
    expected = {str((ROOT/n).resolve()): n for n in read(STATE/'compiletools.list')}
    actual = set()
    for filename in candidates:
        if not filename or not filename.endswith('.py'):
            continue
        path = Path(filename).resolve()
        if path.is_relative_to(ROOT/'build_ovl/tools'):
            if str(path) not in expected:
                raise ValueError('compile import missing from compiletools: ' + rel(path))
            suffix = path.relative_to(ROOT/'build_ovl/tools')
            options = [ROOT/'tools/gate'/suffix, ROOT/'tools'/suffix]
            path = next((p.resolve() for p in options if p.is_file()), path)
        if path.is_relative_to(ROOT/'tools'):
            if str(path) not in expected:
                raise ValueError('compile import missing from compiletools: ' + rel(path))
            actual.add(expected[str(path)])
    return sorted(actual)


def project_compile_source(spec):
    if spec.get('projection'):
        # Re-derive the projected unit from the current owner TU (fails closed on a stale inline ledger).
        sys.path.insert(0, str(ROOT/'tools'))
        from gate.source_layout import member_projection
        unit = member_projection(spec['projection']['home'], ROOT)
        if unit is None:
            raise ValueError('member projection vanished; run make configure: ' + spec['projection']['home'])
        write(ROOT/spec['source'], unit)


def compile_one(path):
    project_compile_source(read(path))
    object_cache.compile_recipe(ROOT, path, lambda: compile_uncached(path))


def compile_uncached(path):
    spec = read(path)
    target = ROOT/spec['output']
    target.parent.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, TMPDIR=str(STATE/'tmp'))
    (STATE/'tmp').mkdir(exist_ok=True)
    for key in ('AZURE_MASPSX', 'AZURE_MASPSX_COMPANION', 'CCPROC_CONFIG_ROOT', 'CCPROC_NAMES_MERGE'):
        env.pop(key, None)
    temporary = target.with_suffix('.tmp.o')
    if spec.get('name_input'):
        with name_trace(ROOT/spec['name_input'], merge='module' in spec) as trace:
            env['CCPROC_NAMES_TRACE'] = trace
            env['CCPROC_NAMES_MERGE'] = os.environ['CCPROC_NAMES_MERGE']
            if spec.get('assembler') == 'genuine_aspsx_verified':
                build_native(spec, temporary)
            else:
                run([ROOT/spec['wrapper'], ROOT/spec['source'], temporary, *spec['args']], env=env)
    else:
        run([ROOT/spec['wrapper'], ROOT/spec['source'], temporary, *spec['args']], env=env)
    if 'module' in spec and spec.get('assembler') != 'genuine_aspsx_verified':
        gate = load_gate(ROOT)
        import overlay_module_gate as M
        m = spec['module']
        if M.Z.enabled(m):
            cooked, _ = M.Z.prepare(m, temporary.read_bytes(), ROOT)
        else:
            cooked, _ = M.N.prepare_object(m, temporary.read_bytes(), ROOT/'tools/build/slus_rodata_trim.py')
        temporary.write_bytes(cooked)
        expected = M.Z.expected_payload(m) if M.Z.enabled(m) else M.payload_spec(m)
        actual = [(s['name'], s['size']) for s in M.sections(temporary) if s['flags'] & 2 and s['size'] and s['name'] not in M.META]
        if actual != expected:
            raise ValueError('native payload differs: ' + m['key'])
    if spec.get('name_input') and 'module' in spec:
        witness_path = ROOT/spec['name_input']
        value = name_inputs.read(witness_path)
        value['reverse'] = name_inputs.project_reverse(name_inputs.reverse_symbols(spec['module']), ROOT)
        name_inputs.write(witness_path, value)
    # The successful compile publishes its witness after the assembler exits.
    # Its product must acknowledge that dependency's publication time.
    temporary.touch()
    temporary.replace(target)
    deps = [p for p in spec.get('dependencies', []) if p != rel(path)]
    put(target.with_suffix('.proof.json'), dict(object_sha256=sha(target.read_bytes()),
        recipe_sha256=sha(Path(path).read_bytes()), inputs=hash_inputs(deps),
        assembler=spec.get('assembler', 'maspsx' if spec['wrapper'].endswith('cc.sh') else 'gnu_as'),
        compiler_imports=compiler_imports()))
    print('CC' if spec['wrapper'].endswith('cc.sh') else 'AS', spec['output'], spec['source'], flush=True)


def owner_switch_tables(family):
    """Registered compiler switch tables whose data rows are retired: container foff -> record."""
    path = ROOT/'config/overlays'/(family+'.switch_tables.jsonl')
    records = {}
    if path.exists():
        for line in path.read_text().splitlines():
            if line.strip():
                record = json.loads(line)
                record = dict(record, foff=number(record['foff']), vma=number(record['vma']))
                if record.get('schema') != 'azure-clean.switch-table.v1' or record['foff'] in records:
                    raise ValueError('bad switch table record: ' + line[:120])
                records[record['foff']] = record
    return records


def check_constant_claims(family, rows, claims):
    """Refuse bytes that a registered source row has and that a routine's own constants supply as well.

    The compiler emits a routine's switch tables and the initialisers of its locals with the routine. A registered table or a
    module allocation places them; the data row that held the same bytes before has to be retired in the same change. An image
    refuses the double claim only when both land in it, and a row with a check image of its own never meets the other claim.
    `rows` and `claims` are (foff, size, name)."""
    found, held = [], []
    for start, size, name, claim in sorted([(*r, False) for r in rows] + [(*c, True) for c in claims]):
        held = [h for h in held if h[1] > start]
        found += ['0x%X: %s and %s' % (start, h[2], name) for h in held if claim or h[3]]
        held.append((start, start + size, name, claim))
    if found:
        raise ValueError('bytes claimed twice in %s, retire the data row: %s' % (family, '; '.join(found[:20])))


def constant_claims(family, modules, placements):
    """(foff, size, name) of the bytes that routines of `family` bring along: module storage and registered switch tables."""
    storage = [(a['foff'], a['size'], 'the constants of module ' + m['key']) for m in [*modules, *placements] if m['container'] == family
               for a in m.get('allocations', ()) if not a['section'].startswith('.text')]
    return storage + [(r['foff'], r['size'], 'the switch table of ' + r['owner']) for r in owner_switch_tables(family).values()]


def check_linker_words(root, family, start, size, compiled, padding, retail=None):
    """Refuse compiled bytes over a decision-68c linker-owned word unless a switch table claims it.

    The link-list word views (config/link, docs/LINK_LISTS.md) stay as accounting records. A registered
    switch-table record whose owner's .rodata is loaded in this image may cover the alignment words its
    `padding_words` names: the owner emits them between its tables. `padding` maps each such word image to
    the (foff, size) of the record's loaded allocation. Any other overlap is a double claim, and a listed
    word that is not a live word inside its record's span is a stale record."""
    import linklist
    seen = set()
    for image in linklist.load(root)[0].values():
        if image['container'] != linklist.family(family):
            continue
        for entry in image['entries']:
            if entry.get('kind') not in ('data', 'padding') or not entry.get('extractor'):
                continue
            a, b = entry['foff'], entry['foff'] + entry['size']
            if b <= start or a >= start + size:
                continue
            if entry.get('type') == linklist.RETAIL_TEXT:
                hash_end = a + entry.get('hash_size', entry['size'])
                if (retail is None or hash_end > len(retail)
                        or sha(retail[a:hash_end]) != entry['sha256']):
                    raise ValueError('imported retail text SHA-256 differs at 0x%X' % a)
            over = [c for c in compiled if c['foff'] < b and a < c['foff'] + c['size']]
            if not over:
                continue
            span = padding.get(image['image'])
            if (span is None or len(over) != 1 or (over[0]['foff'], over[0]['size']) != span
                    or not span[0] <= a < b <= span[0] + span[1]):
                raise ValueError('compiled bytes cover linker-owned word %s at 0x%X, not listed in a loaded '
                                 'switch table record' % (image['image'], a))
            seen.add(image['image'])
    stale = sorted(set(padding) - seen)
    if stale:
        raise ValueError('switch table padding word is not a live linker-owned word inside its record: ' + stale[0])


def cover_image(start, size, compiled):
    """Partition an image into source allocations and explicit retail gaps."""
    cursor, chunks = start, []
    for allocation in sorted(compiled, key=lambda a: a['foff']):
        a = dict(allocation)
        if a['size'] <= 0 or a['foff'] < cursor or a['foff']+a['size'] > start+size:
            raise ValueError('overlapping/out-of-image source allocation')
        if cursor < a['foff']:
            chunks.append(dict(foff=cursor, size=a['foff']-cursor, origin='retail_import'))
        chunks.append(a)
        cursor = a['foff'] + a['size']
    if cursor < start+size:
        chunks.append(dict(foff=cursor, size=start+size-cursor, origin='retail_import'))
    return chunks


@contextmanager
def frozen_lists(gate):
    import linklist
    original = linklist.load
    tables = original(gate.ROOT)
    linklist.load = lambda root: tables if Path(root).absolute() == gate.ROOT else original(root)
    try:
        yield
    finally:
        linklist.load = original


def projection_dependency(home, key, records):
    selected = records.get(home, [])
    if len(selected) != 1:
        raise ValueError('projection has no unique inline provenance')
    path = STATE/'projections'/(key+'.json')
    put(path, selected)
    return rel(path)


def read_json_lines(path):
    return [json.loads(line) for line in Path(path).read_text().splitlines() if line.strip()]


def image_one(path):
    spec = read(path)
    gate = load_gate(ROOT)
    original = gate.renamed_symbols
    names = name_inputs.table(ROOT/'config/names.tsv')
    tokens = set()
    class Lookups(dict):
        def get(self, key, default=None):
            tokens.add(key)
            return super().get(key, default)
    lookups = Lookups(names)
    gate.renamed_symbols = lambda: lookups
    try:
        _image_one(path)
    finally:
        gate.renamed_symbols = original
    name_inputs.write(ROOT/spec['name_input'], dict(schema=2, tokens=sorted(tokens),
                                                   rows=name_inputs.project(tokens, names)))
    origin_path = STATE/'origins'/(spec['tag']+'.json')
    origin = read(origin_path)
    origin['name_input_sha256'] = sha((ROOT/spec['name_input']).read_bytes())
    put(origin_path, origin)
    (ROOT/spec['output']).touch()  # Acknowledge this link's name witness.


def copy_link_check_object(linklist, root, row, original, container, default_foff):
    """Bind a check image's copy links; the link lists are parsed only for a row with a copy record."""
    if row not in linklist.copy_links(root):
        return {}
    link_rows = linklist.load(root)[2]
    foff = link_rows[row]['foff'] if row in link_rows else default_foff
    return linklist.copy_link_object(root, row, original, container=container, foff=foff)


def _image_one(path):
    spec = read(path)
    gate = load_gate(ROOT)
    import linklist
    import match
    import linklist_data
    from tools.link.placement import prove_invariant_placement
    directory = STATE/'link'/spec['tag']
    directory.mkdir(parents=True, exist_ok=True)
    # Fault only the exact relocation/table slices; do not reread a whole
    # multi-megabyte container for each diagnostic layout.
    with (ROOT/spec['container']).open('rb') as disc_file:
        raw = mmap.mmap(disc_file.fileno(), 0, access=mmap.ACCESS_READ)
    compiled, symbols, noloads, objects = [], ['_gp = 0x80080994;'], [], []
    table_cover = []
    tables_checked = 0
    switch_tables = owner_switch_tables(spec['image'].split('/')[0])
    loaded_tables = set()
    catalogs = [gate.cfg_path('config/slus_006.14.symbols.txt'), gate.cfg_path('config/overlays/abs_syms.txt')]
    if spec['image'].startswith('dungeon/'):
        catalogs.append(gate.cfg_path('config/overlays/dungeon_engine.symbols.txt'))
    with frozen_lists(gate):
        for i, unit in enumerate(spec['units']):
            recipe = read(STATE/'recipes'/(unit['recipe']+'.json'))
            original = directory/(str(i)+'.original.o')
            shutil.copyfile(ROOT/recipe['output'], original)
            rebound_names = {}
            if unit.get('rebind'):
                entry = dict(unit['rebind'], bindings={number(k): number(v) for k,v in unit['rebind']['bindings'].items()})
                rebound_names = linklist.rebind_object(gate.ROOT, entry, original)
            elif not unit.get('module'):
                # Same-image copy links (docs/LINK_LISTS.md): a recorded home unit's call by the function's own
                # name binds to that function's copy placed in THIS image (rule checked against the record).
                # A check image (check_*) is no link-list view: the rule is then checked where the window gate
                # checks it (the load images containing the row, else the view that registers it).
                for row in unit.get('rows', []):
                    if spec['image'].split('/', 1)[1].startswith('check_'):
                        copy_link_check_object(linklist, gate.ROOT, row, original, spec['image'].split('/')[0], unit['off'])
                    else:
                        linklist.copy_link_object(gate.ROOT, row, original, spec['image'])
            metadata = object_metadata(original)
            if metadata is None:
                raise ValueError('unsupported object metadata')
            prefix = f'u{i}_'
            placed = directory/(str(i)+'.o')
            if unit.get('module'):
                defs = unit['imports']
                allocations = unit['allocations']
            else:
                off, size, vma = unit['off'], unit['size'], unit['vma']
                match_entry = gate.MatchEntry(off, size, unit['func'], '2.7.2', ROOT/recipe['source'], spec['image'], link_vram=unit.get('recipe_vma'), source_kind=unit['kind'])
                segment = gate.Segment(0, unit['kind'], off, off+size, vma, '.text.*', name=unit['func'], match=match_entry)
                # Local table discovery reads the rebound object's symbols.
                place_func = rebound_names.get(unit['func'], unit['func'])
                if place_func not in {s[0] for s in metadata['symbols']}:
                    place_func = rebound_names.get(unit['source_stem'], unit['source_stem'])
                if unit.get('rebind') and place_func not in {s[0] for s in metadata['symbols']}:
                    # A placement unit can carry its synthetic inventory id;
                    # the compiler object defines the actual rebound entry.
                    entry_func = f'func_{vma:08X}'
                    if entry_func in {name for name, section, _ in metadata['symbols']
                                      if section and section.startswith('.text')}:
                        place_func = entry_func
                owner = gate.rodata_owner(spec['image'].split('/')[0], off)
                mini = directory/(str(i)+'.ld')
                if owner:
                    gate.rodata_first_link(original, segment, owner, 0x80080994, catalogs, mini.with_suffix(''))
                    rules = mini.read_text()
                    ro = re.search(r'^\s*(\.(?:rodata|rdata)) 0x([0-9a-fA-F]+) :', rules, re.M)
                    tx = re.search(r'^\s*\.out_\w+ 0x([0-9a-fA-F]+)', rules, re.M)
                    rbase, tbase = int(ro[2],16), int(tx[1],16)
                    allocations = [dict(section=ro[1], foff=off, vma=rbase, size=tbase-rbase, link_alignment=1),
                                   dict(section='.text.*', foff=off+tbase-rbase, vma=tbase, size=size-(tbase-rbase), link_alignment=4)]
                else:
                    has_local_data = any(name in {'.rodata','.rdata','.sdata','.data'} and nbytes for name,nbytes in metadata['sections'])
                    placements = match._local_section_placements(str(original), place_func, vma, raw[off:off+size]) if unit['kind'] == 'c' and has_local_data else {}
                    gate.write_linker_script([segment], [original], 0x80080994, catalogs, mini,
                                              placements=placements, obj_paths={0: original})
                    rules = mini.read_text()
                    if placements:
                        # NOLOAD resolves addresses only; the image keeps retail bytes there.
                        # Compare the placed table CONTENTS with retail (gate local_table_mismatches).
                        errors = gate.local_table_mismatches(original, placements, segment, vma, ROOT/spec['container'],
                                                             0x80080994, catalogs, directory/('tbl_'+str(i)), unit['func'])
                        if errors:
                            raise ValueError('compiler-local table differs from retail in ' + spec['image'] + ': ' + errors[0])
                        tables_checked += len(placements)
                    owned = []
                    for section, address in placements.items():
                        record = switch_tables.get(off + address - vma)
                        if record is not None and spec['start'] <= record['foff'] and record['foff'] + record['size'] <= spec['start'] + spec['size']:
                            # The switch table's registered data rows are retired (docs/LINK_LISTS.md): the owner's
                            # own .rodata supplies those bytes, linked where retail has it and cut to its extent.
                            if (record['owner'] not in unit.get('rows', []) or record['section'] != section
                                    or record['vma'] != address):
                                raise ValueError('switch table differs from its registered owner: ' + spec['image'] + ':' + hex(record['foff']))
                            owned.append(dict(section=section, foff=record['foff'], vma=address, size=record['size'], link_alignment=1))
                            loaded_tables.add(record['foff'])
                        else:
                            noloads.append(f'.table_{i}_{len(noloads)} 0x{address:X} (NOLOAD) : SUBALIGN(4) {{ KEEP("{rel(placed)}"({section}*)) }}')
                            # retail bytes the check compared with the compiled table: C data in the cover list
                            table_size = dict(metadata['sections']).get(section, 0)
                            if table_size:
                                table_cover.append(dict(foff=off + address - vma, size=table_size, vma=address, unit=i))
                    section = '.text.*' if unit['kind'] == 'c' else '.text'
                    allocations = [dict(section=section, foff=off, vma=vma, size=size, link_alignment=1)] + owned
                defs = {name: int(value,16) for name,value in re.findall(r'^\s*(\w+)\s*=\s*0x([0-9a-fA-F]+)\s*;', rules, re.M)}
                if spec['vma'] is not None and vma != spec['vma'] + off - spec['start']:
                    target_vma = spec['vma'] + off - spec['start']
                    proof = prove_invariant_placement(ROOT, spec['document'], original, rules, vma, target_vma,
                                                      raw[off:off+size], directory/('bridge_'+str(i)))
                    if proof is None:
                        raise ValueError('no invariant placement bridge: ' + spec['image'] + ':' + hex(off))
                    for a in allocations:
                        a['vma'] += target_vma-vma
            for name, kind, value in metadata['values']:
                if kind == 'U':
                    if name == '_gp':
                        address = 0x80080994
                    elif name in defs:
                        address = defs[name]
                    else:
                        raise ValueError('unwitnessed import: ' + name)
                    symbols.append(f'{prefix}{name} = 0x{address:X};')
            run(['mipsel-linux-gnu-objcopy', '--prefix-symbols='+prefix, original, placed])
            for allocation in allocations:
                if allocation['section'] in {'.rodata', '.rdata'} and not unit.get('module') and not owner:
                    # Guarded section-size cut of GNU-as end padding only (zero bytes, below the alignment, no
                    # relocation or symbol): ASPSX did not pad, the next retail datum follows the table.
                    blob = bytearray(placed.read_bytes())
                    slus_rodata_trim.trim(blob, allocation['size'], allocation['section'])
                    placed.write_bytes(bytes(blob))
            objects.append(placed)
            for allocation in allocations:
                if not allocation['size']:
                    continue
                compiled.append(dict(allocation, object=rel(placed), origin='original_object'))
    unused = sorted(foff for foff, record in switch_tables.items() if foff not in loaded_tables
                    and spec['start'] <= foff and foff + record['size'] <= spec['start'] + spec['size']
                    and any(record['owner'] in u.get('rows', []) for u in spec['units']))
    if unused:
        raise ValueError('registered switch table not placed by its owner in ' + spec['image'] + ': ' + hex(unused[0]))
    padding = {word: (foff, switch_tables[foff]['size']) for foff in loaded_tables
               for word in switch_tables[foff].get('padding_words', [])}
    check_linker_words(gate.ROOT, spec['image'].split('/')[0], spec['start'], spec['size'], compiled, padding, raw)
    chunks = cover_image(spec['start'], spec['size'], compiled)
    imports = []
    import_object = directory/'imports.o'
    for i, chunk in enumerate(chunks):
        if chunk['origin'] == 'retail_import':
            imports += [f'.section .import_{i},"a",@progbits',
                        f'.incbin "{spec["container"]}", {chunk["foff"]}, {chunk["size"]}']
            chunk.update(object=rel(import_object), section=f'.import_{i}', link_alignment=1)
    write(directory/'imports.s', '\n'.join(imports)+'\n')
    run(['mipsel-linux-gnu-as', '-EL', '-march=r3000', '-o', import_object, directory/'imports.s'])
    objects.append(import_object)
    script = ['OUTPUT_FORMAT("elf32-tradlittlemips")', 'OUTPUT_ARCH(mips)', *symbols, 'SECTIONS {']
    for i, chunk in enumerate(chunks):
        offset = chunk['foff']-spec['start']
        vma = chunk.get('vma', (spec['vma'] + offset) if spec['vma'] is not None else 0x10000000+offset)
        script += [f'.piece_{i} 0x{vma:X} : AT(0x{offset:X}) SUBALIGN({chunk["link_alignment"]}) {{ KEEP("{chunk["object"]}"({chunk["section"]})) }}',
                   f'ASSERT(SIZEOF(.piece_{i}) == 0x{chunk["size"]:X}, "source/import extent {i}")']
    script += noloads + ['/DISCARD/ : { *(*) }', '}']
    write(directory/'image.ld', '\n'.join(script)+'\n')
    write(directory/'objects.rsp', '\n'.join(rel(o) for o in objects)+'\n')
    run(['mipsel-linux-gnu-ld', '-EL', '--no-check-sections', '-T', directory/'image.ld',
         '-Map', directory/'image.map', '-o', directory/'image.elf', '@'+rel(directory/'objects.rsp')])
    target = ROOT/spec['output']
    temporary = target.with_suffix('.tmp.bin')
    run(['mipsel-linux-gnu-objcopy', '-O', 'binary', directory/'image.elf', temporary])
    if temporary.stat().st_size != spec['size']:
        raise ValueError('linked image length differs')
    temporary.replace(target)
    metadata_cache = {}
    def chunk_metadata(path):
        if path not in metadata_cache:
            metadata_cache[path] = object_metadata(ROOT/path)
        return metadata_cache[path]
    cover = cover_list.image_cover(spec, chunks, chunk_metadata, table_cover, (directory/'image.map').read_text())
    put(STATE/'origins'/(spec['tag']+'.json'), dict(image=spec['image'], cover=cover,
        original_object_bytes=sum(c['size'] for c in chunks if c['origin']=='original_object'),
        retail_import_bytes=sum(c['size'] for c in chunks if c['origin']=='retail_import'),
        objects=len(spec['units']), tables_checked=tables_checked,
        link_inputs_sha256=sha((STATE/'linkinputs.ok').read_bytes()), assembly_bytes=sum(u.get('size',0) for u in spec['units'] if u.get('kind') in {'platform_asm','game_asm'}), noload_tables=len(noloads),
        linker_script_sha256=sha((directory/'image.ld').read_bytes()),
        recipes={u['recipe']: sha((ROOT/read(STATE/'recipes'/(u['recipe']+'.json'))['output']).read_bytes()) for u in spec['units']},
        rows=sorted({row for u in spec['units'] for row in u.get('rows', [])})))
    print('LINK', spec['image'], flush=True)


def slus_copy():
    source = ROOT/'build_slus/build/slus_006.14'
    target = ROOT/'build/slus_slus_bin.bin'
    shutil.copyfile(source, target)
    graph = Graph(ROOT/'config/link_graph')
    map_blob = (ROOT/'build_slus/build/slus_006.14.map').read_bytes()
    counts = slus_origins(map_blob.decode(), graph.manifest['build']['slus']['sections'], graph.files['slus']['size'])
    slus_cover = cover_list.slus_cover(map_blob.decode(), graph.manifest['build']['slus']['sections'],
                                       lambda path: object_metadata(ROOT/'build_slus'/path), graph.files['slus']['size'])
    put(STATE/'origins/slus_slus_bin.json', dict(image='slus/slus_bin', cover=slus_cover,
        original_object_bytes=sum(counts.get(k,0) for k in ('C','SDK_assembly','game_assembly')),
        retail_import_bytes=counts.get('imported_objects',0),
        assembly_bytes=counts.get('SDK_assembly',0)+counts.get('game_assembly',0),
        linker_fill_bytes=counts.get('linker_fill',0), slus_origins=counts,
        map_sha256=sha(map_blob)))


def first_difference(actual, expected):
    return next((i for i,(a,b) in enumerate(zip(actual,expected)) if a != b),
                None if len(actual) == len(expected) else min(len(actual),len(expected)))


def checked_symbol(spec, offset):
    path = STATE/'images'/(spec['image'].replace('/', '_')+'.json')
    if not path.exists():
        elf = ROOT/'build_slus/build/slus_006.14.elf'
        if not elf.exists():
            return '<SLUS EXE header or unavailable ELF symbol map>'
        address = None
        for line in run(['mipsel-linux-gnu-objdump', '-h', elf]).splitlines():
            fields = line.split()
            if len(fields) >= 7 and fields[0].isdigit():
                size, vma, lma = (int(fields[i],16) for i in (2,3,4))
                if lma <= offset < lma+size:
                    address = vma+offset-lma
                    break
        if address is None:
            return '<SLUS file padding>'
        candidates = []
        for line in run(['mipsel-linux-gnu-nm', '-n', '-S', elf]).splitlines():
            fields = line.split()
            if len(fields) == 4 and fields[2] in 'TtDdRrWw':
                begin, size = int(fields[0],16), int(fields[1],16)
                if begin <= address < begin+size:
                    candidates.append((size, fields[3]))
        return min(candidates)[1] if candidates else '<SLUS section label at 0x%X>' % address
    off = spec['start']+offset
    for unit in read(path)['units']:
        if unit.get('module'):
            m = read(STATE/'recipes'/(unit['recipe']+'.json'))['module']
            for row in m.get('data_members', [])+m['members']:
                # At copied placements use the allocation's file displacement.
                delta = unit['allocations'][0]['foff']-module_allocations_for_check(m)[0]['foff']
                if row['foff']+delta <= off < row['foff']+delta+row['size']:
                    return row.get('function', row['id'])
        elif unit['off'] <= off < unit['off']+unit['size']:
            return unit['func']
    return '<explicit retail import>'


def module_allocations_for_check(m):
    return m.get('allocations') or [dict(foff=min(a['foff'] for a in m.get('data_members', [])+m['members']))]


def check(scope=None):
    index = read(STATE/'index.json')
    graph = Graph(ROOT/'config/link_graph')
    if 'graph_attestation_sha256' in index:
        registry = {r['id']:r for r in map(json.loads, (ROOT/'ledger/rows.jsonl').read_text().splitlines())}
        current = attest_graph(graph, registry)
        configured = read(STATE/'graph_attestation.json')
        def structure(value):
            value = copy.deepcopy(value)
            for tu in value['tus'].values():
                tu.pop('source_sha256', None)
            return value
        if structure(current) != structure(configured):
            raise ValueError('live graph attestation changed; run make configure and rebuild')
        put(STATE/'checked_graph_attestation.json', current)
        if genuine_status() != index['assembler']:
            raise ValueError('genuine ASPSX availability/identity changed; run make configure')
    for kind in index.get('stamp_kinds', ('headers', 'pipeline', 'linkinputs')) if 'graph_attestation_sha256' in index else ():
        if (STATE/(kind+'.ok')).read_text() != stamp(kind):
            raise ValueError('stale ' + kind + ' stamp: inputs changed since the build; run make')
    current_names = name_inputs.table(ROOT/'config/names.tsv')
    for name in index.get('name_inputs', ()):
        name_inputs.verify(ROOT/name, current_names, ROOT)
    for name in index.get('slus_recipes', ()) if scope is None or 'slus/slus_bin' in scope else ():
        spec_path = ROOT/name
        recipe = read(spec_path)
        obj = ROOT/recipe['output']
        proof = read(obj.with_suffix('.proof.json'))
        if (proof['object_sha256'] != sha(obj.read_bytes())
                or proof['recipe_sha256'] != sha(spec_path.read_bytes())
                or proof['inputs'] != hash_inputs(recipe['dependencies'])):
            raise ValueError('stale SLUS compile proof: ' + name)
    inputs_before = hash_inputs(index.get('inputs', []))
    blobs = {}
    for family, spec in graph.files.items():
        blob = (ROOT/'work/disc/extract'/spec['disc_path']).read_bytes()
        if len(blob) != spec['size'] or hashlib.sha1(blob).hexdigest() != spec['sha1']:
            raise ValueError('disc input identity differs: ' + family)
        blobs[family] = blob
    documents = graph.documents()
    extras_path = STATE/'outside_recipes.json'
    extras = read(extras_path) if extras_path.exists() else []
    placements_path = STATE/'placement_checks.json'
    placement_checks = read(placements_path) if placements_path.exists() else []
    expected_images = set(selected_images(documents)) | {'main/main_bin', 'ovmovie/ovmovie_bin', 'slus/slus_bin'} | {r['image'] for r in extras+placement_checks}
    if len(index['images']) != len(expected_images) or {s['image'] for s in index['images']} != expected_images:
        raise ValueError('build index does not cover the complete image graph')
    extra_by_image = {r['image']:r for r in extras+placement_checks}
    for spec in index['images']:
        family = spec['image'].split('/')[0]
        doc = documents.get(spec['image'], extra_by_image.get(spec['image'], dict(foff=0, size=graph.files[family]['size'])))
        start = doc.get('foff', doc.get('start'))
        if spec['output'] != 'build/' + spec['image'].replace('/', '_') + '.bin':
            raise ValueError('build index output path differs from graph identity')
        if (spec['file'], spec['start'], spec['size']) != (family, number(start), number(doc['size'])):
            raise ValueError('build index image extent differs from graph')
    if scope is not None and not set(scope) <= {s['image'] for s in index['images']}:
        raise ValueError('unknown scoped image')
    results, consumed, checked_rows = [], set(), {}
    proof_cache = {}
    for spec in index['images']:
        if scope is not None and spec['image'] not in scope:
            continue
        actual_path = ROOT/spec['output']
        actual = actual_path.read_bytes() if actual_path.exists() else b''
        expected = blobs[spec['file']][spec['start']:spec['start']+spec['size']]
        got, want = hashlib.sha1(actual).hexdigest(), hashlib.sha1(expected).hexdigest()
        result = dict(image=spec['image'], output=spec['output'], bytes=len(actual), sha1=got,
                      retail_sha1=want, result='MATCH' if got == want else 'DIFF')
        modes, rows = Counter(), set()
        image_path = STATE/'images'/(spec['image'].replace('/', '_')+'.json')
        if image_path.exists():
            for unit in read(image_path)['units']:
                key = unit['recipe']; consumed.add(key); rows.update(unit.get('rows', []))
                if key not in proof_cache:
                    recipe_path = STATE/'recipes'/(key+'.json')
                    recipe = read(recipe_path)
                    obj = ROOT/recipe['output']
                    proof = read(obj.with_suffix('.proof.json'))
                    if proof['object_sha256'] != sha(obj.read_bytes()) or proof['recipe_sha256'] != sha(recipe_path.read_bytes()) or proof['inputs'] != hash_inputs(proof['inputs']):
                        raise ValueError('stale compile proof: '+key)
                    proof_cache[key] = proof
                modes[proof_cache[key]['assembler']] += 1
            origin = read(STATE/'origins'/(spec['image'].replace('/', '_')+'.json'))
            if ((recipe_name_input := read(image_path).get('name_input')) and origin.get('name_input_sha256') != sha((ROOT/recipe_name_input).read_bytes())
                    or origin['recipes'] != {u['recipe']: proof_cache[u['recipe']]['object_sha256'] for u in read(image_path)['units']}
                    or origin['link_inputs_sha256'] != sha((STATE/'linkinputs.ok').read_bytes())):
                raise ValueError('stale image: ' + spec['image'] + ' was not linked from the current objects/link inputs; run make')
        else:
            modes['maspsx'] = index.get('slus_c_recipes', 0)
            rows.update(r['id'] for r in map(json.loads, (ROOT/'ledger/rows.jsonl').read_text().splitlines()) if r['container']=='slus')
        origin_file = STATE/'origins'/(spec['image'].replace('/', '_')+'.json')
        if origin_file.exists():
            result['origin_sha256'] = sha(origin_file.read_bytes())
        result['assemblers'] = dict(modes)
        result['rows'] = sorted(rows)
        if got != want:
            offset = first_difference(actual, expected)
            result.update(first_difference=offset, disc_offset=spec['start']+offset,
                          symbol=checked_symbol(spec, offset))
            print(f"DIFF {spec['image']} offset=0x{offset:X} disc=0x{spec['start']+offset:X} symbol={result['symbol']}", flush=True)
        else:
            print('MATCH', spec['image'], 'assemblers='+','.join(f'{k}:{v}' for k,v in sorted(modes.items())), flush=True)
            for row in rows:
                checked_rows.setdefault(row, []).append(spec['image'])
        results.append(result)
    if scope is None and 'overlay_recipes' in index and len(consumed) != index['overlay_recipes']:
        raise ValueError('compiled recipes outside checked image scope')
    if scope is None and 'graph_attestation_sha256' in index:
        expected_rows = {r['id'] for r in registry.values() if r['kind']=='overlay'}
        represented = {rid for r in results for rid in r['rows']}
        if expected_rows - represented:
            raise ValueError('registered row placements outside checked scope: '+', '.join(sorted(expected_rows-represented)[:10]))
    if inputs_before != hash_inputs(inputs_before):
        raise ValueError('inputs changed during make check')
    matched = sum(r['result']=='MATCH' for r in results)
    put(ROOT/('build/check.json' if scope is None else 'build/scope-check.json'), dict(schema='azure-clean.make-check.v2', images=len(results), matched=matched,
        results=results, rows=checked_rows, overlay_recipes_checked=len(consumed), decoded=decoded_proof_hashes(),
        graph_attestation_sha256=index.get('graph_attestation_sha256'), assembler=index.get('assembler'),
        inputs=inputs_before, outputs={r['output']:sha((ROOT/r['output']).read_bytes()) for r in results if (ROOT/r['output']).exists()}))
    failures = [r['image'] for r in results if r['result'] != 'MATCH']
    if failures:
        raise ValueError('retail mismatch: ' + ', '.join(failures))
    if scope is None:
        from tools.physical_census import SUMMARY, census, check_summary, headline

        slus = ROOT/'build_slus/build/slus_006.14'
        report = census(ROOT, slus.with_suffix('.14.map'), slus)
        check_summary(report, ROOT/SUMMARY)
        print(headline(report))
    executable = ' (including SLUS EXE)' if scope is None or 'slus/slus_bin' in scope else ''
    print(f'{"CHECK" if scope is None else "SCOPE"} {matched}/{len(results)} images SHA-1 MATCH{executable}; {len(consumed)} overlay recipes checked')


def decoded_proof_hashes():
    """sha256 of each decoded image's proof file, by image name (those that exist)."""
    hashes = {}
    for manifest in sorted((ROOT/'config/decoded').glob('*.json')):
        image = read(manifest)['image']
        proof = ROOT/'build/decoded'/image/'proof.json'
        if proof.is_file():
            hashes[image] = sha(proof.read_bytes())
    return hashes


def main():
    global COMPILE_IMPORTS
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['bootstrap', 'generate', 'compile', 'image', 'check', 'slus', 'slus_script', 'stamp', 'slus_compile'])
    parser.add_argument('spec', nargs='?')
    args = parser.parse_args()
    if os.environ.get('MKBUILD_TRACE'):
        import faulthandler
        faulthandler.dump_traceback_later(45, repeat=True)
    os.chdir(ROOT)
    import tempfile
    temporary_directory = STATE/'tmp'
    temporary_directory.mkdir(parents=True, exist_ok=True)
    os.environ['TMPDIR'] = str(temporary_directory)
    tempfile.tempdir = str(temporary_directory)
    if args.action in ('compile', 'slus_compile'):
        COMPILE_IMPORTS = set()
        def observe_exec(event, args):
            if event == 'exec':
                COMPILE_IMPORTS.add(args[0].co_filename)
        sys.addaudithook(observe_exec)
    if args.action in ('compile', 'image', 'stamp', 'slus_compile'):
        {'compile': compile_one, 'image': image_one, 'stamp': write_stamp, 'slus_compile': slus_compile_one}[args.action](args.spec)
    else:
        if args.action == 'generate':
            if args.spec not in (None, 'full'):
                parser.error('generate accepts only the optional full selector')
            snapshot = content_cache.Snapshot(ROOT)
            bootstrap(snapshot)
            from tools.build.export_gate_tools import verify
            verify(ROOT, ROOT/'build_ovl')
            generate(full=args.spec == 'full', snapshot=snapshot)
        else:
            if args.action == 'check':
                from tools.build.export_gate_tools import verify
                verify(ROOT, ROOT/'build_ovl')
            {'bootstrap': bootstrap, 'check': check, 'slus': slus_copy, 'slus_script': slus_script}[args.action]()


if __name__ == '__main__':
    main()
