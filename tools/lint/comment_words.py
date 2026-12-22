#!/usr/bin/env python3
"""Comments speak to a reader of the C: this check finds words that only make sense beside a listing or a tool.

usage: comment_words.py [--root DIR] [--base REV] [--strict] [--tsv FILE]     the comments of src/ and include/
       comment_words.py --patch FILE|- [--root DIR]                           the comments a patch adds

With --base (or --patch) a comment is new when the base tree has no comment with the same text; new comments that
hold a listed word fail (exit 1).  Existing ones are counted, and fail only with --strict (use it once the tree is clean).

What to write instead: say what the code does, or why it is written in an unusual way, in words for someone who sees
only the C: "the sum is written in this order because the original does it so", "copying the members one by one does
not match".  An instruction, a register, an address in the executable, a tool, a path or a search record says nothing
to that reader.  BYTES, BUG, UNION, PAD and NOTE stay the only labels.
"""
import argparse, bisect, collections, os, re, subprocess, sys

REG = r'(?:v[01]|a[0-3]|t[0-9]|s[0-8]|k[01]|gp|sp|fp|ra|at|zero)'
MNEMONIC = ('lui lw lh lhu lb lbu sw sh sb lwl lwr swl swr addiu addu subu andi ori xori sll srl sra sllv srlv srav slt slti '
            'sltu sltiu beq bne beqz bnez blez bgtz bltz bgez bgezal bltzal jal jr jalr mfhi mflo mthi mtlo mult multu divu '
            'mfc0 mtc0 mfc2 mtc2 lwc2 swc2 cfc2 ctc2 negu nop').split()
SHARED = 'move li la and or xor div j b break syscall'.split()     # also words of English or C: only with an operand
WORDS = [(k, re.compile(p)) for k, p in [
    ('listing', r'(?<![\w.])(?:' + '|'.join(MNEMONIC + SHARED) + r')\s+(?:(?!at|zero|ra|sp)' + REG + r'\s*(?:,|$)|\$\w+)'),
    ('listing', r'(?<![\w.])(?:j|jal|b|beq|bne)\s+(?:0x[0-9A-Fa-f]{5,}|(?:func|loc|D)_[0-9A-Fa-f]{6,}|\.L\w+)'),
    ('listing', r'%(?:lo|hi|gp_rel)\b|(?:-?(?:0x)?[0-9A-Fa-f]+)\(\$?' + REG + r'\)'),
    ('listing', r'(?i:\.word\s+0x[0-9A-F]+)|(?i:(?:encod\w+|opcode)\s)(?:is\s|as\s)?0x(?!80[01])[0-9A-Fa-f]{8}\b'
                r'|(?<![\w.#])(?=[0-9A-F]*[0-9])(?!80[0-9A-F]{6}\b)(?!(?:19|20)\d{6}\b)[0-9A-F]{8}(?!\w)'),
    ('register', r'\$(?:' + REG + r'|\d{1,2})\b|\bs-reg\w*'),
    ('register', r'(?<![\w.>&*+/-])(?:s[0-8]|v[01]|a[0-3]|t[0-9])(?=(?:/s[0-8])+\b|\s*(?:=(?!=)|<-|holds?\b|reg\w*|copy\b))'),
    ('register', r'\b(?:in|into|from|through|via|keeps?|holds?) (?:v[01]|a[0-3]|s[0-8]|t[0-9])\b(?!\.\.)|\b(?:v0|a0) ABI\b|\b(?:argument|saved|temporary|address) registers?\b'),
    ('instruction', r'(?<![\w./&*-])(?:' + '|'.join(m for m in MNEMONIC if m != 'sh') + r')(?![\w(*\]])'),
    ('instruction', r'(?i)\bdelay[- ]slots?|\bdisassembl\w+|\binstructions?\b|\bbranch[- ]likely|\bload delay|\bJALs?\b'
                    r'|\babsolute operand|\boperand order|\b(?:retail|original) (?:word|operand|instruction)s?\b|\bmnemonic'),
    ('address', r'\b(?:DUNGEON|TOWN|SLUS|FRONTEND|MOVIE)(?:\.BIN)? (?:file )?(?:\+|offset |\[)0x|\bfoff\b|\b0x[0-9A-F]+ in (?:DUNGEON|TOWN)\b|\bretail text slot|\bPS1 link\b|\browbase\b|\blink delta\b|\bimg_[0-9A-Fa-f]'),
    ('command', r'\bpython3?\s+\S+\.py|\bbash\s+\S+\.sh|\bmake\s+(?:check|gate|-)\w*|(?<![\w-])--[a-z][a-z0-9-]{2,}\b|\b\w+\.py\b|\btools/\w'),
    ('path', r'/hom[e]/|/tmp/|~/|(?<![\w/])(?:work|ledger|scratch|reviews|raw|asm|port|docs/evidence|config)/\w|\b\w+\.(?:jsonl?|tsv|md|undefined_syms\S*)\b'),
    ('id', r'(?<![\w.#])[BP]\d{1,3}-\d+[a-z]?\b|\bbytes-20\d{6}|\bTS\d+-|\br\d{2,3}\b(?! *[=,)])|\bdecision \d+|\bphase \d+ (?:audit|pass|census)|\brun\d+\b|\bG0\d{4}\b'),
    ('id', r'\b(?:CL|PD|XB):|\binferred-(?:strong|weak)|\bcrossing cuts?\b|\bcut crossed\b'),
    ('tag', r'\b(?:MATCH|MECHANISM|FAKEMATCH|Pin|PIN|MATCHING|NON_MATCHING|TODO|FIXME|XXX): ?|\bFAKEMATCH\b|garbage-passthru'),
    ('process', r'(?i)\b(?:census|cohort|ledger|this draft|fixture|provenance|manifest|test harness|oracle|scorer|matcher|permut(?:er|ation search)'
                r'|m2c\b(?!_)|decomp(?:iler|ilation|iled|ile|)\b|worklist|backlog|TUs?\b|translation units?|append-only|hand-kept|review pending|owner audit)'),
    ('process', r'(?i)\b(?:registered binary|native (?:TU|bank|byte)s?|twin call|retail twin|recovered (?:retail|twin)|byte[- ](?:trial|proof)s?|partial apply'
                r'|allocation evidence|true prototype|original-file evidence|source or traces|corrected as its own|bridge import|placeholder row|rows? name|evidence values?|duplicate return node|better match|byte[- ]exact|byte[- ]matching|owner[- ]unresolved|import inventory|wave[- ]\d+|source views?)\b'),
    ('process', r'(?i)\brows?\b.{0,20}\bfunc_|\brow\s+(?:dungeon|town|slus|main)/|(?<!src/)\b(?:dungeon|town|slus|main)/func_[0-9A-Fa-f]{6}|\b\d+ rows\b(?= (?:name|use|declare|call))|\brow(?:\'s (?:own address|switch|code|bytes)| symbol)\b'),
    ('compiler', r'\b(?:gcc|GCC|cc1|cse\d?|CSE|sched[12]?|regalloc|register alloc\w*|allocator|spill(?:s|ed)?|reload(?: pass|ed pseudo|1)|codegen|cdk'
                 r'|combine pass|dbr|coalesc\w*|pseudo(?:s|-reg\w*| reg\w*)|remat\w*|loop pass|(?:store|register|index|load|retail|preserv\w+) schedul\w+|scheduling (?:around|barrier|boundary)|allocates? registers|register order|allocation order|peephole|hard reg\w*|call(?:ee|er)[- ]saved'
                 r'|live range|basic block|jump thread\w*|REG_\w+|insns?|LOOP_BEG|loop[- ]weighted|hoist(?:s|ed|ing)?|gp[- ]rel\w*|gp-?relative'
                 r'|reloc(?:s|(?<!pointer reloc)ation(?! (?:task|timer))s?)?|epilogue)\b|(?<!\w)-G ?\d'),
]]
# Counted, never failed: often right, but worth a look.
SOFT = [('address', re.compile(r'\b(?:0x)?80[01][0-9A-Fa-f]{5}\b')), ('placeholder', re.compile(r'\b(?:func|D)_[0-9A-F]{8}')),
        ('wording', re.compile(r'(?i)\bretail\b|\bABI\b|\bcompiler\b|\blink(?:-map)? symbols?\b'))]
# The coprocessor's command names, and the support headers for assembly and drafts: instructions are their subject.
EXEMPT = re.compile(r'(?:^|/)(?:gte_macros\.inc|include_asm\.h|m2c_compat\.h)$')
LEX = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)


def flat(text):
    """A comment's words on one line, without the comment signs."""
    if text.startswith('/*'):
        text = text[2:-2] if text.endswith('*/') else text[2:]
    elif text.startswith('//'):
        text = text[2:]
    return ' '.join(' '.join(re.sub(r'^\s*\*(?!/)', '', l) for l in text.split('\n')).split())


def comments(text):
    """[(line, flat text)]; comments that follow each other as // lines stay separate."""
    ends = [m.start() for m in re.finditer('\n', text)]
    return [(bisect.bisect_left(ends, m.start()) + 1, flat(m[0])) for m in LEX.finditer(text) if m[0][0] == '/']


def hits(words, table=WORDS):
    """[(class, matched text)] of one flat comment."""
    out = []
    for kind, pattern in table:
        m = pattern.search(words)
        if m and (kind, m[0]) not in out:
            out.append((kind, m[0].strip()))
    return out


def tree_files(root):
    for top in ('src', 'include'):
        for d, ds, fs in os.walk(os.path.join(root, top)):
            ds.sort()
            for f in sorted(fs):
                p = os.path.join(d, f)
                if f.endswith(('.c', '.h', '.inc')) and not os.path.islink(p):
                    yield os.path.relpath(p, root), p


def read(path):
    with open(path, encoding='utf-8', errors='replace') as f:
        return f.read()


def tree(root):
    return {f: comments(read(p)) for f, p in tree_files(root)}


def git(root, *a, data=None):
    return subprocess.run(['git', '-C', root, *a], input=data, capture_output=True, check=True).stdout


def base_texts(root, rev, files):
    """Comment texts of `files` as they are in revision rev."""
    data = ''.join('%s:%s\n' % (rev, f) for f in files).encode()
    out, seen, at = git(root, 'cat-file', '--batch', data=data), set(), 0
    for f in files:
        end = out.index(b'\n', at)
        head = out[at:end].split()
        at = end + 1
        if head[-1] == b'missing':
            continue
        n = int(head[-1])
        seen.update(t for _, t in comments(out[at:at + n].decode(errors='replace')))
        at += n + 1
    return seen


def changed_files(root, rev):
    names = git(root, 'diff', '--name-only', '-z', rev, '--', 'src', 'include').decode().split('\0')
    names += git(root, 'ls-files', '-o', '--exclude-standard', '-z', '--', 'src', 'include').decode().split('\0')
    return sorted({n for n in names if n.endswith(('.c', '.h', '.inc'))})


def patch_sides(text):
    """{file: (comments before, comments after)} from the hunks alone (context included, so a comment is seen whole when
    its first line is in the hunk)."""
    out, f = {}, None
    old, new = [], []

    def flush():
        if f and f.startswith(('src/', 'include/')) and f.endswith(('.c', '.h', '.inc')):
            a, b = out.setdefault(f, ([], []))
            a.extend(comments(mend('\n'.join(old))))
            b.extend(comments(mend('\n'.join(new))))
    for l in text.split('\n'):
        if l.startswith('diff --git ') or l.startswith('--- ') or l.startswith('@@'):
            flush()
            old, new = [], []
            continue
        if l.startswith('+++ '):
            f = l[4:].split('\t')[0]
            f = f[2:] if f.startswith('b/') else f
            continue
        if l[:1] in ('-', ' '):
            old.append(l[1:])
        if l[:1] in ('+', ' '):
            new.append(l[1:])
    flush()
    return out


def mend(text):
    """A hunk can start inside a comment or end inside one."""
    a, b = text.find('*/'), text.find('/*')
    if a >= 0 and (b < 0 or a < b):
        text = '/*' + text
    if text.rfind('/*') > text.rfind('*/'):
        text += '*/'
    return text


def check_patch(text, known=()):
    sides = patch_sides(text)
    before = {t for a, _ in sides.values() for _, t in a} | set(known)
    return [(f, 0, t, h) for f, (_, b) in sorted(sides.items()) if not EXEMPT.search(f)
            for _, t in b if t not in before for h in [hits(t)] if h]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--root', default=os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
    ap.add_argument('--base')
    ap.add_argument('--patch')
    ap.add_argument('--strict', action='store_true')
    ap.add_argument('--tsv')
    a = ap.parse_args(argv)
    if a.patch:
        text = sys.stdin.read() if a.patch == '-' else read(a.patch)
        new, old = check_patch(text), []
    else:
        T = tree(a.root)
        rows = [(f, l, t, h) for f, c in T.items() if not EXEMPT.search(f) for l, t in c for h in [hits(t)] if h]
        new = []
        if a.base:
            files = changed_files(a.root, a.base)
            known = base_texts(a.root, a.base, files)
            # a comment moved from a file that did not change is not new either
            known |= {t for f, c in T.items() if f not in set(files) for _, t in c}
            new = [r for r in rows if r[0] in set(files) and r[2] not in known]
        old = [r for r in rows if r not in new]
        soft = collections.Counter(k for c in T.values() for _, t in c for k, _ in hits(t, SOFT))
        kinds = collections.Counter(k for r in rows for k in {k for k, _ in r[3]})
        print('comments with a listed word: %d in %d files (%s)' % (len(rows), len({r[0] for r in rows}),
              ', '.join('%s %d' % x for x in kinds.most_common())))
        print('worth a look, not counted: ' + ', '.join('%s %d' % x for x in soft.most_common()))
        if a.tsv:
            with open(a.tsv, 'w') as o:
                o.write('file\tline\tnew\tclasses\twords\ttext\n')
                for r in rows:
                    o.write('\t'.join([r[0], str(r[1]), 'yes' if r in new else '', ','.join(k for k, _ in r[3]),
                                       ' | '.join(w for _, w in r[3]), r[2]]).replace('\r', '') + '\n')
    for f, l, t, h in new:
        print('NEW %s%s: %s: %s' % (f, ':%d' % l if l else '', ', '.join('%s "%s"' % x for x in h), t[:200]))
    if new:
        print('%d new comment(s) hold words of a listing or a tool: say it for someone who sees only the C' % len(new))
    return 1 if new or a.strict and old else 0


if __name__ == '__main__':
    sys.exit(main())
