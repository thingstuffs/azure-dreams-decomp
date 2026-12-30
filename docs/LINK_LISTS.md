# Link lists and disc byte maps

A translation unit (TU) is one compiler input. Its home supplies the canonical
source; a placement reuses its object in another load image with evidenced
address bindings. Stable row IDs remain distinct even when they resolve to the
same physical source. See [how to find a file](LAYOUT.md#find-the-file-of-a-row).

`config/link/<container>/<image>.json` is the compilation catalogue.
`link/<container>/` is the complete public byte-map catalogue, including views
that overlap. Sum only the nonoverlapping physical roots listed in
`link/physical_roots.json`; summing every load view would count bytes repeatedly.
Large maps are split into numbered parts, and each row cites a rule of
`config/census/rules.json`. The [link folder](../link/README.md) holds them. `link/leftovers/` lists the
[leftovers of development](../link/leftovers/README.md) on the disc.

## Source placement and rebinding

A code entry records the row, TU, home, file offset, VMA, size and optional
bindings. The registry derives `source_row`; do not add it by hand. A fileless
placement must not retain a duplicate source file. The home source and recipe,
load evidence, relocation targets and complete destination window are all
part of verification. [Complete module placements](MODULES.md#complete-modules-at-a-second-place)
extend this model to supported whole TUs; cross-container homes remain outside
that backend's supported scope.

A home entry may carry `body_offset` when its registered extent starts with a
data prefix that its module keeps owning (a module member with `body_offset`;
the split record's `native_prefix_bytes` and the module member must agree, and
`tools/row_db.py check` enforces this). Its placements then copy only the
function body: each placement's size must equal the home size minus the prefix,
and rule 1 below maps the body entry, not the prefix start.

Address binding uses this priority:

1. The TU entry point maps to the placement VMA.
2. Explicit per-placement bindings apply.
3. A definition placed in the same image wins; for an address inside the home image only that image's own row counts. If more than one fits, the
   placement must bind it explicitly.
4. For an address inside the home image, a matching layout tag permits the
   evidenced image displacement.
5. The image symbol map applies.
6. Otherwise the symbol remains unchanged, such as a resident reference.

Rules 1-6 rebind placements only; a home unit links each undefined `func_<A>` at
the address in its name, unless a recorded copy link says otherwise.

### Compiler switch tables of row units

A row unit's switch tables are in its own object's `.rodata`. The image link places that section at the
address its `%hi/%lo` pairs resolve to in retail and compares its contents with retail. By default the
section is NOLOAD, and the image bytes there come from whatever else covers them. A record in
`config/overlays/<container>.switch_tables.jsonl` (`azure-clean.switch-table.v1`) gives the owner those bytes:
the record names the owner row, the table's container offset, address, size and section, and the data
rows it replaced. Its digest is that of the bytes on the disc; a record shorter than 16 bytes has `hash_size` 16 and the
digest of the 16 bytes from its start. Wherever the owner unit is linked in an image that contains the extent, the section is
loaded there as compiled bytes. If the section is larger than the record, GNU-as end padding is cut first
(`tools/build/slus_rodata_trim.py`: zero bytes below the alignment, with no relocation or symbol in them).
The link fails if a record's owner, section or address differs from the derived placement, or if an
image that contains the whole table links the owner without placing it. The replaced data rows and their C files are
retired (`ledger/link_data_retired.jsonl`). Alignment words between two tables of one owner are inside
the loaded span, so the owner's section emits them. Their decision-68c padding views (the 26
`config/link/<container>/word_*.json` files a record lists in `padding_words`) are kept as accounting
records that the owner's span also covers: the published byte census still labels those words padding.
The image link fails if compiled bytes cover any other linker-owned word, or if a listed word is not a
live word inside its record's span.

### Same-image copy links

The original overlays were each linked with their own copy of shared C, so a
call written with a function's own name reached the copy in the caller's
overlay. A home unit opts in per symbol through
`config/link/copy_links.json`
(`{"schema": "azure-clean.copy-links.v1", "units": {"<caller row>": {"func_<H>": "func_<X>"}}}`):
its reference to the callee TU's own symbol `func_<H>` binds to the single
instance of that TU inside the caller's load image, which must be a placement
at the recorded address `X`. The rule is recomputed at every image link
(`tools/build/mkbuild.py`), window compile and native port link; a second
instance, the home itself, a moved copy or an import the object lacks fails
the link. A window compile checks the rule in every load image that contains
the caller; a caller that no load image contains (a home row of a diagnostic
view that the build links on its own) is checked in the one view that
registers it at its offset. When several homes have address `H`, use
`"func_<H>": {"copy": "func_<X>", "source": "src/path/to/callee.c"}`.
The address and source path must identify one home.

A caller that no load image contains, or whose image holds several instances of
the callee, states the copy by its file offset as well:
`"func_<H>": {"copy": "func_<X>", "source": "<callee source>", "foff": "0x<F>"}`.
The link takes such a record only when a link list places an instance of that
home at `F`, running at `X`; the instance lies in the caller's own load (`X`
and `F` are equally far from the caller's address and file offset); and its
retail words are those of the home, apart from address fields that correspond
one to one. When other homes have these words too, what the routine reaches
decides: each address in the copy is compared with the one in each home, and
exactly one home must agree, the one that is named. It refuses when a word
differs, when two homes have the address, when several homes or none agree,
when the place holds the home itself, and when the retail container is missing.
`python3 tools/link/check_copy_links.py` applies the rule to all records and
finds calls that need one. It reads the names of a source per file, not per
routine, so a name that the file holds for another reason can hide a missing
record; the image build then finds it.

Unrecorded references keep their home address, so a home unit may
still call the home of a TU that also has a copy in its image. The record is a
link input, the link graph carries it as the TU identity's `copy_links`
attribute (`tools/link/graph.py sync-copy-links`), and
`tools/headers/address_names.py` (kind `placed_copy`) writes it when it
respells such a call. Native module callers keep their reviewed import
inventory instead.

Readable names do not choose bindings. Alias lowering retains canonical
address symbols; object rebinding replaces source-level relocation macros.
`tools/relink_lint.py`, run by `tools/row_db.py check`, rejects new relink-copy
text and checks the shrinking legacy allowlist.

The window gate compiles against the home's assembler evidence, rebinds the
object and checks the destination's linked retail bytes. Input fingerprints
cover the source/include closure and relevant image/home lists. A textual
declaration or an address shift alone proves neither storage ownership nor
runtime reachability.

## Complete byte maps

The `azure-clean.linklist.v1` semantic schema partitions an image's entire file
extent into positive-sized ordered entries, with no gaps or overlap. Sparse
legacy `v0` lists retain their narrower placement scope. Metadata entries are
accounting claims, not compiler inputs.

| Entry kind | Meaning |
|---|---|
| Code TU (no `kind`) | Registered code placement with its original row identity |
| `code_region` | Code evidence not represented by an additional registered TU |
| `data` | Evidenced type, or explicitly data awaiting typing |
| `asset` | Hashed slice derived from the contributor's disc |
| `padding` | Evidenced padding; the label alone prescribes no fill bytes |
| `leftover` | Independently evidenced leftover, not merely duplicate content |
| `unresolved` | Explicit unknown extent |
| `image` | Reference to a complete child image with matching geometry |

The seven census classes stay separate: `proven_code`, `library_code`,
`strongly_code`, `proven_data`, `noncode_typing_pending`, `padding_leftover`
and `unknown`. Strongly-code evidence is not decompiled C, and data awaiting
typing is not unknown code. A census label does not create a compiled function.

The compact `azure-clean.bytemap.tsv.v1` storage has a JSON header and columns
`o`, `n`, `k`, `r`, `h`, `x`: offset, size, kind, rule ID, asset hash and profile
reference. For a compiled row `x` holds the row ID, the home, the address and the
profile. Headers retain image geometry, census totals and repeated profiles.
Large maps use numbered TSV parts; those parts form one logical image. The
reader validates part completeness, metadata, geometry and census totals.
`tools/byte_map_format.py` implements the encoding; `config/census/rules.json`
defines evidence rule IDs. No retail payload is stored in these maps.

Validate the committed maps from the repository root, without a disc:

```sh
python3 tools/byte_map.py check --catalogue link --physical-roots link/physical_roots.json --complete-containers
```

The result checks all five physical containers. Individual load views may
overlap but must agree with their physical-root labels at interval boundaries.
This catalogue check validates the committed accounting; it does not recompile C.

## Reproducing the census

**Requires a user-owned US disc, Python 3 and the committed census inputs.**
With the disc at the setup path, run from the repository root:

```sh
python3 tools/census/regenerate.py --disc 'bin/Azure Dreams.bin' --output work/docs_census --check
```

The command verifies `config/census/snapshot.json`, extracts temporary
containers using ISO9660 records, checks their hashes, recomputes detectors and
precision gates, and compares the complete regenerated map file set with
`link/`. Success reports `diff empty`. The ignored output contains reports and
hash receipts; temporary retail containers are removed on exit. No compiler,
Psy-Q installation, private workflow directory or analysis cache is required.
Read [the census implementation notes](../tools/census/README.md) for detector
precedence and the distinction between accepted and stale read evidence.

For extraction of catalogue assets, also requiring the disc:

```sh
python3 tools/extract_assets.py --catalogue link --disc 'bin/Azure Dreams.bin'
```

The extractor supports ISO/2048 and raw MODE1/MODE2 images, verifies slice hashes
before publishing, and writes under ignored `work/assets/`. An output override
must remain within that asset directory. Do not commit these extracted files.

## Load evidence and linker-owned words

Outside solved rowbase regions, an image may bind a tracked
`ledger/instance_load_regions.jsonl` record by hash. Its container, bounds,
base/delta and placement must agree. A solved region still requires its normal
promotion proof. Static linked-base evidence does not establish runtime execution.

One-word header, entry-point and padding records can be owned by the link list
rather than a C TU. They require the exact aligned four-byte extent, a hash of the 16 bytes at that place,
`container-slice-v1` extractor and canonical symbol bindings. The gate derives
the bytes from the user's container, rejects overlapping ownership, and includes
the resulting symbols in row and final links. `link_data.json` records each
window's contribution; `ledger/link_data_retired.jsonl` preserves retired IDs.
These words do not acquire synthetic function identities.

[Leftover reviews](../link/leftovers/README.md) distinguish slice identity from
unreachability and shared compiled ownership. Detailed layout/publication
rulings remain in [the decision record](DECISIONS.md).

### Disc-backed text objects

An imported text allocation uses a link-list data entry with the type
`Imported retail text`, a disc slice hash and one canonical data symbol at
the extent's load address. The image header declares its source-level
extern. The ledger check verifies the range, the canonical binding in
`config/names.tsv` and the exact declaration. The window exporter and
production image link verify the allocation's hash before using disc bytes.
