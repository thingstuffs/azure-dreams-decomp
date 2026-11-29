#!/usr/bin/env python3
"""List checked-in Python tools, their descriptions, dates, callers and tests.

Usage: python3 tools/tool_catalog.py > tools.tsv

Callers are static references from imports and literal script paths in tools,
plus literal paths in Makefile recipes. An explicit sibling-directory prepend
can resolve a previously unseen plain module import in that top-level import
block. A competing module that refers back to the importer can already be
cached, so that edge stays ambiguous. Computed paths and runtime dispatch are
outside the scan. A test is a reference from a tracked test or a conventionally
named companion test. Dates come from local Git committer history.
"""

import argparse
import ast
import csv
import posixpath
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path, PurePosixPath


SCRIPT_PATH = re.compile(r'(?<![\w./-])(?:[\w.-]+/)*[\w.-]+\.py(?![\w./-])')
HISTORY_DATE = re.compile(r'@[0-9]{4}-[0-9]{2}-[0-9]{2}\Z')
SIBLING_DIRECTORY = 'Path(__file__).resolve().parent'


def git_z(root, *args):
    output = subprocess.check_output(['git', '-C', str(root), *args])
    return output.decode('utf-8').split('\0')


def last_dates(root, paths):
    dates = {}
    date = ''
    for field in git_z(root, 'log', '--format=@%cs', '--name-only', '-z', '--', 'tools'):
        item = field.lstrip('\n')
        if HISTORY_DATE.fullmatch(item):
            date = item[1:]
        elif item in paths:
            dates.setdefault(item, date)
    return dates


def is_test(path):
    parts = PurePosixPath(path).parts
    return 'tests' in parts[:-1] or parts[-1].startswith('test_')


def script_references(text, parent, paths):
    for match in SCRIPT_PATH.finditer(text):
        name = match[0]
        relative = posixpath.normpath(f'{parent}/{name}')
        if name in paths:
            yield name
        elif relative in paths:
            yield relative


def sibling_imports(tree):
    """Find top-level imports immediately following an explicit sibling prepend."""
    def module_roots(stmt):
        if isinstance(stmt, ast.Import):
            return [alias.name.partition('.')[0] for alias in stmt.names]
        if isinstance(stmt, ast.ImportFrom) and not stmt.level and stmt.module:
            return [stmt.module.partition('.')[0]]
        return []

    aliases = set()
    previous_imports = set()
    preferred = {}
    prepended = False
    for stmt in tree.body:
        if isinstance(stmt, (ast.Import, ast.ImportFrom)):
            roots = module_roots(stmt)
            if prepended:
                unique = set(roots)
                preferred[stmt] = unique - previous_imports if len(unique) == len(roots) else set()
            previous_imports.update(roots)
            aliases.difference_update(alias.asname or alias.name.split('.')[0] for alias in stmt.names)
            continue
        prepended = False
        previous_imports.update(root for node in ast.walk(stmt) for root in module_roots(node))
        # Other assignments may change a previously recognized directory name.
        if aliases:
            aliases.difference_update(node.id for node in ast.walk(stmt)
                                      if isinstance(node, ast.Name) and isinstance(node.ctx, (ast.Store, ast.Del)))
        if isinstance(stmt, ast.Assign) and len(stmt.targets) == 1:
            target, = stmt.targets
            if isinstance(target, ast.Name):
                if (isinstance(stmt.value, ast.Attribute) and stmt.value.attr == 'parent'
                        and ast.unparse(stmt.value) == SIBLING_DIRECTORY):
                    aliases.add(target.id)
                continue
            if (not isinstance(target, ast.Subscript) or ast.unparse(target) != 'sys.path[:0]'
                    or not isinstance(stmt.value, (ast.List, ast.Tuple))):
                continue
            value = next(iter(stmt.value.elts), None)
        elif isinstance(stmt, ast.Expr) and isinstance(stmt.value, ast.Call):
            call = stmt.value
            if (not isinstance(call.func, ast.Attribute) or call.func.attr != 'insert'
                    or ast.unparse(call.func) != 'sys.path.insert' or call.keywords
                    or len(call.args) != 2 or ast.unparse(call.args[0]) != '0'):
                continue
            value = call.args[1]
        else:
            continue
        prepended = (isinstance(value, ast.Call) and isinstance(value.func, ast.Name)
                     and value.func.id == 'str' and len(value.args) == 1 and not value.keywords
                     and ast.unparse(value.args[0]) in aliases | {SIBLING_DIRECTORY})
    return preferred


def python_references(tree, parent, paths, *, loaded_through=None, use_prepend=True):
    def candidates(module, bases):
        found = set()
        for base in bases:
            stem = (base / module.replace('.', '/')).as_posix()
            found.update(paths.intersection((f'{stem}.py', f'{stem}/__init__.py')))
        return found

    def imports(module, bases):
        found = candidates(module, bases)
        return found if len(found) == 1 else ()

    default_bases = (PurePosixPath('.'), parent, PurePosixPath('tools'))
    adjacent = sibling_imports(tree) if use_prepend else {}

    def import_bases(node, module):
        if node in adjacent:
            if '.' in module:
                # Package lookup can select a regular package from a later directory.
                top = module.partition('.')[0]
                stems = {(base / top).as_posix() for base in default_bases}
                locations = {stem for stem in stems
                             if f'{stem}.py' in paths or any(p.startswith(f'{stem}/') for p in paths)}
                if len(locations) > 1:
                    return ()
            elif module in adjacent[node]:
                local_module = (parent / f'{module}.py').as_posix()
                if candidates(module, (parent,)) == {local_module}:
                    alternatives = candidates(module, default_bases) - {local_module}
                    if loaded_through is None or not loaded_through(alternatives):
                        return (parent,)
        return default_bases

    docstrings = {
        node.body[0].value
        for node in ast.walk(tree)
        if isinstance(node, (ast.Module, ast.ClassDef, ast.FunctionDef, ast.AsyncFunctionDef))
        and ast.get_docstring(node, clean=False) is not None
    }
    for node in ast.walk(tree):
        if isinstance(node, ast.Import):
            for alias in node.names:
                yield from imports(alias.name, import_bases(node, alias.name))
        elif isinstance(node, ast.ImportFrom):
            module = node.module or ''
            if node.level:
                base = parent
                for _ in range(node.level - 1):
                    base = base.parent
                bases = [base]
            else:
                bases = import_bases(node, module)
            if module:
                yield from imports(module, bases)
            if bases == (parent,):
                continue  # The preferred plain module has no child modules.
            for alias in node.names:
                package_bases = bases
                if module and not node.level and node in adjacent:
                    package_bases = import_bases(node, f'{module}.{alias.name}')
                packages = [base / module.replace('.', '/') for base in package_bases]
                yield from imports(alias.name, packages)
        elif isinstance(node, ast.Constant) and isinstance(node.value, str) and node not in docstrings:
            yield from script_references(node.value, parent, paths)


def catalog(root):
    tracked = set(git_z(root, 'ls-files', '-z', '--', 'tools', 'Makefile'))
    python = {p for p in tracked if p.endswith('.py') and (root / p).is_file()}
    tools = {p for p in python if not is_test(p)}
    dates = last_dates(root, tools)
    callers = defaultdict(set)
    test_names = defaultdict(set)
    descriptions = {}

    def imports_back_to(path, alternatives):
        for module in sorted(alternatives):
            parent = PurePosixPath(module).parent
            tree = ast.parse((root / module).read_bytes(), filename=module)
            if path in python_references(tree, parent, tools, use_prepend=False):
                return True
        return False

    for path in sorted(python):
        parent = PurePosixPath(path).parent
        tree = ast.parse((root / path).read_bytes(), filename=path)
        doc = ast.get_docstring(tree)
        descriptions[path] = doc.strip().split('\n', 1)[0] if doc else ''
        if is_test(path):
            test_names[PurePosixPath(path).name].add(parent)
        references = python_references(
            tree, parent, tools, loaded_through=lambda alternatives: imports_back_to(path, alternatives),
        )
        for target in set(references) - {path}:
            callers[target].add(path)

    makefile = root / 'Makefile'
    if 'Makefile' in tracked and makefile.is_file():
        recipes = (line.split('#', 1)[0] for line in makefile.read_text().splitlines()
                   if line.startswith('\t'))
        for target in script_references('\n'.join(recipes), PurePosixPath('.'), tools):
            callers[target].add('Makefile')
    for path in sorted(p for p in tracked if p.endswith('.sh') and (root / p).is_file()):
        lines = (line.split('#', 1)[0] for line in (root / path).read_text().splitlines())
        for target in script_references('\n'.join(lines), PurePosixPath(path).parent, tools):
            callers[target].add(path)

    names = defaultdict(set)
    for path in tools:
        names[PurePosixPath(path).name].add(path)
    for path in sorted(tools):
        parent, name = posixpath.split(path)
        companions = test_names[f'test_{name}']
        adjacent = {PurePosixPath(parent)}
        if parent != 'tools':
            adjacent.add(PurePosixPath(parent) / 'tests')
        tested = (any(is_test(caller) for caller in callers[path])
                  or bool(companions & adjacent)
                  or len(names[name]) == 1 and bool(companions))
        consumer_paths = sorted(caller for caller in callers[path] if not is_test(caller))
        yield path, descriptions[path], dates.get(path, ''), ', '.join(consumer_paths), 'yes' if tested else 'no'


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[1])
    args = parser.parse_args()
    writer = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
    writer.writerow(('path', 'description', 'last_commit_date', 'callers', 'has_tests'))
    writer.writerows(catalog(args.root))


if __name__ == '__main__':
    main()
