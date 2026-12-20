"""Header folds for the homing sweep (home_sweep.py fold): one header per commit.

A header folds when
  * it is not under a frozen dir (include/modules, include/sdk, include/shared, include/records) and no config file
    names it (module interfaces, link lists);
  * exactly one file includes it, and that file is a .c (a header that another header includes is an interface);
  * its body is the include guard, `#include` lines, the generated provenance comment (`/* Contracts owned by
    ... */`) and routine/data declarations only: no typedef, record, macro, other comment or conditional;
  * every declared name has one C definition, all in one source folder, whose folder header T exists, is not the
    header itself and is not frozen;
  * every `#include` of the header other than "common.h" is already in T's closure (the declarations' types stay
    visible without adding includes to T);
  * T declares none of the names with a different spelling (an equal spelling is dropped, not repeated).
Then the declarations are appended to T before its final `#endif`, the includer's `#include` line switches to T
(or goes, if the includer already reaches T), and the header is deleted.  Records shared across folders never
move (they are not declarations).  Byte identity of the includer and of T's consumers decides (home_sweep prove).
"""
from __future__ import annotations

import collections
import json
import os
import re
import subprocess
from pathlib import Path

import cscan
import model
from plan import header_for, include_token

FROZEN_DIRS = ('include/modules/', 'include/sdk/', 'include/shared/', 'include/records/')
PROVENANCE = re.compile(r'^/\* Contracts owned by [^*]*\*/$')


def _norm(text):
    return ' '.join(cscan.tokens(cscan.mask(text)))


class Folds:
    def __init__(self, root):
        self.root = Path(root).resolve()
        self.corpus = model.Corpus(self.root)
        self.includers = collections.defaultdict(set)
        for rel in self.corpus.c_files + self.corpus.h_files:
            for target in self.corpus.includes(rel):
                self.includers[target].add(rel)
        self.defs = collections.defaultdict(set)
        for rel in self.corpus.c_files:
            for item in self.corpus.scan(rel).items:
                if 'static' in item.storage or 'typedef' in item.storage:
                    continue
                if item.kind == 'def':
                    for d in item.decls:
                        self.defs[d.name].add(rel)
                elif item.kind == 'decl' and 'extern' not in item.storage and item.cond_depth == 0:
                    for d in item.decls:
                        if d.name and not d.is_function:
                            self.defs[d.name].add(rel)
        cfg = []
        for d, _, fn in os.walk(self.root / 'config'):
            for f in fn:
                p = Path(d) / f
                if p.suffix in ('.json', '.tsv', '.txt', '.yaml') and p.stat().st_size < 8 << 20:
                    cfg.append(p.read_text(errors='replace'))
        self.config_text = '\n'.join(cfg)

    def candidate(self, h):
        """(None, reason) or (plan dict, '')."""
        if h.startswith(FROZEN_DIRS):
            return None, 'frozen dir'
        inc = self.includers.get(h, set())
        if len(inc) != 1:
            return None, '%d includers' % len(inc)
        includer = next(iter(inc))
        if not includer.endswith('.c'):
            return None, 'included by a header'
        if include_token(h) in self.config_text or h in self.config_text:
            return None, 'named in config'
        scan = self.corpus.scan(h)
        text = scan.text
        if '/*' in text or '//' in text:
            comments = re.findall(r'/\*.*?\*/|//[^\n]*', text, re.S)
            if any(not PROVENANCE.match(c) for c in comments):
                return None, 'carries a comment'
        kinds = collections.Counter(d.kind for d in scan.directives)
        if kinds.get('define', 0) != 1 or kinds.get('ifndef', 0) != 1 or kinds.get('endif', 0) != 1 \
                or set(kinds) - {'define', 'ifndef', 'endif', 'include'}:
            return None, 'directives other than guard and includes'
        decls = []
        for item in scan.items:
            if item.kind != 'decl' or 'typedef' in item.storage or item.has_body_braces or item.cond_depth != 1:
                return None, 'carries something other than declarations'
            if len(item.decls) != 1 or item.decls[0].complex or not item.decls[0].name:
                return None, 'compound declaration'
            if not item.decls[0].is_function and 'extern' not in item.storage:
                return None, 'object definition'
            decls.append(item)
        if not decls:
            return None, 'no declarations'
        homes, folders = set(), set()
        for item in decls:
            name = item.decls[0].name
            where = self.defs.get(name, set())
            if len(where) != 1:
                return None, '%s has %d definitions' % (name, len(where))
            path = next(iter(where))
            folders.add(os.path.dirname(path))
            homes.add(header_for(path))
        if len(homes) != 1:
            return None, 'definitions in several folders'
        target = homes.pop()
        if target == h or target.startswith(FROZEN_DIRS) or target not in self.corpus.h_files:
            return None, 'no folder header (%s)' % target
        closure = set(self.corpus.closure(target))
        for dep in self.corpus.includes(h):
            if dep != 'include/common.h' and dep not in closure:
                return None, 'type include %s not in %s' % (dep, target)
        tscan = self.corpus.scan(target)
        present = {}
        for item in tscan.items:
            for d in item.decls:
                if d.name:
                    present.setdefault(d.name, []).append(_norm(item.text))
        append = []
        for item in decls:
            name = item.decls[0].name
            if name in present:
                if any(p != _norm(item.text) for p in present[name]):
                    return None, '%s declared differently in %s' % (name, target)
                continue
            append.append(item.text.strip())
        return dict(header=h, includer=includer, target=target, names=[i.decls[0].name for i in decls],
                    append=append, folder=folders.pop()), ''

    def render(self, plan):
        t = self.corpus.text(plan['target'])
        out = {}
        if plan['append']:
            at = t.rfind('#endif')
            block = ''.join(line + '\n' for line in plan['append']) + '\n'
            out[plan['target']] = t[:at] + block + t[at:]
        inc = plan['includer']
        it = self.corpus.text(inc)
        scan = self.corpus.scan(inc)
        reach = plan['target'] in set(self.corpus.closure(inc))
        for d in scan.directives:
            if d.kind == 'include' and d.arg.startswith('"') and \
                    self.corpus.resolve_include(inc, d.arg.split('"')[1]) == plan['header']:
                repl = '' if reach else '#include "%s"\n' % include_token(plan['target'])
                it = it[:d.start] + repl + it[d.end:]
                break
        out[inc] = it
        return out


def git(root, *args):
    return subprocess.run(['git', '-c', 'user.name=r', '-c', 'user.email=r@invalid', *args], cwd=root,
                          check=True, capture_output=True, text=True).stdout.strip()


def run(args):
    import fnmatch
    import home_sweep as H
    root = Path(args.root).resolve()
    out = Path(args.out)
    if args.apply:
        H.require_clean(root, args.expect_head)
    layout = H.Layout(root)
    exclude = H.read_exclude(args.exclude_files, layout)
    folds = Folds(root)
    rows, plans = [], []
    for h in folds.corpus.h_files:
        if len(folds.includers.get(h, ())) != 1:
            continue
        plan, why = folds.candidate(h)
        if plan is None:
            rows.append(dict(header=h, status='keep', reason=why))
            continue
        touched = {plan['header'], plan['includer'], plan['target']}
        if not H.window_match(args.only_folders, plan['folder']):
            rows.append(dict(header=h, status='outside_window', reason='', target=plan['target'],
                             includer=plan['includer']))
            continue
        if touched & exclude:
            rows.append(dict(header=h, status='excluded', reason='touches an excluded file'))
            continue
        plans.append(plan)
    applied = []
    if args.apply:
        base = git(root, 'rev-parse', 'HEAD')
        for plan in plans[:args.max_headers]:
            folds = Folds(root)          # re-read the tree after each commit
            fresh, why = folds.candidate(plan['header'])
            if fresh is None:
                rows.append(dict(header=plan['header'], status='keep', reason='after earlier folds: ' + why))
                continue
            for rel, text in folds.render(fresh).items():
                (root / rel).write_bytes(text.encode('utf-8', 'surrogateescape'))
            git(root, 'rm', '-q', '--', fresh['header'])
            git(root, 'add', '--', fresh['includer'], *([fresh['target']] if fresh['append'] else []))
            git(root, 'commit', '-q', '-m', 'fold %s into %s\n\n%d declaration(s); its one includer %s.' % (
                fresh['header'], fresh['target'], len(fresh['names']), fresh['includer']))
            sha = git(root, 'rev-parse', 'HEAD')
            applied.append(dict(name='fold:' + fresh['header'], commit=sha,
                                files=' '.join(sorted({fresh['header'], fresh['includer'], fresh['target']})),
                                depends='', note=''))
            rows.append(dict(header=fresh['header'], status='applied', target=fresh['target'],
                             includer=fresh['includer'], names=' '.join(fresh['names']), commit=sha))
        if applied and H.refresh_inline(root, base):
            git(root, 'add', '--', H.INLINE_LEDGER)
            git(root, 'commit', '-q', '-m', 'home sweep: refresh layout_inline after %d folds' % len(applied))
    else:
        for plan in plans:
            rows.append(dict(header=plan['header'], status='plan', target=plan['target'], includer=plan['includer'],
                             names=' '.join(plan['names'])))
    H.write_tsv(out / 'folds.tsv', ('header', 'status', 'reason', 'target', 'includer', 'names', 'commit'), rows)
    if applied:
        prev = H.read_tsv_gz(out / 'commits.tsv') if (out / 'commits.tsv').is_file() else []
        H.write_tsv(out / 'commits.tsv', ('name', 'commit', 'files', 'depends', 'note'), prev + applied)
    print(json.dumps(dict(collections.Counter(r['status'] for r in rows))))
    return 0
