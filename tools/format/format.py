#!/usr/bin/env python3
"""Lay out the C files of src and include in one way.

  format.py [FILES...] [--root DIR]           rewrite the files (default: all of src and include)
  format.py [FILES...] [--root DIR] --check   name the files that would change; exit 1 if there are any

clang-format does the whole layout, with clang-format.yaml beside this file (no .clang-format at the top: an editor that
lays out a file by itself would undo what this program keeps).  This program only chooses the lines it may touch and their width:
  0. an operator that begins a line goes to the end of the line before;
  1. every line, keeping the line breaks that the text has;
  2. again with a width of WIDTH, but only statements whose code is wider, or whose expression step 1 has broken in a new place;
  3. rows of data and enumerators keep their lines when step 1 would put them on other lines, so no table needs a mark.
The code of macro bodies and the text of comments stay as they are.  A file is written only when its tokens are the same as before.

What the comparison of tokens cannot see:
  - white space in an argument that a macro turns into a string (# in its body), and the value of __LINE__: a file that uses
    either is refused as soon as its layout would change;
  - a comment of a macro that comes to stand behind a statement: refused as well, move the comment by hand;
  - trigraphs, which are read as the characters that are written.  The tree has none.
"""
import argparse, difflib, os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

WIDTH, VERSION, PASSES = 120, '18.1.8', 6
RULES = Path(__file__).resolve().parent/'clang-format.yaml'
SPLICE = re.compile(r'\\[ \t\r]*\n')                          # C takes it out before it reads a token: a\<end of line>b is ab
HEADER = re.compile(r'<[^>\n]*>')                             # the name in #include <...> is one text
TOKEN = re.compile(r'''/\*.*?\*/|//[^\n]*|(?:u8|[LuU])?"(?:\\.|[^"\\\n])*"|(?:u8|[LuU])?'(?:\\.|[^'\\\n])*'|\.?\d(?:[eEpP][+-]|[\w.])*|[A-Za-z_$]\w*'''
                   r'''|%:%:|%:|<:|:>|<%|%>|\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\#\#|\n|[ \t\r\f]+|.''', re.S)


def tokens(text):
    """The tokens; a directive also keeps its end and whether white space follows each token, because a macro can turn its text into a string"""
    out, directive, start, space = [], False, True, False
    text, at, words = SPLICE.sub('', text), 0, 0             # words: the tokens since the # of a directive
    while at < len(text):
        m = HEADER.match(text, at) if directive and words == 1 and named.startswith('include') else None
        m = m or TOKEN.match(text, at)
        t, at = m[0], m.end()
        if t == '\n':
            if directive:
                out.append(t)
            directive, start, space = False, True, False
        elif t.isspace():
            space = True
        else:
            if directive and not t.startswith(('/*', '//')):
                named, words = t, words + 1
            if start and t in ('#', '%:'):
                directive, named, words = True, '', 0
            elif directive and space:
                out.append(' ')
            start = start and t.startswith('/*')
            space = False
            out.append(re.sub(r'[ \t]*\n[ \t]*', '\n', t) if t.startswith('/*') else t)
    return out


def layout(program, text, lines=None, width=0):
    """text as clang-format lays it out; lines: [(first, last)] counted from 1, None for all"""
    if lines is not None and not lines:
        return text
    config = RULES.read_text().replace('ColumnLimit: 0', 'ColumnLimit: %d' % width)
    call = [program, '--assume-filename=x.c', '--style=' + inline(config)] + ['--lines=%d:%d' % r for r in lines or ()]
    return subprocess.run(call, input=text.encode('utf-8', 'surrogateescape'), capture_output=True, check=True).stdout.decode('utf-8', 'surrogateescape')


def inline(config):
    out, inner = [], None
    for line in config.splitlines():
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        if line.startswith(' '):
            inner.append(line.strip())
        elif line.endswith(':'):
            inner = []
            out.append((line, inner))
        else:
            out.append((line, None))
    return '{' + ', '.join(k if v is None else '%s {%s}' % (k, ', '.join(v)) for k, v in out) + '}'


def blank_comments(text):
    return re.sub(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"', lambda m: re.sub(r'[^\n]', ' ' if m[0][0] == '/' else 'x', m[0]), text, flags=re.S)


OPERATOR = re.compile(r'(\s*)(&&|\|\||==|!=|<<|>>|<=|>=|[|^/%<>]|[-+*&])(?=[ \t]) *(?=\S)')
WORDS = 'return|else|do|case|goto|break|continue|default|sizeof'


def operators_last(text):
    """An operator that begins a line goes to the end of the line before, so the break can stay: clang-format joins the lines otherwise"""
    lines, code, depth = text.split('\n'), blank_comments(text).split('\n'), 0
    for i, line in enumerate(code):
        m = OPERATOR.match(line)
        if m and i and lines[i - 1].rstrip() and not lines[i - 1].rstrip().endswith(('*/', '\\')) and not lines[i].rstrip().endswith('\\'):
            before = code[i - 1].rstrip()
            if re.search(r'[\w)\]"x]$', before) and not re.search(r'\b(%s)$' % WORDS, before) and not before.lstrip().startswith('#') \
                    and (depth > 0 or not before.endswith(')') or len(m[2]) > 1 or m[2] in '|^/%<>'):
                lines[i - 1] = lines[i - 1].rstrip() + ' ' + m[2]
                lines[i] = m[1] + lines[i][m.end():]
        depth = 0 if re.match(r'[^\s]', line) else max(0, depth + line.count('(') - line.count(')'))
    return '\n'.join(lines)


def tables(text):
    """[(first, last)] of the lines of initializers in braces and of enumerator lists"""
    code, out = blank_comments(text), []
    for m in re.finditer(r'(?:=|\benum\b(?:[ \t]+\w+)?)\s*\{', code):
        depth = 0
        for i in range(m.end() - 1, len(code)):
            depth += {'{': 1, '}': -1}.get(code[i], 0)
            if not depth:
                break
        end = code.find(';', i)
        out.append((code.count('\n', 0, m.start()) + 1, code.count('\n', 0, end if end >= 0 else i) + 1))
    return out


def others(count, held):
    """the lines 1 to count without the ranges held"""
    out, at = [], 1
    for a, b in sorted(held):
        if a > at:
            out.append((at, a - 1))
        at = max(at, b + 1)
    return out + ([(at, count)] if at <= count else [])


def changes(old, new):
    a, b = old.split('\n'), new.split('\n')
    return [(i, j, k, l, a[i:j], b[k:l]) for t, i, j, k, l in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes() if t != 'equal']


def one_file(program, text, first=None):
    for _ in range(PASSES):
        before = text
        step = first if first is not None else layout(program, text)
        first = None
        moved = [c for c in changes(text, step) if [s.split() for s in c[4]] != [s.split() for s in c[5]] and [re.sub(r'\s', '', s) for s in c[4]] != [re.sub(r'\s', '', s) for s in c[5]]]
        held = [t for t in tables(text) if any(c[0] + 1 <= t[1] and c[1] >= t[0] for c in moved)]
        if held:
            step = layout(program, text, others(text.count('\n') + 1, held))
        wide = [(n, n) for n, s in enumerate(blank_comments(step).split('\n'), 1) if len(s.rstrip()) > WIDTH]
        wide += [(k + 1, l) for i, j, k, l, o, n in changes(text, step)
                 if l - k > j - i and any(not s.rstrip().endswith((';', '{', '}', ':', ',', '\\', '*/')) and s.strip() for s in n[:-1])]
        held = [t for t in tables(step)]
        wide = sorted({r for r in wide if not any(r[0] <= t[1] and r[1] >= t[0] for t in held)})
        text = layout(program, step, wide, WIDTH)
        if text == before:
            break
    else:
        return text, 'does not settle'
    return text, None


MACRO = re.compile(r'^[ \t]*(?:#|%:)[ \t]*define[ \t]+(\w+)(?:\(([^)]*)\))?(.*)', re.M)


def joined(text):
    """text without comments, with the lines of each directive joined"""
    return re.sub(r'/\*.*?\*/', ' ', SPLICE.sub('', text), flags=re.S)


def line_readers(texts):
    """The macros whose value depends on the layout of their call: # before a parameter, __LINE__, or a call of such a macro"""
    macros = [(m[1], m[2], re.sub(r'"(?:\\.|[^"\\])*"', '""', m[3]).replace('%:', '#')) for t in texts if '#' in t or '%:' in t for m in MACRO.finditer(joined(t))]
    found = {'__LINE__'} | {n for n, args, body in macros if args is not None and re.search(r'(?<!#)#(?!#)', body)}
    while True:
        more = {n for n, _, body in macros if n not in found and not found.isdisjoint(re.findall(r'\w+', body))}
        if not more:
            return found
        found |= more


def reads_layout(text, readers):
    """the first of the readers that text uses, apart from where it defines them"""
    text = joined(text)                                      # a name can be split over two lines
    if not any(n in text for n in readers):
        return None
    return next((w for w in re.findall(r'\w+', re.sub(r'"(?:\\.|[^"\\\n])*"', '""', MACRO.sub('', text))) if w in readers), None)


def lone_comments(text):
    """for each comment that begins in a line of a macro: does it stand alone on its lines?"""
    out = []
    for m in re.finditer(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"|//[^\n]*', text, re.S):
        if m[0][0] == '"':
            continue
        a, b = text.rfind('\n', 0, m.start()) + 1, text.find('\n', m.end())
        before, after = text[a:m.start()], text[m.end():b if b >= 0 else len(text)]
        if text[:max(0, a - 1)].rstrip(' \t').endswith('\\') and a:
            out.append(not before.strip() and not after.strip(' \t\r\\'))
        else:
            out.append(None)
    return out


def joins_a_line(old, new):
    return any(a and not b for a, b in zip(lone_comments(old), lone_comments(new)))


def version(program):
    """the version that the program tells; None when it cannot be run or fails"""
    try:
        r = subprocess.run([program, '--version'], capture_output=True, text=True)
    except OSError:
        return None
    told = re.findall(r'\bversion[ \t]+(\S+)', r.stdout)
    return told[0] if r.returncode == 0 and len(told) == 1 else None


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('files', nargs='*')
    p.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[2])
    p.add_argument('--check', action='store_true')
    p.add_argument('--jobs', type=int, default=4)
    p.add_argument('--program', help='clang-format; default: that of .venv, else the one in PATH')
    o = p.parse_args()
    own = o.root/'.venv/bin/clang-format'
    o.program = o.program or (str(own.resolve()) if own.exists() else shutil.which('clang-format'))
    if not o.program or version(o.program) != VERSION:
        print('needs clang-format %s (python package clang-format==%s)' % (VERSION, VERSION), file=sys.stderr)
        return 2
    root = o.root.resolve()
    names = o.files or sorted(str(f.relative_to(root)) for d in ('src', 'include') for f in (root/d).rglob('*.[ch]'))
    texts = {n: (root/n).read_bytes().decode('utf-8', 'surrogateescape') for n in names}
    ready = {n: operators_last(t) for n, t in texts.items()}
    with tempfile.TemporaryDirectory(dir='/dev/shm' if os.path.isdir('/dev/shm') else None) as d, ThreadPoolExecutor(o.jobs) as pool:
        d = Path(d)                                             # step 1 for all files together, which takes a tenth of the time
        shutil.copy(RULES, d/'.clang-format')
        for i, n in enumerate(names):
            (d/('%d.%s' % (i, n[-1]))).write_bytes(ready[n].encode('utf-8', 'surrogateescape'))
        parts = [['%d.%s' % (i, names[i][-1]) for i in range(k, len(names), 64)] for k in range(min(64, len(names)))]
        list(pool.map(lambda part: subprocess.run([o.program, '-i', '--style=file', *part], cwd=d, check=True), parts))
        first = {n: (d/('%d.%s' % (i, n[-1]))).read_bytes().decode('utf-8', 'surrogateescape') for i, n in enumerate(names)}
        todo = [n for n in names if first[n] != texts[n] or ready[n] != texts[n] or any(len(s.rstrip()) > WIDTH for s in blank_comments(texts[n]).split('\n'))]
        done = dict(zip(todo, pool.map(lambda n: one_file(o.program, ready[n], first[n]), todo)))
    readers = line_readers(texts.values() if not o.files else [f.read_bytes().decode('utf-8', 'surrogateescape') for d in ('src', 'include') for f in (root/d).rglob('*.[ch]')])
    bad, changed = 0, 0
    for n, (text, trouble) in done.items():
        if text != texts[n] and not trouble:
            reader = reads_layout(texts[n], readers)
            trouble = 'other tokens' if tokens(text) != tokens(texts[n]) else 'a comment of a macro would join another line: move it by hand' if joins_a_line(texts[n], text) \
                else reader and 'uses %s, whose value can depend on the layout: lay it out by hand' % reader
        if trouble:
            bad += 1
            print('%s: %s; not written' % (n, trouble))
        elif text != texts[n]:
            changed += 1
            if o.check:
                print(n)
            else:
                (root/n).write_bytes(text.encode('utf-8', 'surrogateescape'))
    print('%d files, %d %s, %d refused' % (len(names), changed, 'would change' if o.check else 'changed', bad))
    return 1 if bad or (o.check and changed) else 0


if __name__ == '__main__':
    sys.exit(main())
