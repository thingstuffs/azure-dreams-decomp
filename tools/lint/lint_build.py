#!/usr/bin/env python3
"""Lint registered game TUs in both pointer widths using private port headers."""
from __future__ import annotations

import argparse
import ast
import collections
from concurrent.futures import ThreadPoolExecutor
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))
import source_layout
from build import slus_partitions
from decoded_images import rows as decoded_rows

WARNINGS = (
    'int-conversion', 'pointer-to-int-cast', 'int-to-pointer-cast', 'return-type',
    'shadow', 'uninitialized', 'maybe-uninitialized', 'incompatible-pointer-types',
    'implicit-function-declaration', 'array-bounds', 'sizeof-pointer-memaccess', 'sequence-point',
)
MODES = ('m32', 'm64')
PHASES = ('syntax', 'flow')
LOCATION = re.compile(r'^(.*?):(\d+):(\d+): (warning|error|fatal error): (.*?)(?: \[(-W[^]]+)\])?$')
UNTAGGED = 'untagged: '
QUOTED = re.compile(r"[\u2018'].*?[\u2019']")
FUNCTION = re.compile(r"^.*?: In (?:function|member function) [‘'](.*?)[’']:")


def native_flags(port, root, compiler_id='gcc'):
    """Read non-coverage flags without executing the asset-extracting builder."""
    def literal(node):
        if isinstance(node, ast.Constant) and isinstance(node.value, str):
            return node.value
        if isinstance(node, ast.List):
            return [literal(v) for v in node.elts]
        if isinstance(node, ast.Name) and node.id in ('PORT', 'GEN'):
            return port if node.id == 'PORT' else port / 'gen'
        if isinstance(node, ast.BinOp):
            if isinstance(node.op, ast.Add):
                return literal(node.left) + literal(node.right)
            if isinstance(node.op, ast.Div):
                return literal(node.left) / literal(node.right)
        if (isinstance(node, ast.Call) and isinstance(node.func, ast.Name)
                and node.func.id == 'str' and len(node.args) == 1 and not node.keywords):
            return str(literal(node.args[0]))
        raise ValueError('unsupported native CFLAGS expression; review port/tools/build.py')

    def shared_api():
        source = port / 'tools/native_units.py'
        functions = [node for node in ast.parse(source.read_text()).body
                     if isinstance(node, ast.FunctionDef) and node.name == 'cflags']
        if len(functions) != 1 or functions[0].decorator_list:
            raise ValueError('native_units must define one undecorated cflags function')
        # Compile only the public flag function. Module startup, disc readers,
        # source adapters and the builder are never executed by this reader.
        namespace = {'Path': Path, 're': re}
        tree = ast.Module(body=functions, type_ignores=[])
        try:
            exec(compile(tree, str(source), 'exec'), namespace)
            return namespace['cflags'](port, port / 'gen/include', compiler_id,
                                       optimization='1', sanitize=False, coverage=False)
        except (NameError, TypeError) as error:
            raise ValueError('native_units.cflags API changed; review the lint flag reader') from error

    flags = None
    for node in ast.parse((port / 'tools/build.py').read_text()).body:
        if isinstance(node, ast.Assign) and any(
                isinstance(t, ast.Name) and t.id == 'CFLAGS' for t in node.targets):
            value = node.value
            if (isinstance(value, ast.Call) and isinstance(value.func, ast.Attribute)
                    and value.func.attr == 'cflags' and isinstance(value.func.value, ast.Name)
                    and value.func.value.id == 'native_units'):
                flags = shared_api()
            else:
                flags = literal(value)
        elif (isinstance(node, ast.AugAssign) and isinstance(node.target, ast.Name)
                and node.target.id == 'CFLAGS'):
            if flags is None or not isinstance(node.op, ast.Add):
                raise ValueError('unsupported native CFLAGS assignment')
            flags += literal(node.value)
    if not isinstance(flags, list) or not all(isinstance(f, str) for f in flags):
        raise ValueError('native builder must define a literal list or native_units.cflags call')
    flags = [f.replace(str(port / 'gen/include'), str(root / 'include'))
             for f in flags if f not in ('-w', '-m32', '-m64')]
    flags += ['-O1', *('-W' + w for w in WARNINGS), '-fdiagnostics-color=never',
              '-fdiagnostics-show-option', '-fmessage-length=0', '-fmax-errors=0']
    return flags


MODULES = 'config/overlays/modules.json'


def module_sources(root):
    """{source: ['module:<key>', ...]} for the overlay module sources config/overlays/modules.json names whose
    file exists.  A module copy compiles its members' code as one file of its own, which no ledger row names."""
    path = Path(root) / MODULES
    if not path.is_file():
        return {}
    result = collections.defaultdict(list)
    for module in json.loads(path.read_text()).get('modules', []):
        source = module.get('source')
        if source and (Path(root) / source).is_file():
            result[source].append('module:' + module['key'])
    return dict(result)


def partition_sources(root):
    """Owners that receive partitions of a parent source, partition-only or beside member files.  They have no
    row.  Read just the routing fields, without expanding data."""
    path = root / 'config/slus_modules.json'
    if not path.is_file():
        return {}
    plan = root / 'config/slus_partitions.json'
    parts = [part for parent in json.loads(plan.read_text())['parents'] for part in parent['parts']] if plan.is_file() else []
    routed = {part['module'] for part in parts if 'source' not in part}
    own = {part['module'] for part in parts} - routed     # every part is written in the module's own file: an ordinary source
    return {source_layout.slus_source(m['source'], root).relative_to(root).as_posix(): m['name']
            for m in json.loads(path.read_text())['modules']
            if m['name'] in routed or m.get('partition_only') and m['name'] not in own}


def owner_sources(root):
    """Checked-in SLUS module sources that only include their members and hold the module's data."""
    path = root / 'config/slus_modules.json'
    if not path.is_file():
        return {}
    owners = {source_layout.slus_source(m['source'], root).relative_to(root).as_posix(): m['name']
              for m in json.loads(path.read_text())['modules']}
    return {source: name for source, name in owners.items() if (root / source).is_file()}


def partition_consumers(root, sources):
    """A changed collector also supplies code to every partition-only destination."""
    owners = {name: path for path, name in partition_sources(root).items()}
    if owners:
        for parent in slus_partitions.load_plan(root / 'config/slus_partitions.json'):
            path = source_layout.slus_source(parent['source'], root).relative_to(root)
            if path.as_posix() in sources:
                yield from (owners[p['module']] for p in parent['parts'] if p['module'] in owners)


def partition_inputs(root, selected, workspace):
    """Render each selected owner once for both widths and phases, without a configured build."""
    owners = {s: name for s, name in partition_sources(root).items() if s in selected}
    if not owners:
        return {}
    plan = slus_partitions.load_plan(root / 'config/slus_partitions.json')
    paths = slus_partitions.output_paths(plan)['parts']
    aliases = slus_partitions.read_aliases(root / 'config/names.tsv')
    names = set(owners.values())
    rendered = set()
    for parent in plan:
        if names.isdisjoint(paths[parent['id']]):
            continue
        path = source_layout.slus_source(parent['source'], root)
        text = path.read_text()
        parts = slus_partitions.render_parent(parent, text, aliases)['parts']
        # Keep diagnostics on the original definition, even for noncontiguous functions.
        spans = slus_partitions.spans(text, aliases)
        for name, fragment in parts.items():
            if name not in names:
                continue
            target = workspace / paths[parent['id']][name]
            target.parent.mkdir(parents=True, exist_ok=True)
            for fn, (start, _, _) in reversed(list(slus_partitions.spans(fragment, aliases).items())):
                line = text.count('\n', 0, spans[fn][0]) + 1
                marker = f'#line {line} "{path.relative_to(root)}"\n'
                fragment = fragment[:start] + marker + fragment[start:]
            target.write_text(fragment)
            rendered.add(name)
    if names - rendered:
        raise ValueError('partition owners without fragments: ' + ', '.join(sorted(names - rendered)))
    inputs = {}
    for source in owners:
        # As in the exported build, ../build is relative to the physical wrapper in src/.
        wrapper = workspace / 'src' / Path(source).name
        wrapper.parent.mkdir(exist_ok=True)
        wrapper.write_text(f'#line 1 "{source}"\n' + (root / source).read_text())
        inputs[source] = wrapper
    return inputs


def units(root):
    """Enumerate source files and the ordinary, decoded and module rows they supply.  A module source that a
    ledger or decoded row already compiles adds nothing; one that none compiles is a unit of its own."""
    result = collections.defaultdict(list)
    for row in source_layout.registry(root).values():
        if row.get('source_row'):
            continue
        source = source_layout.row_relative(row, root)
        if (root / source).is_file():
            result[source].append(row['id'])
    for row in decoded_rows(root):
        result[row['source']].append(row['id'])
    for source, ids in module_sources(root).items():
        if source not in result:
            result[source] = ids
    for source, name in partition_sources(root).items():
        result[source].append('partition:' + name)
    for source, name in owner_sources(root).items():
        if source not in result:
            result[source] = ['module:' + name]
    return dict(sorted(result.items()))


def sanitize(text, root, port):
    return text.replace(str(port), '$PORT').replace(str(root), '$ROOT')


def parse_diagnostics(log, root, port, source, mode, phase):
    function = '<global>'
    rows = []
    for line in log.splitlines():
        if line.endswith('At top level:'):
            function = '<global>'
        match = FUNCTION.match(line)
        if match:
            function = match[1]
            continue
        match = LOCATION.match(line)
        if not match:
            continue
        file, row, column, severity, message, warning = match.groups()
        file = sanitize(file, root, port).removeprefix('$ROOT/')
        rows.append(dict(file=file, function=function, line=int(row), column=int(column),
                         severity=severity, message=sanitize(message, root, port),
                         warning=(warning or ('untagged' if severity == 'warning'
                                              else 'compiler-error')).split('=')[0],
                         tu=source, mode=mode, phase=phase))
    return rows


def message_head(message):
    """Message text with quoted names and numbers removed: the stable identity of an untagged warning."""
    head = QUOTED.sub("'_'", message)
    return re.sub(r'\d+', 'N', head).strip()[:80]


def in_game_source(diagnostic):
    return diagnostic['severity'] == 'warning' and diagnostic['file'].startswith(('src/', 'include/'))


def group_class(diagnostic):
    """Finding class of a warning: its option tag, `untagged: <head>` when the compiler printed no tag,
    or None for a tagged warning outside WARNINGS (counted by unlisted_classes, report-only)."""
    if diagnostic['warning'] == 'untagged':
        return UNTAGGED + message_head(diagnostic['message'])
    if diagnostic['warning'].removeprefix('-W') in WARNINGS:
        return diagnostic['warning']
    return None


def unlisted_classes(diagnostics):
    """{tag: distinct sites} of tagged warnings in game source whose tag is not in WARNINGS (report-only)."""
    sites = collections.defaultdict(set)
    for d in diagnostics:
        if in_game_source(d) and d['warning'] != 'untagged' and group_class(d) is None:
            sites[d['warning']].add((d['file'], d['line'], d['column']))
    return {tag: len(v) for tag, v in sorted(sites.items())}


def format_unlisted(unlisted):
    total = sum(unlisted.values())
    by_class = ', '.join(f'{tag} {n}' for tag, n in sorted(unlisted.items(), key=lambda kv: (-kv[1], kv[0])))
    return f'report-only: {total} sites in {len(unlisted)} unlisted warning classes' + (f' ({by_class})' if by_class else '')


def group_findings(diagnostics):
    grouped = {}
    for d in diagnostics:
        warning = group_class(d) if in_game_source(d) else None
        if warning is None:
            continue
        key = d['file'], d['function'], warning
        group = grouped.setdefault(key, dict(observations=set(), sites=set(), modes=set(),
                                            tus=set(), phases=set(), messages=set(), site_messages={}))
        # The same observation in syntax and flow is counted only once.
        group['observations'].add((d['tu'], d['mode'], d['line'], d['column'], d['message']))
        site = f"{d['file']}:{d['line']}:{d['column']}"
        group['sites'].add(site)
        group['site_messages'].setdefault(site, set()).add(d['message'])
        for field, value in (('modes', d['mode']), ('tus', d['tu']),
                             ('phases', d['phase']), ('messages', d['message'])):
            group[field].add(value)
    findings = []
    for key, group in sorted(grouped.items()):
        file, function, warning = key
        findings.append(dict(
            finding='L' + hashlib.sha256('\0'.join(key).encode()).hexdigest()[:12],
            file=file, function=function, warning=warning, subsystem=file.split('/')[1],
            count=len(group['observations']), tu_count=len(group['tus']),
            modes=','.join(sorted(group['modes'])), phases=','.join(sorted(group['phases'])),
            sites=';'.join(sorted(group['sites'])), messages=' | '.join(sorted(group['messages'])),
            # Each site's own messages (`messages` is the group's set): JSON {site: [message, ...]}.
            site_messages=json.dumps({k: sorted(v) for k, v in sorted(group['site_messages'].items())},
                                     separators=(',', ':'))))
    return findings


def listed(findings):
    return [r for r in findings if not r['warning'].startswith(UNTAGGED)]


def untagged(findings):
    return [r for r in findings if r['warning'].startswith(UNTAGGED)]


def counts(findings, unlisted=None):
    """Listed classes drive the baseline; untagged groups and unlisted tags are reported beside them."""
    untagged_rows, findings = untagged(findings), listed(findings)

    def classes(rows):
        counter = collections.Counter(r['warning'] for r in rows)
        return {'-W' + w: counter['-W' + w] for w in WARNINGS}
    return dict(
        normalized_findings=len(findings), by_class=classes(findings),
        by_subsystem={s: classes(r for r in findings if r['subsystem'] == s)
                      for s in sorted({r['subsystem'] for r in findings})},
        by_mode={m: classes(r for r in findings if m in r['modes'].split(',')) for m in MODES},
        untagged_findings=len(untagged_rows),
        untagged_by_class=dict(sorted(collections.Counter(
            r['warning'][len(UNTAGGED):] for r in untagged_rows).items())),
        unlisted_by_class=dict(unlisted or {}))


def failure_key(failure):
    """A failed compiler job as the baseline records it: unit, mode, phase and the first error."""
    return dict(tu=failure['tu'], mode=failure['mode'], phase=failure['phase'], first_error=failure['first_error'])


def baseline_record(summary, failures=()):
    """The baseline of a complete census.  `failures` (written only with --record-failures) lists the compiler
    jobs that failed on the census's tree, so that a later --check fails only on a job that newly fails (or now
    fails with another first error); their warnings are counted as the failing compile printed them."""
    record = {key: summary[key] for key in (
        'schema_version', 'compiler', 'units', 'compiler_jobs', 'modes', 'phases', 'flags',
        'by_class', 'by_subsystem', 'by_mode', 'normalized_findings', 'untagged_by_class')}
    if failures:
        record['known_failures'] = sorted((failure_key(f) for f in failures),
                                          key=lambda f: (f['tu'], f['mode'], f['phase']))
    return record


def new_failures(failures, baseline):
    """The failed jobs a baseline does not record as failing (with the same first error)."""
    known = {tuple(sorted(f.items())) for f in (baseline or {}).get('known_failures') or ()}
    return [f for f in failures if tuple(sorted(failure_key(f).items())) not in known]


def check_baseline(summary, baseline, failures=None):
    """Refuse incomparable coverage as well as any increased warning class.  A failed compiler job is a problem
    unless the baseline records that job as failing with the same first error (`failures`: this census's failed
    jobs; without it only their number is known and must not exceed the recorded number)."""
    problems = []
    if failures is None:
        unrecorded = max(0, summary['failed_jobs'] - len((baseline or {}).get('known_failures') or ()))
    else:
        unrecorded = len(new_failures(failures, baseline))
    if summary['limited'] or unrecorded:
        problems.append('baseline requires a complete census with no failed compiler job it does not record')
    for key in ('schema_version', 'compiler', 'units', 'compiler_jobs', 'modes', 'phases', 'flags'):
        if baseline.get(key) != summary[key]:
            problems.append(f'baseline {key} differs; review before recording a new baseline')
    recorded = baseline.get('by_class')
    if (not isinstance(recorded, dict) or set(recorded) != set(summary['by_class'])
            or any(type(n) is not int or n < 0 for n in recorded.values())):
        problems.append('baseline must record a nonnegative integer for every warning class')
    else:
        for warning, current in summary['by_class'].items():
            if current > recorded[warning]:
                problems.append(f'{warning}: {current} > baseline {recorded[warning]}')
    recorded = baseline.get('untagged_by_class')
    if recorded is not None:      # a baseline written before untagged groups were counted has no such record
        for head, current in summary.get('untagged_by_class', {}).items():
            if current > recorded.get(head, 0):
                problems.append(f'untagged {head}: {current} > baseline {recorded.get(head, 0)}')
    return problems


def format_summary(summary):
    subsystems = sorted(summary['by_subsystem'])
    rows = [f"{summary['units']} TUs, {summary['compiler_jobs']} compiler jobs, "
            f"{summary['failed_jobs']} failed; {summary['normalized_findings']} finding groups",
            '\t'.join(['class', 'all', *subsystems])]
    for warning, total in summary['by_class'].items():
        rows.append('\t'.join([warning, str(total),
                    *(str(summary['by_subsystem'][s][warning]) for s in subsystems)]))
    rows.append('\t'.join(['TOTAL', str(summary['normalized_findings']),
                *(str(sum(summary['by_subsystem'][s].values())) for s in subsystems)]))
    for head, n in summary.get('untagged_by_class', {}).items():
        rows.append(f'untagged: {head}\t{n}')
    rows.append(format_unlisted(summary.get('unlisted_by_class', {})))
    return '\n'.join(rows)


def write_tsv(path, fields, rows):
    with path.open('w', newline='') as stream:
        writer = csv.DictWriter(stream, fields, delimiter='\t', lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=TOOLS.parent)
    parser.add_argument('--port', type=Path, required=True, help='private clone directory containing tools/build.py and include/')
    parser.add_argument('--out', type=Path, default=Path('work/lint'))
    parser.add_argument('--cc', default='gcc', help='GCC executable with multilib support')
    parser.add_argument('--jobs', type=int, default=int(os.environ.get('JOBS', '4')))
    parser.add_argument('--only', nargs='+', help='registered source paths; partial runs cannot check or write a baseline')
    parser.add_argument('--summary', action='store_true', help='print per-class/per-subsystem counts')
    parser.add_argument('--baseline', type=Path, default=Path(__file__).with_name('baseline.json'))
    actions = parser.add_mutually_exclusive_group()
    actions.add_argument('--check', action='store_true', help='fail on any class increase above --baseline')
    actions.add_argument('--write-baseline', action='store_true', help='record a reviewed full census at --baseline')
    parser.add_argument('--record-failures', action='store_true',
                        help='with --write-baseline: also write a census whose compiler jobs fail, recording each failed '
                             'job (unit, mode, phase, first error) in the baseline; --check then fails only on new ones')
    args = parser.parse_args(argv)
    if args.only and (args.check or args.write_baseline):
        parser.error('--only cannot check or write a baseline')
    if args.record_failures and not args.write_baseline:
        parser.error('--record-failures goes with --write-baseline')
    root, port, out = args.root.resolve(), args.port.resolve(), args.out.resolve()
    try:
        if not (root / 'ledger/rows.jsonl').is_file():
            raise ValueError('--root must contain ledger/rows.jsonl')
        if not (port / 'include').is_dir():
            raise ValueError('--port must contain include/')
        available = units(root)
        selected = sorted(set(args.only)) if args.only else sorted(available)
        if not selected or set(selected) - available.keys():
            raise ValueError('no registered TUs selected, or an unregistered --only path')
        version = subprocess.check_output([args.cc, '--version'], text=True).splitlines()[0]
        flags = native_flags(port, root, version)
        baseline = json.loads(args.baseline.read_text()) if args.check else None
        if args.check and not isinstance(baseline, dict):
            raise ValueError('baseline must be a JSON object')
    except (OSError, ValueError, SyntaxError, subprocess.CalledProcessError) as error:
        parser.error(str(error))

    out.mkdir(parents=True, exist_ok=True)
    (out / '.ignore').write_text('*\n')
    write_tsv(out / 'lint_units.tsv', ['tu', 'rows'],
              [dict(tu=s, rows=';'.join(sorted(available[s]))) for s in selected])
    tasks = [(s, m, p) for s in selected for m in MODES for p in PHASES]
    environment = dict(os.environ, LC_ALL='C')

    def compile_one(task):
        source, mode, phase = task
        command = ['nice', '-n', '10', args.cc, '-' + mode, *flags]
        command += ['-fsyntax-only'] if phase == 'syntax' else ['-S', '-o', os.devnull]
        if source in inputs:
            # The rendered wrapper stands in a temporary directory; its member files stay beside the original.
            command += ['-iquote', (root / source).parent]
        result = subprocess.run([*command, inputs.get(source, source)], cwd=root, env=environment,
                                capture_output=True, text=True)
        return task, result.returncode, result.stderr

    diagnostics, failures = [], []
    with tempfile.TemporaryDirectory() as tmp, ThreadPoolExecutor(max_workers=max(1, min(args.jobs, 4))) as pool:
        inputs = partition_inputs(root, selected, Path(tmp))
        for index, (task, returncode, log) in enumerate(pool.map(compile_one, tasks), 1):
            source, mode, phase = task
            rows = parse_diagnostics(log, root, port, source, mode, phase)
            diagnostics.extend(rows)
            if returncode:
                logs = out / 'failed_logs'
                logs.mkdir(exist_ok=True)
                name = hashlib.sha256('\0'.join(task).encode()).hexdigest()[:20] + '.log'
                (logs / name).write_text(sanitize(log, root, port))
                first = next((r['file'] + ':' + str(r['line']) + ': ' + r['message']
                              for r in rows if r['severity'] != 'warning'),
                             sanitize(log, root, port).splitlines()[0] if log else '(no diagnostic)')
                failures.append(dict(tu=source, mode=mode, phase=phase, returncode=returncode,
                                     first_error=first, log='failed_logs/' + name))
            if index % 1000 == 0:
                print(f'{index}/{len(tasks)} compiler jobs complete', file=sys.stderr, flush=True)

    findings = group_findings(diagnostics)
    unlisted = unlisted_classes(diagnostics)
    write_tsv(out / 'lint_findings.tsv', ['finding', 'file', 'function', 'warning', 'subsystem',
              'count', 'tu_count', 'modes', 'phases', 'sites', 'messages', 'site_messages'], findings)
    totals = counts(findings, unlisted)
    write_tsv(out / 'lint_counts.tsv', ['warning', 'subsystem', 'findings'],
              [dict(warning=w, subsystem=s, findings=n)
               for s, classes in totals['by_subsystem'].items() for w, n in classes.items()])
    write_tsv(out / 'lint_compile_failures.tsv', ['tu', 'mode', 'phase', 'returncode', 'first_error', 'log'], failures)
    summary = dict(schema_version=1, compiler=version, units=len(selected), compiler_jobs=len(tasks),
                   failed_jobs=len(failures), modes=list(MODES), phases=list(PHASES),
                   jobs=max(1, min(args.jobs, 4)), limited=bool(args.only),
                   flags=[sanitize(f, root, port) for f in flags],
                   native_builder_sha256=hashlib.sha256((port / 'tools/build.py').read_bytes()).hexdigest(),
                   source_repairs_applied=False, **totals)
    (out / 'lint_summary.json').write_text(json.dumps(summary, indent=2) + '\n')
    print(format_summary(summary) if args.summary else format_summary(summary).splitlines()[0])
    problems = check_baseline(summary, baseline, failures) if args.check else []
    unrecorded = new_failures(failures, baseline) if args.check else failures
    if unrecorded and not (args.write_baseline and args.record_failures):
        problems.append('compiler jobs failed; see lint_compile_failures.tsv and failed_logs/')
    elif failures:
        print(f'{len(failures)} failed compiler job(s) '
              + ('recorded in the baseline' if args.write_baseline else 'that the baseline records as failing'))
    if args.write_baseline and (not failures or args.record_failures):
        args.baseline.write_text(json.dumps(baseline_record(summary, failures), indent=2) + '\n')
        print('Baseline written: ' + str(args.baseline))
    for problem in problems:
        print(problem, file=sys.stderr)
    if args.check and not problems:
        print('Baseline check passed')
    return int(bool(problems))


if __name__ == '__main__':
    sys.exit(main())
