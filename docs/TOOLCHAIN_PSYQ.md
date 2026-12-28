# Sony's assembler (Psy-Q)

You can build the game and compare it with your disc without this. The assembler from Sony's SDK adds a second
comparison: that the free assembler and the genuine one give the same code.

Most build tools are free: `tools/setup.sh` provisions the stock gcc drops,
vendored `maspsx`, splat and mkpsxiso; your system supplies GNU `as` and the host
build tools. The genuine comparison
additionally uses the proprietary SN Systems / Sony **ASPSX** assembler
from the PlayStation Psy-Q SDK. The repository does not supply or download it.
If you own the SDK, setup can copy the pinned file from your installation.
The retail disc is a separate required input for retail-byte gates.

## What needs it

The **overlay-module windows** need it: the windows that contain a whole-translation-unit module listed in
`config/overlays/modules.json`, including affected complete-module placements.
The current manifest and its affected windows determine the scope; it is not a
fixed count that can be carried forward from an old snapshot.
For these windows the gate assembles the module once with maspsx + GNU `as` and once with genuine ASPSX,
and it requires both results to equal the retail bytes (`tools/gate/overlay_module_gate.py`,
`overlay_native_allocations.py`).

These do **not** need it:

* the SLUS executable (`tools/build/build_slus.sh`, SHA-1 gate);
* overlay windows without a native module/placement requiring genuine comparison;
* ordinary per-function scoring (a requested module/window proof may additionally need it);
* the census (`tools/census/regenerate.py`);
* `tools/row_db.py`.

Without the pinned assembler/loader, module-window proof fails with a missing
toolchain input. Successful free-tool windows do not discharge that requirement.

The window input hash (`inputs_sha`) includes these tool identities. Missing or
changed tools can invalidate cached receipts; a cached journal entry is not a
substitute for a reproducible proof.

To list current home modules and their physical sources (no disc or SDK needed):

```sh
python3 - <<'EOF'
import json
from pathlib import Path
manifest = json.loads(Path('config/overlays/modules.json').read_text())
for module in manifest['modules']:
    print(module['key'], module['source'])
EOF
```

The gate computes the affected windows, including destinations listed in
`config/overlays/module_placements.json`; listing home sources alone is not that
complete dependency calculation.

## Exactly which files

Both are pinned in `tools/toolchain.lock.json` under `genuine`, and both are installed under `toolchain/genuine/`.
That directory is not committed (`/toolchain/` is in `.gitignore`).

| installed as | what | size | sha256 |
|---|---|---:|---|
| `toolchain/genuine/psyq/psyq4.4/ASPSX.EXE` | `SDevTC ASPSX version 2.79`, from the **PlayStation Programmer Tool Runtime Library 4.4** (Psy-Q SDK 4.4, DTL-S2350), file `PSYQ\BIN\ASPSX.EXE`. The Psy-Q 4.5 SDK ships the byte-identical file. Proprietary: bring your own. | 89,600 | `fcb987495ba18f9d8b5dc29696f7e6650091d3d86471c60b2a8aa00396888992` |
| `toolchain/genuine/bin/wibo` | **wibo 1.1.0** (Linux x86_64), a small Win32 loader that runs `ASPSX.EXE` (MIT, github.com/decompals/wibo, release asset `wibo-x86_64`). Open source: setup downloads it. | 6,985,552 | `b9ab9f2c5eb014bc79a97f1a2bee9a7ab177d905a7d2f637da5735820021c40c` |

Version 2.79 is the one the check uses, not a claim about the original. The SDK 4.4 file is dated
1998-05-22, after the game's own files (1998-03-06). Version 2.67 is the likely original: it ships with the SDK 4.1,
whose compiler matches the game's main compiler. That is an inference. When all units were compared, versions 2.67 and 2.79 gave the
same instructions and relocations as the free build for all 7,490 units of the load images and all 845 of the
executable, so the bytes do not tell the two versions apart. Of the 826 units in the extra check images, 43 from
the development tools differ with both versions, only in how constants are loaded. The older 2.34 (Psy-Q 3.5) gives
the same instructions for all 43, and 2.56 for none. Their recipes name it (`--aspsx-version=2.34`), and
`make genuine-check` uses it for them where `dosemu` is on PATH (or `AZURE_DOSEMU` names it) and
`psyq_old/psyq3.5/psyq3.5/ASPSX.EXE` stands under `toolchain/genuine/`.

These two files are all the 2.79 comparison uses. It runs `wibo ASPSX.EXE -q -G0 [-0] -o OUT.OBJ IN.S`.

The gate does **not** use:

* `CC1PSX.EXE`, `CCPSX.EXE` or `CPPPSX.EXE` (compiles use the stock gcc drops);
* `PSYLINK.EXE` (linking uses GNU `ld`);
* `ASMPSX.EXE` or `PSYLIB.EXE`;
* any SDK libraries or headers.

ASPSX builds from other SDK releases have different hashes and are refused:

| SDK | ASPSX.EXE sha256 (prefix) |
|---|---|
| 4.0 | `7f928fa89e14…` |
| 4.1 | `44103a7e6443…` |
| 4.3 | `60a72cc29aa5…` |
| 4.6 | `d79cd4c9c973…` |

## Installing it

**Requires your disc for setup and your own Psy-Q SDK for the genuine assembler.**
Replace the example SDK/loader paths with files you own:

```sh
tools/setup.sh --psyq /path/to/your/psyq            # searches the directory (5 levels) for ASPSX.EXE with the pinned sha256
tools/setup.sh --psyq /path/to/psyq --wibo /path/to/wibo   # use a local wibo instead of downloading it
AZURE_CLEAN_PSYQ=/path/to/psyq tools/setup.sh        # same, via the environment (like AZURE_CLEAN_DISC)
tools/setup.sh --check                               # verifies the two files when present; an absent optional SDK is allowed, but other setup gaps still fail
```

How setup handles the files:

* It **copies** the file into `toolchain/genuine/`. It never symlinks, and it refuses to write through a
  `toolchain/genuine` that is itself a symlink.
* It checks the sha256 of the copy, and of anything already there, on every run.
* A file with any other hash is refused. Install the one from the SDK listed above.

Then build and compare:

```sh
make configure
make -j4
make check
make genuine-check
```

`make check` compares the images with your disc. `make genuine-check` compares the C objects of the executable and the
overlays with the output of the genuine assembler, `make decoded-genuine-check` those of the compressed menu program; see [BUILD.md](BUILD.md#optional-genuine-assembler-comparison).
