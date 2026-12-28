# Build and verify

Build the NTSC-U PlayStation release (`SLUS-006.14`) on Linux x86_64. Run all
commands from the repository root. You need your own disc image; no game
files, compiled objects or Psy-Q SDK are distributed. See [NOTICE](../NOTICE).

## 1. Install host prerequisites

On Ubuntu 24.04 or a comparable Debian-based system:

```sh
sudo apt-get update
sudo apt-get install build-essential binutils-mipsel-linux-gnu ninja-build \
    cmake python3-venv python3-yaml git curl
```

Use GNU Make 4.3 or newer and Python 3.10 or newer. `python3-yaml` is needed
by the system interpreter as well as the separate Python environment created
by setup. The pinned GCC executables are static 32-bit x86 binaries: the Linux
x86_64 kernel must support running 32-bit x86 executables. They need no dynamic
32-bit userspace loader. The optional wibo loader is a static x86_64 binary.
Other hosts are not covered by these instructions. The host packages and
external inputs are listed in [tools/toolchain.lock.json](../tools/toolchain.lock.json).

Clone this repository using the URL from its Code menu and enter the checkout.
In this example, set `REPOSITORY_URL` to that clone URL first:

```sh
git clone "$REPOSITORY_URL" azure-dreams-decomp
cd azure-dreams-decomp
```

## 2. Supply the disc

Create `bin/` and copy your own BIN/CUE into it:

```sh
mkdir -p bin
```

Use the filenames `bin/Azure Dreams.bin` and `bin/Azure Dreams.cue`. The
supported image is the USA single-data-track **MODE2/2352** dump, not an ISO,
a PAL/Japanese release or a modified image. Its locked identity is:

| Input | Expected value |
| --- | --- |
| BIN size | 298,576,992 bytes |
| BIN SHA-1 | `fab68454be5e4e48f7a43ac797cc8c47325c6a20` |
| Executable | `SLUS_006.14` |

Check your image before setup:

```sh
sha1sum 'bin/Azure Dreams.bin'
```

Alternatively, point `AZURE_CLEAN_DISC` at your BIN when running setup. That
variable selects the BIN; it does not convert other disc formats. Retain the
matching CUE alongside your original image.

## 3. Provision tools and extract the disc

```sh
export CMAKE_BUILD_PARALLEL_LEVEL=4
nice -n 10 bash tools/setup.sh
nice -n 10 bash tools/setup.sh --check
```

Setup needs network access on its first run. It creates `.venv/`, installs
splat and test dependencies, downloads and hash-checks the seven stock GCC
drops, connects the vendored maspsx assembler frontend, and builds the pinned
mkpsxiso/dumpsxiso with the repository patch. It verifies the disc hash and
extracts the executable into `baserom/` and overlay containers into
`work/disc/`. These local inputs and outputs are ignored by Git.

Read any `GAP:` messages before continuing. A nonzero exit means setup is
incomplete. `--check` checks an already provisioned tree and does not download
missing dependencies. It also runs the vendored maspsx tests when pytest is
available.

### Optional genuine assembler comparison

For native translation units, the build can additionally compare maspsx/GNU
output with genuine **ASPSX 2.79**. Supply it from your own Psy-Q SDK. Setup
copies only the hash-pinned assembler and obtains the open-source wibo loader;
it neither supplies nor downloads the proprietary SDK.

Set `PSYQ_DIR` to your SDK directory, then run before configuration:

```sh
nice -n 10 bash tools/setup.sh --psyq "$PSYQ_DIR"
nice -n 10 bash tools/setup.sh --check --psyq "$PSYQ_DIR"
```

The pinned assembler is from SDK 4.4 (4.5 has the same file). The original was
probably the earlier 2.67 (inferred); both give the same result here. SDK headers,
libraries, compilers and linker are not used. See the exact filenames, hashes
and local-loader option in [Psy-Q setup](TOOLCHAIN_PSYQ.md).

Without these inputs, Make records `maspsx_only`. A retail match from that
build does not establish genuine assembler comparison. Native diagnostic
window gates that require genuine comparison fail if the inputs are absent.
Rerun `make configure` after installing or changing them.

With the images built, `make genuine-check` holds the C objects of the
executable and the overlays against ASPSX: the same instructions and relocations
in each function. The compressed menu program has its own target,
`make decoded-genuine-check`. Neither is a part of `make check`. A first run takes minutes; later runs
judge only the units whose object, recipe or assembler tools changed. The
version is 2.79, or the older 2.34 for sources whose recipe names it, where that one
can run ([Psy-Q setup](TOOLCHAIN_PSYQ.md)). Where it cannot, 2.79 takes its place,
and a difference is accepted only for a unit in the list
`tools/fidelity/genuine_accepted.tsv`.

## 4. Configure, compile and compare

```sh
make configure
make -j4
make check
```

`make configure` generates the managed build views (`build_slus/`,
`build_ovl/`) and `build/build.mk` from the registered sources and recipes.
Any later `make` regenerates them by itself when a configure input changes or
when a source file under `src/` or `include/` is added, deleted or renamed
(`tools/source_set.py` keeps the list in `build/.state/source-set.txt`).
`make -j4` builds the images with at most four Make jobs. Compilation commands
run with reduced priority. `make check` rebuilds outdated products, compares
the images with your disc, and writes `build/check.json`. Success prints
`MATCH` lines and a final `CHECK N/N images SHA-1 MATCH` summary. A mismatch
prints `DIFF` with the image, offset and symbol information and returns failure.

A clean configuration and build can take substantial time and disk space.
Generated source views and build products belong in their ignored directories;
edit the source resolved by [the layout tool](LAYOUT.md#find-the-file-of-a-row), rather than a
copy under a build view. These commands build registered images, not a new
playable disc image.

## What the check proves

The build covers SLUS, MAIN, OVMOVIE, the two resident engines, the town views
and the dungeon banks. Additional `check_<recipe>` and
`check_place_<id>` images exercise compiled recipes and registered placements
outside those extents. These extra images are diagnostic layouts, not claims
that the game loads those combinations at runtime. The last line of
`make check` says how many images there are; [STATUS.md](../STATUS.md) says how much of the code they cover.

The checker:

- verifies the five disc containers against their registered sizes and hashes,
  then compares each image with its corresponding disc slice;
- checks that objects bind their current recipe, source/include inputs, tools
  and hashes, and that images bind their actual link inputs;
- refuses omitted images, unused compiled recipes, uncovered registered overlay
  rows and inputs changing during the check;
- separately compares loaded compiler-local switch-table contents, even when
  an image imports the table's bytes;
- records the actual assembler mode and content-bound results in
  `build/check.json` for quality accounting.

Explicit imported gaps copy unresolved bytes from your disc. They match by
construction and remain separate from compiled C, assembler and library bytes
in origin accounting. Matching every image proves the covered output bytes;
it does not prove complete C reconstruction, original source recovery,
historical linker recovery or runtime overlay exclusivity. Readability levels
L4/L5 add module/header and source-quality requirements. See
[quality definitions](PLAN.md), [fidelity limits](FIDELITY.md) and
[coverage accounting](LINK_LISTS.md).

## Working on the source

After editing source, run `make -j4` and the relevant checks. Existing source
and header edits rebuild their consumers; a shared header or shared TU can
affect several images and containers. `make` also
notices added and removed files. After a change of SDK inputs run `make configure`. Configuration and proof use content digests.
A receipt is accepted after its recorded inputs and image outputs are checked
against the current tree. See
[CONTRIBUTING.md](../CONTRIBUTING.md) for candidate checks and evidence.
[Build internals](maintainer/BUILD_INTERNALS.md) explains the caches, the proof of a
single edit without a full build, and the landing.

## When something fails

| Symptom | Next step |
| --- | --- |
| Setup reports a wrong disc SHA-1 | Check the region, dump format and locked hash; supply an unmodified supported image |
| Missing `yaml`, `splat`, MIPS assembler or compiler | Install the host packages, rerun setup, then `--check`; splat belongs in `.venv/`, PyYAML must also import under `python3` |
| Genuine assembler input is missing or has a wrong hash | Follow [Psy-Q setup](TOOLCHAIN_PSYQ.md); verify the pinned version and configure again |
| Generated view or input stamp is stale | Rerun `make configure`, then build; edit the source authority rather than generated copies |
| `DIFF` after a source or type change | Keep the evidenced compiler recipe; inspect the named row/image and reduce the change before retrying |

For a build bug report, include the revision, host/tool versions, command,
exit status and the first useful failure. Attach compact text logs; omit game
files, SDK files, binary dumps and local private paths. The
[contribution guide](../CONTRIBUTING.md#report-a-problem) distinguishes build
failures, reconstruction errors and preserved [game bugs](BUGS.md).
