# azure-dreams-decomp

Readable C reconstruction of *Azure Dreams* for PlayStation, NTSC-U
(`SLUS-006.14`), checked against a user-supplied disc. This is independent
community research, unaffiliated with Konami.

**Bring your own disc.** No disc images, extracted game files, retail binary
dumps, compiled objects or Psy-Q SDK are distributed. Reconstructed C includes
initialized game tables; those remain game material and the project licence
does not grant rights in Konami's work. See [NOTICE](NOTICE) and
[LICENSE](LICENSE).

## Current status

Measured at `dce2eb55fd` from [generated status](STATUS.md), the
[disc census](docs/evidence/physical_coverage.md) and the
[readability census](tools/readability/score.py). The ownership row is from
the report recorded at `a2a6b38c13`:

| Measurement | Result |
| --- | --- |
| Registered function and data rows | **21,692**, covering **8,285,440 bytes**; all of them lie in the matched images of the next line. **21,098** also have a first score of their own; the other **594** were registered later without one |
| Registered build images | **1,494/1,494** matched in the recorded image proof |
| Overlay code reconstructed as C | **7,779,672 of 7,781,272** classified code bytes (99.98%) in MAIN, TOWN, DUNGEON and OVMOVIE; the other 1,600 are Sony library code kept as assembler. SLUS: 170,172 of 225,000 code bytes, with 54,804 library bytes and 24 bytes of hand assembler (41 functions of Sony's sound library, 10,932 bytes, once held as C, are now counted as library code; the build still matches byte for byte) |
| Compressed menu program | **431** functions built from C and compared with the disc's compressed streams; **2,104** bytes (text 1,964, alignment 128, data 12; no code) are still imported from your disc |
| Readability levels, by registered bytes | **L3 87.8%** ([the levels](docs/PLAN.md#quality-levels)); **zero pin sites** |
| Source census | **5,951 C files + 2 local headers**, **8,556 function definitions**; **8,534 (99.7%)** have names other than address placeholders |
| Disc census, 50,952,192 bytes | **7,962,721** with C, **42,704,992** in checked classes, including **94,567** in bounded reads with opaque contents, **97,624** in declared classes, **186,855** unclassed |
| Ownership report (report only, no gate; recorded at `a2a6b38c13`) | game code without C: **0** bytes; unknown bytes **16**; **14** stale lines; **16** open detector hits |

These measurements have different denominators. The overlay C figure covers
classified or estimated code bytes; the disc census covers all 50,952,192 bytes
it reads from the disc and assigns each to one class. A checked class has
evidence such as a table, loader rule or hash. The
[opaque subtotal](docs/evidence/physical_coverage.md#record-and-payload-checks)
counts bounded reads after removing earlier owners. It includes the directly
addressed scripts and variable card strings. Their contents still need
explanation or reconstruction. Other transfers may also contain opaque
data. Unclassed bytes remain open even
when a layout is recognizable. The ownership
report sorts code bytes into compiled C, recorded lines or unknown; it shows
the records agree with the tree and the disc, not that the list is final. The
source census counts physical spellings, including helpers and conditional
definitions, without expanding includes or multiplying placements. Names
describe evidence-backed behavior; they are not claimed to be recovered
original identifiers. See
[counting conventions](docs/guide/README.md#counts-and-identities) and
[readability methodology](docs/READABILITY.md).

A tree-wide rename has given records, functions and data names that say what
they hold or do. The compressed menu program is rebuilt from C and compared
with the disc (`make decoded-images`, part of `make all` and
`make check`; see [decoded images](docs/DECODED_IMAGES.md)). The disc census
and the [ownership check](docs/CLOSURE.md) say which bytes the tree owns and
which it does not yet.

Byte-exact means that compiled output matches the corresponding retail bytes.
The complete build also imports unresolved gaps, data and library spans from
your disc. Those imported bytes match by construction: an exact image does not
mean every byte was reconstructed as C. The build checks compiled recipes,
placements and compiler-generated switch-table contents; readability and
historical compiler fidelity have additional requirements. See
[build proof](docs/BUILD.md#what-the-check-proves), [quality levels](docs/PLAN.md)
and [fidelity limits](docs/FIDELITY.md).

## Remaining work

The registered images already match the disc, so most open work is making
the C say what the bytes mean. The goal is that every prototype is resolved,
every type is defined once, any cast left has a reason to exist, and every
disc byte has a class. The project tracks this with one measure, and each
landing reports it before and after the change. It counts:

| Item | What is counted |
| --- | --- |
| Pointer casts | Pointer casts in the C that are still open. A cast stays open until the value it casts has its proper type. |
| Prototypes | Function prototypes that are not yet resolved. |
| Record types | Structure types not yet settled into one definition, such as generated layout views. |
| Unions | Unions still open under [the union policy](docs/union_policy.md), which keeps a union only with proof that its members describe the same object. |
| Data types | Global data whose type is not yet settled. |
| Unclassed disc bytes | Bytes of the disc that the [disc census](docs/evidence/physical_coverage.md) has not yet assigned to C or to a checked or declared class. This is reported beside the others, not added to them. |

The first five are added together into one total. The descriptions above are
summaries; for the counts, read the newest account in
[docs/landings/](docs/landings/). Each account lists the counts before and
after, the changed files and the checks the landing ran.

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

## How changes land

Changes reach `master` as landings. A landing is one commit whose images were
all checked against the disc. Its message gives the remaining-work counts
before and after and the checks it ran, and it adds an account file under [docs/landings/](docs/landings/) with the full detail:
changed files, record and declaration changes, casts, and what stays open.
The landing also regenerates [STATUS.md](STATUS.md) with `tools/status.py`.

## Read the code

For how the game itself works (combat, leveling, familiars, items, dungeon generation, monsters, town), read
[the mechanics guide](docs/guide/mechanics/README.md), written from the code with links to each function.

Start with [the tree map](docs/LAYOUT.md) and [reader guides](docs/guide/README.md):

| Source folder | Read |
| --- | --- |
| `src/slus/` | [Executable and resident services](docs/guide/slus.md) |
| `src/engine/` | [Shared game systems](docs/guide/engine.md) |
| `src/frontend/` | [Card menus, settings and MAIN's card server](docs/guide/frontend.md) |
| `src/main/` | No C, only the generated [MAIN row index](src/main/INDEX.md); MAIN's code is in `src/frontend/` (see the [MAIN guide](docs/guide/main.md)) |
| `src/town/` | [Town scenes, people and shops](docs/guide/town.md) |
| `src/dungeon/` | [Floors, actors and monsters](docs/guide/dungeon.md) |
| `src/movie/` | [Movie decoder services](docs/guide/movie.md) |
| `src/ovmovie/` | [OVMOVIE playback and display restoration](docs/guide/movie.md) |

Folders describe source ownership. Stable row IDs retain disc-container and
address identities, so an ID need not resemble the current filename. Find the
editable translation unit without a disc:

```sh
python3 tools/source_layout.py path town/func_8008D54C
```

The [documentation index](docs/README.md) links deeper references.
[Known game bugs](docs/BUGS.md) maps player reports to code and retains credit
to the adrando randomizer guide and the Azure Dreams community.

## Contribute and credit

[CONTRIBUTING.md](CONTRIBUTING.md) explains how to support names and types,
prove changed bytes, and report a problem in the reconstruction. Keep source
readable, names short and meanings grounded in evidence. Check public links
with `python3 tools/docs/check_links.py README.md CONTRIBUTING.md docs/BUILD.md docs/LAYOUT.md docs/README.md docs/guide`.

Community foundations include **Azure Dreams De-Randomizer** (address/table
findings; no code copied) and **sotn-decomp** (structure vocabulary). Build and
research tools include splat, m2c, maspsx, decompals old-gcc, mkpsxiso,
spimdisasm and GNU binutils. Full credits and rights are in [NOTICE](NOTICE).
Original project work is under [The Unlicense](LICENSE); third-party parts
retain their licences.
