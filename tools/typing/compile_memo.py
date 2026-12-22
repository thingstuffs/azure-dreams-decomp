#!/usr/bin/env python3
"""Remembered compile steps for the unit compare (tu_identity) and for trials of source forms.

A unit capture runs four or five commands: gcc -S, ccproc, and maspsx with the assembler, twice.  gcc takes about a
twentieth of the time; the rest is mostly Python starting.  Each command is a function of the bytes it reads, so its
output is kept under a digest of those bytes, and a command that has to run runs in a fork of a warm process.

  gcc      the command line, the compiler's own files, the include-path environment and, for every file the compiler's
           preprocessor opened (its own -MD list), the path, the whole content and all paths under src/ and include/ of
           the same base name (a file that would now answer an include first has that base name; see
           tu_dependency_cache for the argument);
  ccproc   its program files, the assembly, and the name-table entry of every word in the assembly;
  maspsx   its program files, the assembler, the command line, the assembly, the two evidence tables, and every file the
           assembly includes, by content.

The checkout's own path is replaced by a mark in all of them, so checkouts share entries.  An edited header therefore
costs its readers one gcc run each, and the rest only where the assembly changed.

Not remembered, always run: a command of another form; a unit that reaches a file outside src/ and include/, a file
with a position- or time-dependent macro or with `__has_include`; a tree with linked directories under src/ or
include/; assembly that names the checkout outside the lines ccproc cleans, or includes a file in a way not read here;
any run with a variable set that steers the tools (STEERING).  A failed command is never stored.  Nothing is
stored when a file changed during the run.

Every run captures some units again without this module (AZURE_COMPILE_MEMO_AUDIT, default 8, and one in a hundred).
A difference empties the store, is reported on stderr, and the whole set is captured again without it.

On only when AZURE_COMPILE_MEMO names a directory.  AZURE_COMPILE_WARM=0 turns the warm process off.
"""
from __future__ import annotations

import hashlib
import io
import json
import os
from pathlib import Path
import random
import re
import shutil
import signal
import sqlite3
import subprocess
import sys
import tempfile
import time
import zlib

HERE = Path(__file__).resolve().parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))
import tu_dependency_cache  # noqa: E402

SCHEMA = 'compile-memo-1'
MARK = b'@CHECKOUT@'
KEEP_DAYS = 7
KEEP_BYTES = 6 << 30
STEERING = ('CCPROC_', 'MASPSX_', 'AZURE_MASPSX', 'PYTHONPATH', 'PYTHONHOME', 'PYTHONOPTIMIZE', 'GCC_', 'CPATH',
            'C_INCLUDE_PATH', 'CPLUS_INCLUDE_PATH', 'OBJC_INCLUDE_PATH', 'COMPILER_PATH', 'LIBRARY_PATH',
            'DEPENDENCIES_OUTPUT', 'SUNPRO_DEPENDENCIES', 'COLUMNS', 'AS_')
EVIDENCE = ('MASPSX_NORETURN_FILE', 'MASPSX_SIBCALL_FILE')
WORD = re.compile(rb'\w+')
METADATA = re.compile(rb'\s*(?:\.file(?:\s|$)|#)')            # the lines ccproc takes the checkout's path out of
INCLUDES = re.compile(rb'(?i)include|incbin')
INCLUDE = re.compile(rb'(?m)^[ \t]*\.(?:include|incbin)[ \t]+"([A-Za-z0-9_./-]+)"[ \t]*$')


def sha(data):
    return hashlib.sha256(data).hexdigest()


def key_of(*parts):
    return sha(json.dumps([SCHEMA, *parts], sort_keys=True, separators=(',', ':')).encode())


def location():
    given = os.environ.get('AZURE_COMPILE_MEMO')
    return Path(given) if given and given != '0' else None


def steered(env):
    """A variable in env that changes what the tools do, or ''."""
    return next((k for k in sorted(env) if k.startswith(STEERING) and k not in EVIDENCE), '')


class Store:
    """key -> bytes; a row whose content does not match its own digest is a miss."""

    def __init__(self, directory, write=False):
        self.path = Path(directory)/'steps.sqlite'
        if write:
            Path(directory).mkdir(parents=True, exist_ok=True)
        self.db = sqlite3.connect(self.path, timeout=120, isolation_level=None)
        if write:
            self.db.execute('PRAGMA journal_mode=WAL')
            self.db.execute('PRAGMA synchronous=NORMAL')
            self.db.execute('CREATE TABLE IF NOT EXISTS steps(key TEXT PRIMARY KEY, sha TEXT NOT NULL,'
                            ' body BLOB NOT NULL, used INTEGER NOT NULL)')
            self.db.execute('CREATE INDEX IF NOT EXISTS age ON steps(used)')

    def get(self, key):
        row = self.db.execute('SELECT sha, body FROM steps WHERE key=?', (key,)).fetchone()
        if row is None:
            return None
        try:
            body = zlib.decompress(row[1])
        except zlib.error:
            return None
        return body if sha(key.encode() + body) == row[0] else None

    def save(self, rows, touched):
        now = int(time.time())
        packed = [(k, sha(k.encode() + b), zlib.compress(b, 6), now) for k, b in rows.items()]   # before the lock
        self.db.execute('BEGIN IMMEDIATE')
        try:
            self.db.executemany('INSERT OR REPLACE INTO steps VALUES(?,?,?,?)', packed)
            self.db.executemany('UPDATE steps SET used=? WHERE key=? AND used<?', [(now, k, now - 43200) for k in touched])
            days = KEEP_DAYS
            self.db.execute('DELETE FROM steps WHERE used<?', (now - days*86400,))
            while self.size() > KEEP_BYTES and days >= 0:
                days -= 1
                self.db.execute('DELETE FROM steps WHERE used<?', (now - days*86400,))
            self.db.execute('COMMIT')
        except BaseException:
            self.db.execute('ROLLBACK')
            raise

    def size(self):
        """Bytes in use (deleted rows leave free pages, which the next rows take)."""
        pages, free, each = (self.db.execute('PRAGMA ' + n).fetchone()[0] for n in ('page_count', 'freelist_count', 'page_size'))
        return (pages - free)*each

    def clear(self):
        self.db.execute('DELETE FROM steps')


# ---- a warm process: the program's own file, run as __main__ in a fork that already holds its imports
class Warm:
    def __init__(self):
        self.code, self.failed = {}, set()
        # a program started here would read and write its text as this one does
        self.streams = [(f.encoding, f.errors) if f else ('utf-8', 'strict') for f in (sys.__stdin__, sys.__stdout__)]

    def prepare(self, script):
        script = os.path.realpath(script)
        if script in self.code or script in self.failed:
            return script in self.code
        folder = os.path.dirname(script)
        name = {'ccproc.py': 'name_inputs', 'maspsx.py': 'maspsx'}.get(os.path.basename(script))
        try:
            text = Path(script).read_bytes()
            old, sys.path[:] = list(sys.path), [folder, *sys.path]
            before = sys.modules.pop(name, None)
            try:
                import argparse, dataclasses, shutil as _, typing as __     # noqa: E401,F401  what the programs import
                module = __import__(name)
            finally:
                sys.path[:] = old
                sys.modules.pop(name, None)
                if before is not None:
                    sys.modules[name] = before
            if not os.path.realpath(module.__file__).startswith(folder + os.sep):
                raise ImportError(module.__file__)
            if name == 'name_inputs':
                read, kept = module.table, {}

                def table(path):
                    st = os.stat(path)
                    at = (str(path), st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns)
                    if at not in kept:
                        kept[at] = read(path)
                    return dict(kept[at])
                module.table = table
            self.code[script] = compile(text, script, 'exec'), name, module, folder
        except Exception:
            self.failed.add(script)
        return script in self.code

    def warm_table(self, script, path):
        self.code[os.path.realpath(script)][2].table(path)

    def run(self, argv, data, cwd, env):
        """subprocess.run(argv, input=data, capture_output=True) for argv = [python, script, ...]."""
        code, name, module, folder = self.code[os.path.realpath(argv[1])]
        files = [os.memfd_create(n) for n in ('in', 'out', 'err')]
        try:
            view = memoryview(data)
            while view:
                view = view[os.write(files[0], view):]
            os.lseek(files[0], 0, 0)
            pid = os.fork()
            if pid == 0:
                status = 1
                try:
                    signal.signal(signal.SIGTERM, signal.SIG_DFL)
                    for n, fd in enumerate(files):
                        os.dup2(fd, n)
                    (code_in, bad_in), (code_out, bad_out) = self.streams
                    sys.stdin = io.TextIOWrapper(io.BufferedReader(io.FileIO(0, closefd=False)), code_in, bad_in)
                    sys.stdout = io.TextIOWrapper(io.BufferedWriter(io.FileIO(1, 'w', closefd=False)), code_out, bad_out)
                    sys.stderr = io.TextIOWrapper(io.BufferedWriter(io.FileIO(2, 'w', closefd=False)), code_out,
                                                  'backslashreplace', write_through=True)
                    os.chdir(cwd)
                    os.environ.clear()
                    os.environ.update(env)
                    sys.argv = argv[1:]
                    sys.path.insert(0, folder)
                    sys.modules[name] = module
                    main = type(sys)('__main__')
                    main.__file__ = argv[1]
                    sys.modules['__main__'] = main
                    try:
                        exec(code, main.__dict__)
                        status = 0
                    except SystemExit as exc:
                        status = 0 if exc.code is None else exc.code if isinstance(exc.code, int) else 1
                        if exc.code is not None and not isinstance(exc.code, int):
                            print(exc.code, file=sys.stderr)
                    except BaseException:
                        import traceback
                        traceback.print_exc()
                    sys.stdout.flush()
                    sys.stderr.flush()
                except BaseException:
                    status = status or 1
                finally:
                    os._exit(status & 0xFF)
            code = os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1])
            out, err = (os.pread(fd, os.fstat(fd).st_size, 0) for fd in files[1:])
            return subprocess.CompletedProcess(argv, code, out, err)
        finally:
            for fd in files:
                os.close(fd)


# ---- the steps
class Steps:
    """Stands in for subprocess.run in a capture.  Made once in the parent; its worker processes are forks of it."""

    def __init__(self, root, directory, tree=None, warm=None):
        self.root = Path(root).resolve()
        self.prefix = (str(self.root) + '/').encode()
        self.directory = Path(directory) if directory else None
        self.off = steered(os.environ)
        self.tree = tree
        self.warm = Warm() if (warm if warm is not None else os.environ.get('AZURE_COMPILE_WARM') != '0') else None
        self.store, self.pid = None, None
        self.programs, self.names, self.tables = {}, {}, {}
        self.fresh, self.touched, self.counts = {}, set(), {}
        self.python = os.path.realpath(sys.executable)

    # one connection to the store per process
    def get(self, key):
        if self.directory is None or self.off:
            return None
        if key in self.fresh:
            return self.fresh[key]
        if self.pid != os.getpid():
            self.store, self.pid = Store(self.directory), os.getpid()
        body = self.store.get(key)
        if body is not None:
            self.touched.add(key)
        return body

    def put(self, key, body):
        if self.directory is not None and not self.off:
            self.fresh[key] = body

    def count(self, what):
        self.counts[what] = self.counts.get(what, 0) + 1

    def take(self):
        """What this process learnt since the last call: (rows, keys used, counts)."""
        got = self.fresh, self.touched, self.counts
        self.fresh, self.touched, self.counts = {}, set(), {}
        return got

    def program(self, *paths):
        """The digest of program files; a directory stands for its .py files."""
        if paths not in self.programs:
            found = []
            for p in paths:
                p = Path(p)
                found += sorted(q for q in p.rglob('*.py') if q.is_file()) if p.is_dir() else [p]
            self.programs[paths] = [[p.name, sha(p.read_bytes())] for p in found]
        return self.programs[paths]

    def binary(self, name):
        path = shutil.which(name)
        if path is None:
            raise FileNotFoundError(name)
        return self.program(os.path.realpath(path))

    def words(self, text, table):
        """The entries of a name table that the words of an assembly look up."""
        table = str(table)
        if table not in self.names:
            sys.path.insert(0, str(self.root/'tools/build'))
            try:
                import name_inputs
            finally:
                sys.path.pop(0)
            self.names[table] = {k.encode(): v for k, v in name_inputs.table(table).items()}
        names = self.names[table]
        return sorted((w.decode(), names[w]) for w in set(WORD.findall(text)) if w in names)

    def content(self, path):
        path = str(path)
        if path not in self.tables:
            try:
                self.tables[path] = sha(Path(path).read_bytes())
            except FileNotFoundError:
                self.tables[path] = 'absent'
        return self.tables[path]

    def unmarked(self, argv):
        return [a.replace(str(self.root) + '/', '@/').replace(str(self.root), '@') for a in argv]

    def settle(self):
        """Read once, before the forks, what every unit needs."""
        for script in ('tools/build/ccproc.py', 'toolchain/maspsx/maspsx.py', 'tools/maspsx/maspsx.py'):
            if self.warm and (self.root/script).is_file():
                self.warm.prepare(str(self.root/script))
        names = self.root/'config/names.tsv'
        if names.is_file():
            self.words(b'', names)
            if self.warm and self.warm.prepare(str(self.root/'tools/build/ccproc.py')):
                self.warm.warm_table(str(self.root/'tools/build/ccproc.py'), str(names))

    def __call__(self, args, *, cwd=None, input=None, capture_output=False, env=None, text=False, **more):
        argv = list(map(str, args))
        while argv[0] in ('nice', 'ionice'):
            argv = argv[next(i for i, a in enumerate(argv) if i and not a.startswith('-')):]
        if text:
            result = self(argv, cwd=cwd, input=None if input is None else input.encode(), capture_output=capture_output,
                          env=env, **more)
            result.stdout, result.stderr = result.stdout.decode(), result.stderr.decode()
            return result
        cwd = Path(cwd or os.getcwd()).resolve()
        plain = lambda: self.execute(argv, cwd, input, env, more)
        if more or not capture_output or steered({k: v for k, v in (env or {}).items() if k not in EVIDENCE}):
            return plain()
        name = os.path.basename(argv[1]) if len(argv) > 1 else ''
        try:
            if os.path.basename(argv[0]) == 'gcc':
                return self.gcc(argv, cwd, env) if input is None else plain()
            if name == 'ccproc.py' and input is not None:
                return self.ccproc(argv, input, plain)
            if name == 'maspsx.py' and input is not None and cwd == self.root:
                return self.maspsx(argv, input, os.environ if env is None else env, plain)
        except (OSError, sqlite3.Error, ValueError, KeyError, ImportError) as exc:
            self.count('odd ' + type(exc).__name__)
        return plain()

    def execute(self, argv, cwd, data, env, more):
        script = os.path.basename(argv[1]) if len(argv) > 1 else ''
        if (self.warm and not more and script in ('ccproc.py', 'maspsx.py') and data is not None and cwd is not None
                and os.path.realpath(argv[0]) == self.python and not self.off and self.warm.prepare(argv[1])):
            self.count('warm')
            return self.warm.run(argv, data, str(cwd), dict(os.environ) if env is None else env)
        self.count('run')
        return subprocess.run(argv, cwd=cwd, input=data, capture_output=True, env=env, **more)

    def gcc(self, argv, cwd, env):
        run = lambda extra=(): subprocess.run([*argv[:-3], *extra, *argv[-3:]], cwd=cwd, capture_output=True, env=env)
        source, output = argv[-3], os.path.join(cwd, argv[-1])
        rel = os.path.relpath(os.path.join(cwd, source), self.root)
        if (argv[-2] != '-o' or self.off or self.tree is None or rel not in self.tree.content
                or self.directory is None):
            self.count('gcc run')
            return run()
        folder = Path(argv[0]).parent
        tool = [[p.name, *self.program(p)] for p in sorted(folder.iterdir()) if p.name in ('gcc', 'cc1', 'cpp', 'specs')]
        front = key_of('gcc', self.unmarked(argv[:-1]), tool)
        known = self.get(key_of('reads', front))
        for deps in json.loads(known) if known else ():
            digest = self.tree.digest(front, rel, deps)
            text = self.get(digest) if digest else None
            body = self.get(key_of('text', text.decode())) if text is not None else None
            if body is not None:
                Path(output).write_bytes(body.replace(MARK, self.prefix))
                self.count('gcc kept')
                return subprocess.CompletedProcess(argv, 0, b'', b'')
        listed = output + '.d'
        result = run(['-Wp,-MD,' + listed])
        self.count('gcc run')
        try:
            text = Path(listed).read_text()
            os.unlink(listed)
        except OSError:
            return run()                               # never let the list decide the outcome
        if result.returncode or result.stderr:
            return result
        found = {os.path.relpath(os.path.join(cwd, t), self.root)
                 for t in text.replace('\\\n', ' ').split(':', 1)[1].split()}
        if '\\' in text.replace('\\\n', '') or '$' in text or rel not in found:
            return result
        deps = [rel, *sorted(found - {rel})]
        digest = None if self.tree.positional.intersection(deps) else self.tree.digest(front, rel, deps)
        body = Path(output).read_bytes()
        if digest is None or MARK in body or str(self.root).encode() in body.replace(self.prefix, b''):
            self.count('gcc not kept')
            return result
        lists = json.loads(known) if known else []
        if deps not in lists:
            self.put(key_of('reads', front), json.dumps([deps, *lists][:12]).encode())
        body = body.replace(self.prefix, MARK)
        self.put(digest, sha(body).encode())           # most header edits leave the assembly as it was: one copy of it
        self.put(key_of('text', sha(body)), body)
        return result

    def ccproc(self, argv, data, plain):
        if self.off or argv[2:3] != ['--names-tsv'] or len(argv) != 4 or MARK in data:
            return plain()
        if os.path.realpath(argv[3]) != str(self.root/'config/names.tsv'):
            return plain()
        text = b''.join(l.replace(self.prefix, b'') if METADATA.match(l) else l for l in data.splitlines(True))
        if str(self.root).encode() in text:
            self.count('ccproc not kept')
            return plain()
        key = key_of('ccproc', self.program(argv[1], str(Path(argv[1]).parent/'name_inputs.py')), sys.version,
                     sha(text), self.words(text, argv[3]))
        body = self.get(key)
        if body is not None:
            self.count('ccproc kept')
            return subprocess.CompletedProcess(argv, 0, body, b'')
        result = plain()
        if result.returncode == 0 and not result.stderr:
            self.put(key, result.stdout)
        return result

    def included(self, data, places, seen=()):
        """[name, digest] of every file an assembly includes; None when not certain, also when two of the places the
        assembler looks in hold different files of that name."""
        if INCLUDES.search(INCLUDE.sub(b'', data)) or b'\r' in data:
            if INCLUDES.search(INCLUDE.sub(b'', re.sub(rb'(?m)#.*$', b'', data))):
                return None
        rows = []
        for name in sorted({m.decode() for m in INCLUDE.findall(data)}):
            if name.startswith('/') or '..' in name.split('/') or name in seen:
                return None
            found = {self.content(p/name): p/name for p in places}
            found.pop('absent', None)
            if len(found) != 1:
                return None
            digest, path = found.popitem()
            more = self.included(path.read_bytes(), places, (*seen, name))
            if more is None:
                return None
            rows += [[name, digest], *more]
        return rows

    def maspsx(self, argv, data, env, plain):
        if self.off or argv[-2] != '-o' or os.path.realpath(argv[0]) != self.python:
            return plain()
        own = Path(argv[1]).resolve().parents[2]/'config'         # where maspsx looks when a variable is not set
        evidence = [self.content(env.get(k) or own/n) for k, n in zip(EVIDENCE, ('noreturn_syms.txt', 'sibcall_syms.txt'))]
        places = [self.root, *(self.root/a[2:] for a in argv if a.startswith('-I'))]
        flags = [a for a in argv[2:-2] if not a.startswith('-I')]
        files = None if '-I' in argv else self.included(data, places)
        if files is None or str(self.root).encode() in data:
            self.count('maspsx not kept')
            return plain()
        key = key_of('maspsx', self.program(argv[1], str(Path(argv[1]).parent/'maspsx')), sys.version,
                     self.binary('mipsel-linux-gnu-as'), self.unmarked(flags), sha(data), evidence, files)
        body = self.get(key)
        if body is not None:
            Path(argv[-1]).write_bytes(body)
            self.count('maspsx kept')
            return subprocess.CompletedProcess(argv, 0, b'', b'')
        result = plain()
        if result.returncode == 0 and not result.stderr:
            self.put(key, Path(argv[-1]).read_bytes())
        return result


# ---- a set of units
STEPS = None


def install(steps):
    """Let every capture of this process go through steps (None: subprocess.run)."""
    global STEPS
    import layout_compile_identity
    import layout_identity
    STEPS = steps
    import verify
    for module in (layout_compile_identity, layout_identity, verify):
        module.execute = steps or subprocess.run


def _unit(job):
    one, task = job
    record = one(task)
    return record, STEPS.take()


def _plain(job):
    one, task = job
    install(None)
    return one(task)


def captures(root, one, tasks, workers, *, log=None):
    """[one(task)] in order, over a pool; the captures inside one() go through the remembered steps."""
    from concurrent.futures import ProcessPoolExecutor
    import multiprocessing
    note = log or (lambda message: print('tu_identity: ' + message, file=sys.stderr))
    fork = multiprocessing.get_context('fork')
    started = time.time()
    try:
        store = Store(location(), write=True)
        tree = tu_dependency_cache.Tree(root, whole=True)
        before = tools_and_tables(root)
        steps = Steps(root, location(), tree)
        steps.settle()
    except (sqlite3.Error, OSError, ValueError, ImportError) as exc:
        note('remembered compiles unusable (%s): compiling every unit' % exc)
        with ProcessPoolExecutor(max_workers=workers) as pool:
            return list(pool.map(one, tasks))
    store.db.close()                                   # no connection crosses a fork
    rows, touched, counts = {}, set(), {}
    install(steps)
    try:
        with ProcessPoolExecutor(max_workers=workers, mp_context=fork) as pool:
            records = []
            for record, (r, t, c) in pool.map(_unit, [(one, t) for t in tasks],
                                                 chunksize=max(1, min(16, len(tasks)//(4*workers)))):
                records.append(record)
                rows.update(r)
                touched |= t
                for k, n in c.items():
                    counts[k] = counts.get(k, 0) + n
    finally:
        install(None)
    worked = time.time()
    count = max(0, int(os.environ.get('AZURE_COMPILE_MEMO_AUDIT') or 8))
    picked = sorted(random.sample(range(len(tasks)), min(len(tasks), count + len(tasks)//100 if count else 0)))
    with ProcessPoolExecutor(max_workers=workers, mp_context=fork) as pool:
        wrong = [i for i, r in zip(picked, pool.map(_plain, [(one, tasks[i]) for i in picked])) if r != records[i]]
        if wrong:
            note('REMEMBERED COMPILES WRONG for %s: emptied, compiling every unit' % ', '.join(str(tasks[i][1]) for i in wrong[:5]))
            store = Store(location(), write=True)
            store.clear()
            return list(pool.map(_plain, [(one, t) for t in tasks]))
    same, changed = tree.unchanged()
    try:
        if same and not changed and tools_and_tables(root) == before:
            store = Store(location(), write=True)
            store.save(rows, touched)
            store.db.close()
        else:
            note('a file changed during the run: nothing kept')
    except (sqlite3.Error, OSError) as exc:
        note('remembered compiles not written (%s)' % exc)
    note('steps: %s; %d units captured again as a check; %.1fs + %.1fs' % (
        ', '.join('%s %d' % x for x in sorted(counts.items())), len(picked), worked - started, time.time() - worked))
    return records


def tools_and_tables(root):
    """path -> digest of the files outside src/ and include/ that the steps digest once per run."""
    root = Path(root)
    found = [root/'tools/build/ccproc.py', root/'tools/build/name_inputs.py', *sorted((root/'config').rglob('*_syms*')),
             root/'config/names.tsv', *sorted((root/'toolchain/maspsx').rglob('*.py')),
             *sorted((root/'tools/maspsx').rglob('*.py'))]
    return {str(p): sha(p.read_bytes()) for p in found if p.is_file()}
