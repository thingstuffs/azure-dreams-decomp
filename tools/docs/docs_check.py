#!/usr/bin/env python3
"""Check the hand-written pages against the tree they describe. Reads tracked files only; no disc, build or network.

    python3 tools/docs/docs_check.py             # the pages a reader is sent to; exit 1 on any finding
    python3 docs_check.py --root DIR             # another checkout
    python3 docs_check.py --scope all            # also the working notes under tools/
    python3 docs_check.py --policy               # also list hand-typed counts and pages without a purpose line
    python3 docs_check.py --since REV            # say what each lost path or name is called now, from the changes since REV
    python3 docs_check.py PAGE ...               # only these pages

Findings (class, page:line, token, reason):
  link     a relative link or anchor does not resolve to a tracked file, heading or line
  label    a link whose text is one routine or record, to a source file that does not hold that name,
           or to a line far from every use of it
  path     a path in a code span or command that is not tracked, or whose cited lines are past the end of the file
  name     a routine, data or record name in a code span that no source, header, table or tool holds. A name of two words
           (player_level) may be a formula's own variable: it is checked when written as a call, or when it was a name at REV.
           Not reported: an old name the page itself explains (`old_name`, now `new_name`), and a word that a ledger row holds as
           the value of its kind, status, class or reason
  command  a script, make target or --option that does not exist (options are looked up in the script's text and the
           local modules it imports; nothing is run)
  orphan   a page that no other page links to
Generated pages (STATUS.md, the INDEX.md of each src folder) are read for pages they cite: a dead one is a link finding of
the generator when the generator still writes it, and else only the note "old", because the next landing writes the page.
Policy (listed with --policy, never part of the exit status):
  count    a count typed by hand outside a <!-- generated:NAME --> ... <!-- /generated --> block
  purpose  a page whose first paragraph is missing or longer than PURPOSE_WORDS words

An accepted old name or path stands in docs_check_allow.tsv beside this file: page glob, token glob, reason. A line that
allows nothing is itself a finding. Dated records (docs/evidence, docs/history, docs/landings) are never read.
"""
from __future__ import annotations

import argparse
from collections import namedtuple
from fnmatch import fnmatchcase
from pathlib import Path, PurePosixPath
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_links  # noqa: E402

Finding = namedtuple('Finding', 'kind page line token reason')
MAX_BYTES = 4 * 1024 * 1024
PURPOSE_WORDS = 60
LINE_SLACK = 40
TABLE_LIMIT = 512 * 1024
PART = 400
DATED = ('docs/evidence/', 'docs/history/', 'docs/landings/')
WORKING = ('tools/lanes/', 'tools/learnings/', 'tools/tu/', 'tools/maspsx/', 'work/', 'ledger/')
GENERATED = re.compile(r'^(STATUS\.md|src/[^/]+/INDEX\.md)$')
GENERATORS = {'STATUS.md': 'tools/status.py', 'INDEX.md': 'tools/gen_src_index.py'}
CITED = re.compile(r'(?<![\w/.-])((?:docs|link|tools)/[\w./-]+\.md|(?:README|CONTRIBUTING|NOTICE)\.md)\b')
EXT = r'(?:py|sh|c|h|inc|md|json|jsonl|tsv|csv|txt|yaml|yml|mk|ld|patch|s|S)'
SPAN = re.compile(r'(?<!`)`([^`\n]+)`(?!`)')
PATHISH = re.compile(r'^[\w.~*?{},\[\]+-]+(?:/[\w.~*?{},\[\]+-]*)*$')
CITE = re.compile(r'^(.*?\.' + EXT + r')[:#]L?(\d+(?:(?:-L?|,)\d+)*)$')
PLACEHOLDER = re.compile(r'<[^>]*>|\.\.\.|…|\$|X{2,}|N{2,}|YYYY|Xxx|(?:^|/)(?:[A-Z_]+|path|file|subsystem|container|module|feature)'
                         r'(?:/|$|\.(?!md))')
ADDRESS = re.compile(r'^(?:func|D)_[0-9A-F]{8}(?:_\w+)?$')
SNAKE = re.compile(r'^[a-z][a-z0-9]*(?:_[a-z0-9]+)+$')
PASCAL = re.compile(r'^(?:[A-Z][a-z0-9]+){2,}$')
IDENT = re.compile(r'[A-Za-z_]\w*')
COUNT = re.compile(r'(?<![\w.#/])(?:\d{1,3}(?:,\d{3})+|\d+(?:\.\d+)?%|\d{2,}(?= (?:C )?(?:files|functions|rows|images|routines|'
                   r'records|casts|unions|headers|modules|units|sites|placements|tests|names|types)\b))')
OLD_TOLD = re.compile(r'^[^`.]{0,20}\b(?:now|today|renamed to|became)\s+\[?`')
LEDGER_VALUE = re.compile(rb'"\w*(?:kind|status|class|reason)"\s*:\s*"(\w+)')
OPTION = re.compile(r'(?<![\w-])--[a-z][a-z0-9-]*')


def git(root, *args, text=None):
    done = subprocess.run(['git', '-C', str(root), *args], input=text, capture_output=True, text=True, errors='replace')
    if done.returncode > 1:
        raise SystemExit('git %s: %s' % (args[0], done.stderr.strip()))
    return done.stdout


def expand(token):
    """a{b,c}d -> abd, acd"""
    match = re.search(r'\{([^{}]*,[^{}]*)\}', token)
    if not match:
        return [token]
    return [t for part in match[1].split(',') for t in expand(token[:match.start()] + part.strip() + token[match.end():])]


class Tree:
    def __init__(self, root):
        self.root = Path(root).resolve()
        self.files = set(git(self.root, 'ls-files', '-z').split('\0')) - {''}
        self.dirs = set()
        for f in self.files:
            while '/' in f:
                f = f.rsplit('/', 1)[0]
                if f in self.dirs:
                    break
                self.dirs.add(f)
        self.names = {}
        for f in self.files:
            self.names.setdefault(f.rsplit('/', 1)[-1], []).append(f)
        self.dirnames = {d.rsplit('/', 1)[-1] for d in self.dirs}
        self.tops = {f.split('/', 1)[0] for f in self.files if '/' in f}
        self.lines = {}
        self.texts = {}
        ignore = self.root / '.gitignore'
        rules = ignore.read_text().split() if ignore.is_file() else []
        self.outputs = tuple(r.strip('/') for r in rules if r.startswith('/') or r.endswith('/'))
        self.make = self.text('Makefile') if 'Makefile' in self.files else ''
        if 'tools/build/mkbuild.py' in self.files:
            self.make += '\n' + self.text('tools/build/mkbuild.py')

    def text(self, name):
        if name not in self.texts:
            path = self.root / name
            ok = path.is_file() and path.stat().st_size <= MAX_BYTES
            self.texts[name] = path.read_text(encoding='utf-8', errors='replace') if ok else ''
        return self.texts[name]

    def long_text(self, name):
        path = self.root / name
        return path.read_text(encoding='utf-8', errors='replace') if path.is_file() else ''

    def count(self, name):
        if name not in self.lines:
            self.lines[name] = len(self.text(name).splitlines())
        return self.lines[name]

    def output(self, token):
        """A path the build or the user makes: ignored by git, so it cannot be looked up."""
        return any(fnmatchcase(token, o) or fnmatchcase(token, o + '/*') for o in self.outputs)

    def member(self, token):
        """tools/gate/linklist.binding: a name inside tools/gate/linklist.py"""
        stem, _, name = token.rpartition('.')
        return stem + '.py' in self.files and re.search(r'\b%s\b' % re.escape(name), self.text(stem + '.py'))

    def named_by_tool(self, path):
        return any(path in self.text(f) for f in self.files if f.startswith('tools/') and f.endswith('.py') and '/test' not in f)

    def resolve(self, token, page):
        """Tracked files or folders a token can mean: from the root, from the page's folder, or a bare name anywhere."""
        token = token.rstrip('/')
        base = str(PurePosixPath(page).parent)
        tries = [token] + ([] if base == '.' else [base + '/' + token])
        if token.startswith(('./', '../')):
            tries = [str(PurePosixPath(*_normal((base + '/' + token).split('/'))))]
        for t in tries:
            t = t[2:] if t.startswith('./') else t
            if t in self.files or t in self.dirs:
                return [t]
            if re.search(r'[*?\[]', t):
                hits = [f for f in self.files if fnmatchcase(f, t)] or [d for d in self.dirs if fnmatchcase(d, t)]
                if hits:
                    return hits
        if '/' not in token:
            if re.search(r'[*?\[]', token):
                return [f for n, fs in self.names.items() if fnmatchcase(n, token) for f in fs]
            return self.names.get(token, []) or ([token] if token in self.dirnames else [])
        tail = '/' + token  # shared/entity.h for include/shared/entity.h
        return [f for f in self.names.get(token.rsplit('/', 1)[-1], []) if f.endswith(tail)] \
            or [d for d in self.dirs if d.endswith(tail)]


def _normal(parts):
    out = []
    for part in parts:
        if part == '..' and out:
            out.pop()
        elif part not in ('.', ''):
            out.append(part)
    return out


def spans(text):
    """(line, token, fenced, generated) for each inline code span and each line of a fenced block."""
    fence, generated, plain = None, False, []
    for number, line in enumerate(text.splitlines(), 1):
        mark = re.match(r'^\s{0,3}(`{3,}|~{3,})(.*)', line)
        if mark and fence is None:
            fence = (mark[1], mark[2].strip().split(' ')[0].lower())
            continue
        if mark and mark[1][0] == fence[0][0] and len(mark[1]) >= len(fence[0]) and not mark[2].strip():
            fence = None
            continue
        if fence:
            if fence[1] in ('sh', 'bash', 'shell', 'console'):
                yield number, line.strip().removeprefix('$ '), True
            continue
        for match in SPAN.finditer(line):
            yield number, match[1].strip(), False


def commands(tree, page):
    """(line, words) of each python3/bash/make command, with continuation lines joined."""
    held, start = '', 0
    for number, token, fenced in spans(tree.text(page)):
        if fenced and token.endswith('\\'):
            start = start or number
            held += token[:-1] + ' '
            continue
        token, line = held + token, start or number
        held, start = '', 0
        for part in re.split(r'&&|\|\||[;|]', re.sub(r'\s#.*$', '', token)):
            words = part.split()
            while words and (re.fullmatch(r'[A-Z_]+=\S*', words[0]) or words[0] in ('nice', '-n', 'time', 'sudo', 'env')
                             or words[0].isdigit()):
                words.pop(0)
            if words and re.fullmatch(r'(?:\./)?tools/[\w/-]+\.(?:py|sh)', words[0]) and (fenced or len(words) > 1):
                words.insert(0, 'bash')
            if len(words) > 1 and (words[0] in ('python3', 'python', 'bash', 'sh', 'make')):
                yield line, words


def local_text(tree, script, depth=2):
    """The script's text and that of the tree's modules it imports or starts."""
    seen, queue, out = {script}, [(script, depth)], []
    while queue:
        name, left = queue.pop()
        text = tree.text(name)
        out.append(text)
        if not left:
            continue
        for module in set(re.findall(r'^\s*(?:from|import)\s+([\w.]+)', text, re.M)) | set(re.findall(r'([\w-]+)\.(?:py|sh)\b', text)):
            for f in tree.names.get(module.split('.')[-1] + '.py', []) + tree.names.get(module + '.sh', []):
                if f not in seen and f.startswith('tools/'):
                    seen.add(f)
                    queue.append((f, left - 1))
    return '\n'.join(out)


def check_commands(tree, page):
    for line, words in commands(tree, page):
        if words[0] == 'make':
            for word in words[1:]:
                if re.fullmatch(r'[a-z][a-z-]+', word) and not re.search(
                        r'(?m)(?:^|\bPHONY:.*\s)' + re.escape(word) + r'(?:\s[^=]*)?(?::|$|\s)', tree.make):
                    yield Finding('command', page, line, 'make ' + word, 'no such make target')
            continue
        args = words[1:]
        if args[0] == '-m':
            for module in args[1:]:
                if module.startswith('tools.') and module.replace('.', '/') + '.py' not in tree.files \
                        and module.replace('.', '/') not in tree.dirs:
                    yield Finding('command', page, line, module, 'no such module')
            continue
        if args[0].startswith('-'):
            continue
        script = args[0].strip('"\'')
        if PLACEHOLDER.search(script) or tree.output(script) or not re.search(r'\.(?:py|sh)$', script):
            continue
        found = tree.resolve(script, page)
        if not found:
            yield Finding('command', page, line, script, 'no such script')
            continue
        for option in OPTION.findall(' '.join(args[1:])):
            if option != '--help' and option not in tree.text(found[0]) and option not in local_text(tree, found[0]):
                yield Finding('command', page, line, script + ' ' + option, 'the script has no such option')


def check_paths(tree, page, bare):
    for line, token, fenced in spans(tree.text(page)):
        words = token.split() if fenced or ' ' in token else [token]
        if fenced and token.lstrip().startswith('#'):
            continue
        if words and re.fullmatch(r'python3?|bash|sh', words[0]) and len(words) > 1 and words[1].endswith(('.py', '.sh')):
            words = words[2:]  # the script itself is check_commands' business
        run = any(w.startswith('--') for w in words)
        for before, word in zip([''] + words, words):
            if run and before.startswith('--') and word.split('/')[0] not in tree.tops:
                continue  # the file an option of an example writes or reads
            word = word.strip('"\'(),;')
            cite = CITE.match(word)
            path, cited = (cite[1], cite[2]) if cite else (word, None)
            path = path.split('#')[0].rstrip('.,:')
            if not path or PLACEHOLDER.search(path) or not PATHISH.match(path) or path.startswith(('/', '~', '-', '*.')):
                continue
            first = path.removeprefix('./').split('/')[0]
            rooted = '/' in path and (first in tree.tops or first in ('.', '..'))
            named = re.search(r'\w\.' + EXT + '$', path)
            if not fenced and re.fullmatch(r'\w+/', path) and not tree.output(path[:-1]) and path[:-1] not in tree.dirnames:
                bare.append((page, line, path[:-1]))
                continue
            if not rooted and not (named and (not fenced or '/' in path)):
                continue
            for one in expand(path):
                if tree.output(one.removeprefix('./')):
                    continue
                hits = tree.resolve(one, page)
                if not hits and not rooted and not re.search(r'[*?\[]', one) and not ADDRESS.match(one.rsplit('/', 1)[-1].split('.')[0]):
                    bare.append((page, line, one.rsplit('/', 1)[-1]))  # an output or a retail string: a tool or source names it
                elif not hits and (tree.member(one) or one.startswith(('ledger/', 'config/')) and tree.named_by_tool(one)):
                    continue  # a table that a tool writes when it has something to write
                elif not hits:
                    yield Finding('path', page, line, one, 'not a tracked file or folder')
                elif cited and len(hits) == 1 and hits[0] in tree.files:
                    last = max(map(int, re.findall(r'\d+', cited)))
                    if last > tree.count(hits[0]):
                        yield Finding('path', page, line, word, 'the file has %d lines' % tree.count(hits[0]))


def candidate_names(tree, page, former=()):
    rows = tree.text(page).splitlines()
    for line, token, fenced in spans(tree.text(page)):
        if fenced or told_as_old(rows[line - 1], token):
            continue
        for word in ([token] if ' ' not in token else re.findall(r'(?<![\w./-])[A-Za-z_]\w*(?![\w./-])', token)):
            if '/' in token or re.search(r'\.' + EXT + '$', word) or PLACEHOLDER.search(word) or '*' in word.strip('*'):
                continue
            for part in IDENT.findall(re.sub(r'\(.*\)$', '', word)):
                if ADDRESS.match(part) or PASCAL.match(part) or SNAKE.match(part) and (
                        part.count('_') > 1 or part + '(' in token or part in former):
                    yield line, part


def told_as_old(row, token):
    """`token` is followed by what it is called now"""
    at = row.find('`' + token + '`')
    return at >= 0 and OLD_TOLD.match(row[at + len(token) + 2:].lstrip('(,')) is not None


def whole(word, data):
    """word stands in data as a whole word"""
    at = data.find(word)
    while at >= 0:
        end = at + len(word)
        if not (at and (data[at - 1:at].isalnum() or data[at - 1:at] == b'_')) \
                and not (data[end:end + 1].isalnum() or data[end:end + 1] == b'_'):
            return True
        at = data.find(word, at + 1)
    return False


def known(tree, words):
    """The words that source, headers, tables or tools hold as whole words. The outputs a tool writes count: it names them.

    Tests are left out (they name things on purpose that do not exist), and so are tables above TABLE_LIMIT bytes, which
    are written by tools and list routines by address. config/names.tsv counts by its address names and its current names, not
    by its evidence text, which may tell an old name.
    """
    def size(f):
        return (tree.root / f).stat().st_size if (tree.root / f).is_file() else MAX_BYTES + 1

    def read(files):
        return b'\n'.join((tree.root / f).read_bytes() for f in files if size(f) <= MAX_BYTES)

    def table(f):
        return f.startswith('config/') and f.endswith(('.py', '.sh', '.json', '.yaml', '.txt', '.tsv')) \
            and not f.startswith('config/link_graph/') and f != 'config/names.tsv'

    def tool(f):
        return f == 'Makefile' or f.startswith('tools/') and f.endswith(('.py', '.sh', '.json', '.yaml', '.txt', '.tsv')) \
            and '/test' not in f and not f.startswith('tools/docs/')

    def code(f):
        return f.endswith(('.c', '.h', '.inc'))
    left = set(words)
    left -= {w for w in left if any(w + ext in tree.names for ext in ('.c', '.h', '.py', '.json', '.md', '.tsv'))}
    if left and 'config/names.tsv' in tree.files:
        for row in tree.long_text('config/names.tsv').splitlines():
            cells = row.split('\t')[:3]
            left.difference_update(c for i, c in enumerate(cells) if i == 2 or ADDRESS.match(c))
    # Nearly every name stands in a header or a tool. The thousands of other files are read in parts, until no name is left.
    files = sorted(tree.files)
    pieces = [f for f in files if f.startswith('include/') and code(f)], [f for f in files if tool(f) and size(f) <= TABLE_LIMIT]
    source = [f for f in files if f.startswith('src/') and code(f)]
    cited = [f for f in source if f in tree.texts]
    for piece in pieces:
        if left:
            data = read(piece)
            left -= {w for w in left if whole(w.encode(), data)}
    for f in files if left else ():
        if re.fullmatch(r'ledger/[^/]+\.jsonl', f) and size(f) <= MAX_BYTES:
            data = (tree.root / f).read_bytes()
            if any(w.encode() in data for w in left):
                left -= {v.decode() for v in LEDGER_VALUE.findall(data)}
    rest = [f for f in source if f not in tree.texts] + [f for f in files if table(f)]
    for piece in [cited] + [rest[i:i + PART] for i in range(0, len(rest), PART)]:
        if not left:
            break
        data = read(f for f in piece if f.startswith('src/') or size(f) <= TABLE_LIMIT)
        left -= {w for w in left if whole(w.encode(), data)}
    return set(words) - left


def check_labels(tree, page):
    text = tree.text(page)
    for match in re.finditer(r'\[([^\]]+)\]\(([^)\s#]+\.(?:c|h|inc))(?:#L(\d+)(?:-L\d+)?)?\)', text):
        names = re.findall(r'`(\w+)(?:\(\))?`', match[1]) or re.findall(r'^(\w+)$', match[1])
        hits = tree.resolve(match[2] if match[2].startswith('.') else './' + match[2], page)
        if len(hits) != 1:
            continue  # a dead link is reported as such
        line = text.count('\n', 0, match.start()) + 1
        for name in names:
            if not (ADDRESS.match(name) or SNAKE.match(name) or PASCAL.match(name)):
                continue
            uses = [n for n, row in enumerate(tree.text(hits[0]).splitlines(), 1) if re.search(r'\b%s\b' % name, row)]
            if not uses:
                if hits[0].rsplit('/', 1)[-1].split('.')[0] != name:
                    yield Finding('label', page, line, name, 'not in ' + hits[0])
            elif match[3] and min(abs(int(match[3]) - n) for n in uses) > LINE_SLACK:
                nearest = min(uses, key=lambda n: abs(int(match[3]) - n))
                yield Finding('label', page, line, name, '%s#L%s: nearest use is line %d' % (hits[0], match[3], nearest))


class Changes:
    """What moved and what was renamed since a revision: git's own renames, and config/names.tsv at both ends by address."""
    def __init__(self, tree, rev):
        self.paths, self.names, self.former = {}, {}, set()
        if not rev:
            return
        out = git(tree.root, '-c', 'diff.renameLimit=20000', 'diff', '-M', '--diff-filter=R', '--name-status', '-z', rev, 'HEAD',
                  '--', 'src', 'include', 'tools', 'docs').split('\0')
        self.paths = {out[i + 1]: out[i + 2] for i in range(0, len(out) - 2, 3)}

        def table(text):
            rows = {}
            for row in text.splitlines():
                cells = row.split('\t')
                if len(cells) > 3 and not row.startswith('#'):
                    rows.setdefault((cells[0], cells[1]), set()).add(cells[2])
            return rows
        old = table(git(tree.root, 'show', rev + ':config/names.tsv'))
        new = table(tree.long_text('config/names.tsv'))
        self.former = {n for names in old.values() for n in names}
        for key, names in old.items():
            gone, come = names - new.get(key, set()), new.get(key, set()) - names
            if len(gone) == 1 and len(come) == 1:
                self.names.setdefault(gone.pop(), set()).add(come.pop())
        self.names = {k: v.pop() for k, v in self.names.items() if len(v) == 1}

    def now(self, finding, tree):
        if finding.kind == 'link':
            full = '/'.join(_normal((str(PurePosixPath(finding.page).parent) + '/' + finding.token.split('#')[0]).split('/')))
            return self.paths.get(full, '')
        return self.paths.get(finding.token) or self.names.get(finding.token, '')


def policy(tree, page):
    text = tree.text(page)
    generated = fence = False
    for number, line in enumerate(text.splitlines(), 1):
        if line.lstrip().startswith('```'):
            fence = not fence
        elif re.match(r'\s*<!-- generated:', line):
            generated = True
        elif re.match(r'\s*<!-- /generated', line):
            generated = False
        elif not generated and not fence:
            for match in COUNT.finditer(line):
                yield Finding('count', page, number, match[0], 'a count typed by hand')
    paragraphs = [p for p in re.split(r'\n\s*\n', text) if p.strip() and not re.match(r'\s*(#|<|---)', p)]
    if not paragraphs or not re.match(r'\s*[A-Za-z`*\[>]', paragraphs[0]) or len(paragraphs[0].split()) > PURPOSE_WORDS:
        yield Finding('purpose', page, 1, '', 'no short opening paragraph that says what the page is for')


def pages(tree, scope):
    for f in sorted(tree.files):
        if f.endswith('.md') and not GENERATED.match(f) and not f.startswith(DATED):
            if scope == 'all' or not f.startswith(WORKING):
                yield f


def check_generated(tree):
    """(findings, notes) for the pages that tools write. A page that is gone but still cited is an error of the generator
    when its text still has the name; otherwise the page is only older than the generator and the next landing writes it."""
    found, notes = [], []
    for generator in sorted(set(GENERATORS.values()) & set(tree.files)):
        for line, row in enumerate(tree.text(generator).splitlines(), 1):
            found += [Finding('link', generator, line, cited, 'the generator writes the name of a page that is not there')
                      for cited in dict.fromkeys(CITED.findall(row)) if cited not in tree.files and not GENERATED.match(cited)]
    wrong = {(f.page, f.token) for f in found}
    for page in sorted(f for f in tree.files if GENERATED.match(f)):
        generator, seen = GENERATORS[page.rsplit('/', 1)[-1]], set()
        for line, row in enumerate(tree.text(page).splitlines(), 1):
            for cited in CITED.findall(row):
                if cited not in tree.files and cited not in seen and (generator, cited) not in wrong:
                    notes.append(Finding('old', page, line, cited, 'the page is older than its generator; the landing writes it again'))
                seen.add(cited)
    return found, notes


def run(root, names=(), scope='public', allow=None, with_policy=False, since=None):
    tree = Tree(root)
    changes = Changes(tree, since)
    chosen = list(names) or list(pages(tree, scope))
    linked, found, words = set(), [], []
    everything = [f for f in tree.files if f.endswith('.md') and not f.startswith(DATED) and not f.startswith('src/')]
    for page in everything:
        for _, target in check_links.links(tree.text(page)):
            if '://' not in target and target.split('#')[0]:
                full = str(PurePosixPath(*_normal((str(PurePosixPath(page).parent) + '/' + target.split('#')[0]).split('/'))))
                if full != page:
                    linked.add(full)
    _, problems = check_links.check(tree.root, [tree.root / p for p in chosen])
    found += [Finding('link', p.path, p.line, p.target, p.reason) for p in problems]
    for page in chosen:
        for line, target in check_links.links(tree.text(page)):
            if '://' in target or target.startswith(('#', 'mailto:', 'unresolved')) or not target.split('#')[0]:
                continue
            full = str(PurePosixPath(*(_normal((str(PurePosixPath(page).parent) + '/' + target.split('#')[0]).split('/')) or ['.'])))
            if (tree.root / full).exists() and full not in tree.files and full not in tree.dirs and full != '.':
                found.append(Finding('link', page, line, target, 'the target is not tracked'))
        found += check_commands(tree, page)
        found += check_paths(tree, page, words)
        found += check_labels(tree, page)
        words += [(page, line, word) for line, word in candidate_names(tree, page, changes.former)]
        parent = str(PurePosixPath(page).parent)
        if page not in linked and page not in ('README.md', 'CONTRIBUTING.md') \
                and not (page.endswith('/README.md') and parent in linked):
            found.append(Finding('orphan', page, 1, page, 'no page links to it'))
    written, older = check_generated(tree) if not names else ([], [])
    found += written
    held = known(tree, {w for _, _, w in words})
    found += [Finding('name', page, line, w, 'not tracked, and no tool or source names it' if '.' in w else 'in no source, header, table or tool') for page, line, w in words if w not in held]
    kept, used = [], set()
    for finding in dict.fromkeys(found):
        for i, (page, token, _) in enumerate(allow or ()):
            if fnmatchcase(finding.page, page) and fnmatchcase(finding.token, token):
                used.add(i)
                break
        else:
            kept.append(finding)
    if not names and scope == 'public':
        kept += [Finding('allow', 'docs_check_allow.tsv', i + 1, row[0] + ' ' + row[1], 'this line allows nothing: take it out')
                 for i, row in enumerate(allow or ()) if i not in used]
    notes = older + ([n for page in chosen for n in policy(tree, page)] if with_policy else [])
    if since:
        kept = [f._replace(reason=f.reason + ('; now ' + changes.now(f, tree) if changes.now(f, tree) else '')) for f in kept]
    return chosen, kept, notes


def read_allow(path):
    if not path.is_file():
        return []
    rows = [tuple(line.split('\t')) for line in path.read_text().splitlines() if line.strip() and not line.startswith('#')]
    for row in rows:
        if len(row) != 3 or not row[2].strip():
            raise SystemExit('%s: a line needs page glob, token glob and reason: %r' % (path.name, row))
    return rows


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--root', type=Path, default=Path('.'))
    parser.add_argument('--scope', choices=('public', 'all'), default='public')
    parser.add_argument('--policy', action='store_true')
    parser.add_argument('--since', metavar='REV')
    parser.add_argument('--allow', type=Path, default=Path(__file__).resolve().with_name('docs_check_allow.tsv'))
    parser.add_argument('pages', nargs='*')
    args = parser.parse_args(argv)
    chosen, found, notes = run(args.root, args.pages, args.scope, read_allow(args.allow), args.policy, args.since)
    for f in sorted(found + notes, key=lambda f: (f.page, f.line, f.kind)):
        print('%s\t%s:%d\t%s\t%s' % (f.kind, f.page, f.line, f.token, f.reason))
    kinds = {}
    for f in found + notes:
        kinds[f.kind] = kinds.get(f.kind, 0) + 1
    print('%d pages; %d findings%s' % (len(chosen), len(found), ''.join('; %s %d' % k for k in sorted(kinds.items()))))
    return int(bool(found))


if __name__ == '__main__':
    raise SystemExit(main())
