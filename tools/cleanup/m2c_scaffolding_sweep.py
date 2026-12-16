#!/usr/bin/env python3
"""Sweep dead m2c scaffolding from src/ and include/, and centralize NULL."""

import argparse
from collections import defaultdict
from dataclasses import dataclass
import os
from pathlib import Path, PurePosixPath
import re
import sys


COMMON = 'include/common.h'
COMPAT = 'include/m2c_compat.h'
SPIRAL = 'src/dungeon/effect/sprite/create_expanding_spiral_effect.c'

COMMENT_OR_LITERAL = re.compile(
    r"""/\*[\s\S]*?\*/|//(?:\\\r?\n|[^\r\n])*|"(?:\\(?:\r?\n|[^\r\n])|[^"\\\r\n])*"|'(?:\\(?:\r?\n|[^\r\n])|[^'\\\r\n])*'"""
)
DIRECTIVE = re.compile(r'(?m)^[ \t]*#[ \t]*(\w+)(?:[^\r\n]*\\\r?\n)*[^\r\n]*(?:\r?\n|$)')
INCLUDE = re.compile(r'#[ \t]*include[ \t]*(?:"([^"\n]+)"|<([^>\n]+)>)\s*\Z')
DEFINE = re.compile(r'(?P<prefix>[ \t]*#[ \t]*define[ \t]+)(?P<name>[A-Za-z_]\w*)')
COMPAT_WORD = re.compile(
    r'\b(?:NULL|f32|f64|s64|u64|M2C_\w+|MULTU?_HI|DMULTU?_HI|GLUE_F64|CLZ|'
    r'REVERSE_BITS|ROTATE_RIGHT|ARM_RRX|BSWAP\w*)\b'
)
LOCAL_MACRO = re.compile(r'(?:M2C_\w+|MULT_HI|ARM_RRX)\Z')
UNKNOWN_TYPE = re.compile(r'M2C_UNK(?:8|16|32|64)?\Z')
EXTERN_COMMENT = re.compile(r'/\*\s*extern\s*\*/\Z')
NULL_GUARD = re.compile(
    r'(?m)^[ \t]*#[ \t]*ifndef[ \t]+NULL[ \t]*\r?\n'
    r'[ \t]*#[ \t]*define[ \t]+NULL[ \t]+0[ \t]*\r?\n'
    r'[ \t]*#[ \t]*endif[ \t]*(?:\r?\n|$)'
)
NULL_DEFINE = re.compile(r'[ \t]*#[ \t]*define[ \t]+NULL[ \t]+0[ \t]*(?:\r?\n|$)')
COMMON_GUARD = re.compile(r'(?m)^[ \t]*#[ \t]*define[ \t]+COMMON_H[ \t]*\r?\n')
SPLICE = re.compile(r'\\\r?\n')


def mask(text):
    return re.sub(r'[^\r\n]', ' ', text)


def splice(text, edits):
    result = []
    cursor = 0
    for start, end, replacement in sorted(edits):
        result.extend((text[cursor:start], replacement))
        cursor = end
    return ''.join([*result, text[cursor:]])


@dataclass
class Source:
    text: str

    def __post_init__(self):
        tokens = list(COMMENT_OR_LITERAL.finditer(self.text))
        self.comments = [token for token in tokens if token[0].startswith('/')]
        self.code = splice(self.text, [(m.start(), m.end(), mask(m[0])) for m in tokens])
        uncommented = splice(self.text, [(m.start(), m.end(), mask(m[0])) for m in self.comments])
        self.includes = {}
        self.defines = {}
        references = []
        for directive in DIRECTIVE.finditer(self.code):
            start, end = directive.span()
            if directive[1] == 'include':
                include = INCLUDE.fullmatch(SPLICE.sub('', uncommented[start:end]).lstrip())
                if include:
                    self.includes[(start, end)] = (include[1] or include[2], include[2] is not None)
                    references.append((start, end, mask(directive[0])))
            elif directive[1] == 'define':
                define = DEFINE.match(directive[0])
                if define:
                    self.defines[(start, end)] = define['name']
                    left, right = define.span('name')
                    references.append((start + left, start + right, mask(define['name'])))
        self.words = set(COMPAT_WORD.findall(self.code))
        self.reference_text = splice(self.code, references)

    @property
    def newline(self):
        return '\r\n' if '\r\n' in self.text else '\n'

    def remove_directives(self, spans):
        edits = []
        for start, end in spans:
            # Preserve a comment touching the directive, including a block
            # comment that began on the previous line or ends on the next.
            if any(comment.start() < end and comment.end() > start for comment in self.comments):
                raw = self.text[start:end]
                parts = []
                cursor = start
                for comment in self.comments:
                    left, right = max(start, comment.start()), min(end, comment.end())
                    if left < right:
                        parts.extend((mask(self.text[cursor:left]), self.text[left:right]))
                        cursor = right
                parts.append(mask(self.text[cursor:end]))
                kept = ''.join(parts)
                if not any(c.start() < end < c.end() for c in self.comments):
                    kept = re.sub(r'[ \t]+(?=\r?\n|$)', '', kept)
                edits.append((start, end, kept))
            else:
                edits.append((start, end, ''))
        return Source(splice(self.text, edits))

    def remove_extern_comments(self):
        edits = []
        for match in self.comments:
            if not EXTERN_COMMENT.fullmatch(match[0]):
                continue
            start, end = match.span()
            before = self.text[start - 1:start] if start else ''
            after = self.text[end:end + 1]
            replacement = ' ' if before and after and not (before.isspace() or after.isspace()) else ''
            if not after or after in '\r\n':
                while start and self.text[start - 1] in ' \t':
                    start -= 1
            edits.append((start, end, replacement))
        return (Source(splice(self.text, edits)) if edits else self), len(edits)


def include_graph(sources):
    graph = {}
    for path, source in sources.items():
        targets = {}
        for span, (name, angled) in source.includes.items():
            roots = ('include', 'src') if angled else (str(PurePosixPath(path).parent), 'include', 'src')
            for root in roots:
                target = os.path.normpath(f'{root}/{name}')
                if target in sources:
                    targets[span] = target
                    break
        graph[path] = targets
    return graph


def parents_of(graph, omitted=()):
    parents = defaultdict(set)
    for path, targets in graph.items():
        for target in targets.values():
            if target != COMPAT or path not in omitted:
                parents[target].add(path)
    return parents


def closure(start, edges):
    seen = {start}
    pending = [start]
    while pending:
        for path in sorted(set(edges.get(pending.pop(), ())) - seen):
            seen.add(path)
            pending.append(path)
    return seen


@dataclass(frozen=True)
class Action:
    file: str
    action: str
    count: int = 1
    reason: str = ''


def dead_definitions(sources, exclusions):
    """Follow references from surviving code through local macro bodies."""
    candidates = {}
    dependencies = defaultdict(set)
    live = set()
    for path, source in sources.items():
        local = {} if path == COMPAT or path in exclusions else {
            span: name for span, name in source.defines.items() if LOCAL_MACRO.fullmatch(name)
        }
        candidates[path] = local
        code = source.reference_text
        live.update(COMPAT_WORD.findall(splice(code, [(start, end, '') for start, end in local])))
        for (start, end), name in local.items():
            dependencies[name].update(COMPAT_WORD.findall(code[start:end]))
    pending = list(live)
    while pending:
        used = dependencies.get(pending.pop(), set()) - live
        live.update(used)
        pending.extend(used)
    return {path: [span for span, name in local.items() if name not in live]
            for path, local in candidates.items()}


def plan(sources, exclusions):
    if COMMON not in sources or COMPAT not in sources:
        raise ValueError(f'expected {COMMON} and {COMPAT}')
    original = sources
    sources = sources.copy()
    actions = []

    dead_by_file = dead_definitions(sources, exclusions)
    for path, source in original.items():
        if path in exclusions:
            actions.append(Action(path, 'keep-file', reason=exclusions[path]))
            continue
        # Count extern markers first. The ensuing comment edit can shift a
        # directive, so remap the dead names to the new directive spans.
        dead_names = {source.defines[span] for span in dead_by_file[path]}
        source, count = source.remove_extern_comments()
        if count:
            actions.append(Action(path, 'remove-extern-comment', count))
        dead = [span for span, name in source.defines.items() if name in dead_names]
        if dead:
            actions.append(Action(path, 'remove-dead-define', len(dead)))
            source = source.remove_directives(dead)
        sources[path] = source

    graph = include_graph(sources)
    parents = parents_of(graph)
    common_users = closure(COMMON, parents)

    def has_common(path):
        if path in common_users:
            return True
        consumers = {p for p in closure(path, parents) if p.endswith('.c')}
        return bool(consumers) and consumers <= common_users

    remove = {}
    for path, targets in graph.items():
        if path in exclusions or COMPAT not in targets.values():
            continue
        words = sources[path].words
        if words - {'NULL'}:
            actions.append(Action(path, 'keep-compat', reason='uses ' + ', '.join(sorted(words - {'NULL'}))))
        elif words and not has_common(path):
            actions.append(Action(path, 'keep-compat', reason='NULL consumer has no common.h include path'))
        else:
            remove[path] = 'B' if words else 'A'

    # A header can supply compatibility types to a source that has no direct
    # include. Keep a provider for each such consumer, except for the spiral
    # effect, whose direct include is owned by this sweep.
    had_compat = closure(COMPAT, parents)
    if SPIRAL in sources and SPIRAL not in exclusions:
        needs_compat = any(UNKNOWN_TYPE.fullmatch(word) for word in sources[SPIRAL].words)
        if needs_compat and SPIRAL not in closure(COMPAT, parents_of(graph, remove)):
            source = sources[SPIRAL]
            anchor = max((end for _, end in source.includes), default=0)
            newline = source.newline
            directive = '#include "m2c_compat.h"' + newline
            if anchor and not source.text[:anchor].endswith('\n'):
                directive = newline + directive
            sources[SPIRAL] = Source(splice(source.text, [(anchor, anchor, directive)]))
            actions.append(Action(SPIRAL, 'add-compat', reason='M2C_UNK requires a direct include after the sweep'))

    dependencies = {p: set(targets.values()) for p, targets in graph.items()}
    has_compat = closure(COMPAT, parents_of(graph, remove))
    for path in sorted(had_compat):
        if path in (COMPAT, SPIRAL) or path in has_compat or not sources[path].words - {'NULL'}:
            continue
        providers = closure(path, dependencies) & remove.keys()
        if providers:
            provider = min(providers)
            del remove[provider]
            actions.append(Action(provider, 'keep-compat', reason=f'provides compat symbols to {path}'))
            has_compat = closure(COMPAT, parents_of(graph, remove))

    for path, kind in remove.items():
        spans = [span for span, target in graph[path].items() if target == COMPAT]
        sources[path] = sources[path].remove_directives(spans)
        actions.append(Action(path, f'remove-compat-{kind}', len(spans)))

    common = sources[COMMON]
    if not NULL_GUARD.search(common.code):
        anchor = COMMON_GUARD.search(common.code)
        if not anchor or 'NULL' in common.defines.values() or COMMON in exclusions:
            raise ValueError(f'cannot place guarded NULL in {COMMON}')
        guard = common.newline.join(('', '#ifndef NULL', '#define NULL 0', '#endif', ''))
        sources[COMMON] = Source(splice(common.text, [(anchor.end(), anchor.end(), guard)]))
        actions.append(Action(COMMON, 'add-null-home'))

    for path, source in sources.items():
        if path == COMMON or path in exclusions:
            continue
        guards = [m.span() for m in NULL_GUARD.finditer(source.code)]
        copies = [(start, end) for (start, end), name in source.defines.items()
                  if name == 'NULL' and NULL_DEFINE.fullmatch(source.code[start:end])
                  and not any(left <= start < right for left, right in guards)]
        if not guards and not copies:
            continue
        if path == COMPAT or has_common(path):
            sources[path] = source.remove_directives(guards + copies)
            actions.append(Action(path, 'remove-null-copy', len(guards) + len(copies)))
        else:
            actions.append(Action(path, 'keep-null', len(guards) + len(copies), 'no common.h include path'))

    changes = {p: source.text for p, source in sources.items() if source.text != original[p].text}
    return changes, sorted(actions, key=lambda action: (action.file, action.action, action.reason))


def read_sources(root):
    paths = sorted(path for top in ('src', 'include') for path in (root / top).rglob('*')
                   if path.suffix in ('.c', '.h') and path.is_file() and not path.is_symlink())
    return {
        path.relative_to(root).as_posix(): Source(path.read_bytes().decode('utf-8', 'surrogateescape'))
        for path in paths
    }


def read_exclusions(path, sources):
    if path is None:
        return {}
    lines = path.read_text(encoding='utf-8').splitlines()
    if not lines or lines[0] != 'file\treason':
        raise ValueError(f'{path}: expected file and reason columns')
    exclusions = {}
    for line in lines[1:]:
        file, separator, reason = line.partition('\t')
        if not separator or file not in sources or file in exclusions or not reason or '\t' in reason:
            raise ValueError(f'{path}: invalid exclusion for {file}')
        exclusions[file] = reason
    return exclusions


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument('--exclude-file', type=Path, help='TSV with file and reason columns for proof exclusions')
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--dry-run', action='store_true', help='print the action table without writing')
    mode.add_argument('--write', action='store_true', help='apply and print the same action table')
    args = parser.parse_args()
    try:
        sources = read_sources(args.root)
        changes, actions = plan(sources, read_exclusions(args.exclude_file, sources))
        if args.write:
            for path, text in changes.items():
                (args.root / path).write_bytes(text.encode('utf-8', 'surrogateescape'))
    except (OSError, ValueError) as error:
        parser.exit(1, f'{error}\n')
    print('file\taction\tcount\treason')
    for action in actions:
        print(action.file, action.action, action.count, action.reason, sep='\t')


if __name__ == '__main__':
    sys.exit(main())
