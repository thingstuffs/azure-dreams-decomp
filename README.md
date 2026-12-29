# azure-dreams-decomp

Readable C reconstruction of *Azure Dreams* for PlayStation, NTSC-U
(`SLUS-006.14`), checked against a user-supplied disc. This is independent
community research, unaffiliated with Konami.

**Bring your own disc.** No disc images, extracted game files, retail binary
dumps, compiled objects or Psy-Q SDK are distributed. Reconstructed C includes
initialized game tables; those remain game material and the project licence
does not grant rights in Konami's work. See [NOTICE](NOTICE) and
[LICENSE](LICENSE).

## Where it stands

Every function and data row that is registered compiles to the bytes on the disc, and almost all of the game's
own code is C. The rest is Sony's library and a few bytes of hand-written assembler. What is open is mostly meaning: types, prototypes
and casts.

<!-- generated:status -->
As of landing 294, from [STATUS.md](STATUS.md):

| Measurement | Result |
| --- | --- |
| Registered functions and data rows | 21,620, together 8,264,460 bytes; `make check` compares all of them with the disc |
| Code | 8,006,148 bytes, of which 7,947,272 (99.3%) are C and 58,868 are Sony library code kept as assembler |
| The executable alone | 225,000 bytes of code, 170,140 of them C and 54,852 library code |
| Compressed menu program | 58,088 bytes built from C and compared after unpacking |
| [Quality level](docs/PLAN.md#quality-levels) L3 or better | 87.8% of the registered bytes |
<!-- /generated -->

A match says that the bytes are right. It does not say that a name or a type is what the developers wrote.
Names describe what the code shows. Bytes that no C covers are copied from your disc during the build, and
they are counted apart: every byte of the five game files has a class or is listed as unclassed.

| Where the bytes belong | Bytes |
| --- | --- |
| Disc census, 50,952,192 bytes | **7,967,175** with C, **42,627,941** in checked classes, including **94,571** in bounded reads with opaque contents, **170,221** in declared classes, **186,855** unclassed |

[What the check proves](docs/BUILD.md#what-the-check-proves), [the quality levels](docs/PLAN.md) and the
[disc census](docs/evidence/physical_coverage.md) explain these figures.

## New here

1. [Build it](docs/BUILD.md) with your own disc, or skip this: reading needs no disc.
2. [See how the tree is organised](docs/LAYOUT.md).
3. [Follow one change from start to finish](docs/WORKED_EXAMPLE.md).
4. [Look up a word](docs/GLOSSARY.md) when it stops you.

[All pages](docs/README.md) are listed by what you want to do.

## Build

<a id="quick-start"></a>

Use Linux x86_64. Follow [the clean-machine steps](docs/BUILD.md) for host
packages, disc format and tool provisioning. Once prerequisites are installed,
put your NTSC-U BIN/CUE in `bin/` as `Azure Dreams.bin` and `Azure Dreams.cue`,
then run from the repository root:

```sh
bash tools/setup.sh
bash tools/setup.sh --check
make configure
make -j4
make check
```

Setup provisions the tools pinned in [the toolchain lock](tools/toolchain.lock.json)
and extracts your disc. For genuine ASPSX comparison of native translation
units, supply the assembler from your own [Psy-Q SDK](docs/TOOLCHAIN_PSYQ.md)
before configuration. Without it the build records `maspsx_only`; a matching
image alone does not claim genuine assembler comparison. The repository neither
includes nor downloads the proprietary SDK.

## Read the code

[The mechanics guide](docs/guide/mechanics/README.md) explains combat, levels, familiars, items, dungeon
generation, monsters and the town, with links to each function. There are pages on the
[save file](docs/guide/save-data.md), on [content that is never used](docs/guide/unused-content.md) and on
[oddities](docs/guide/oddities.md).

| Source folder | Read |
| --- | --- |
| `src/slus/` | No C, only the generated [row index of the executable](src/slus/INDEX.md); its code is in `src/engine/` (see the [SLUS guide](docs/guide/slus.md)) |
| `src/engine/` | [Shared game systems](docs/guide/engine.md) |
| `src/frontend/` | [Card menus, settings and MAIN's card server](docs/guide/frontend.md) |
| `src/sdk/` | C of two routines of Sony's sound library that no release at hand has (see the [SLUS guide](docs/guide/slus.md)) |
| `src/main/` | No C, only the generated [MAIN row index](src/main/INDEX.md); most of MAIN's code is in `src/frontend/`, and it shares a few menu files with the town (see the [MAIN guide](docs/guide/main.md)) |
| `src/town/` | [Town scenes, people and shops](docs/guide/town.md) |
| `src/dungeon/` | [Floors, actors and monsters](docs/guide/dungeon.md) |
| `src/ovmovie/` | [OVMOVIE playback and display restoration](docs/guide/movie.md) |

Look up the file of an old address name without a disc:

```sh
python3 tools/source_layout.py path town/func_800A201C
```

[Known game bugs](docs/BUGS.md) maps player reports to code and retains credit
to the adrando randomizer guide and the Azure Dreams community.

## Remaining work

<!-- generated:remaining-work -->
As of landing 294, from [its account](docs/landings/accuracy_294.md):

| What is open | Count |
| --- | ---: |
| Pointer casts | 116 |
| Prototypes | 52 |
| Record types | 30 |
| Unions | 0 |
| Data types | 33 |
| Casts in macros | 2 |
| Together | **233** |
| Unclassed disc bytes | 186,855 |
<!-- /generated -->

| Item | What is counted |
| --- | --- |
| Pointer casts | Casts of pointers in the C that stay open until the value has its proper type |
| Prototypes | Functions whose prototype is not settled |
| Record types | Structures not yet brought together in one definition, such as layouts made by a tool |
| Unions | Unions without proof that their members describe the same object ([policy](docs/union_policy.md)) |
| Data types | Global data whose type is not settled |
| Casts in macros | Pointer casts inside a macro, counted once |
| Unclassed disc bytes | Bytes that the [disc census](docs/evidence/physical_coverage.md) has not assigned; reported beside the total |

[Open work](docs/OPEN_ITEMS.md) shows how to find examples.

## How changes land

Changes reach `master` as landings. A landing is one commit whose images were
all checked against the disc. Its message gives the remaining-work counts
before and after and the checks it ran, and it adds an account file under [docs/landings/](docs/landings/) with the full detail:
changed files, record and declaration changes, casts, and what stays open.
The landing also regenerates [STATUS.md](STATUS.md) with `tools/status.py`.

## Contribute and credit

[CONTRIBUTING.md](CONTRIBUTING.md) explains how to support names and types,
prove changed bytes, and report a problem in the reconstruction. Keep source
readable, names short and meanings grounded in evidence.

Community foundations include **Azure Dreams De-Randomizer** (address/table
findings; no code copied) and **sotn-decomp** (structure vocabulary). Build and
research tools include splat, m2c, maspsx, decompals old-gcc, mkpsxiso,
spimdisasm and GNU binutils. Full credits and rights are in [NOTICE](NOTICE).
Original project work is under [The Unlicense](LICENSE); third-party parts
retain their licences.
