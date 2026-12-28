# Modules, partitions and placements

For maintainers. A **module** compiles several registered rows as one C file. A **partition** gives some
functions of a mixed file to another compiler input. A **placement** links an already compiled file at a
second address. All three say how this project builds the code. None of them proves how the original files
were divided: the link puts every piece at its known address, so a matching image does not test that.

| You want to change | Table | Code that checks it |
| --- | --- | --- |
| A module of the executable | `config/slus_modules.json` | `tools/build/slus_modules.py` |
| A partition of the executable | `config/slus_partitions.json` | `tools/build/slus_partitions.py` |
| A module of an overlay | `config/overlays/modules.json` | `tools/gate/overlay_module_gate.py` |
| A complete module at a second place | `config/overlays/module_placements.json` | `tools/gate/overlay_module_placements.py` |

Placements of single files are in the [link lists](LINK_LISTS.md). To find the file of a row, use
[the source resolver](LAYOUT.md#find-the-file-of-a-row). After any change here run `make configure`, `make -j4`
and `make check`. Certificates of single modules are no longer asked for.

## Modules of the executable

`slus` is the executable, `SLUS_006.14`. Its sources are in `src/engine/` and `src/sdk/`.

`config/slus_modules.json` gives each module its source, its members in order, its headers, its recipe and the
evidence for the grouping. One recipe holds for the whole file, so a trial of another recipe takes all members.
The rows keep their identities even when fewer files are compiled.

A module can own data as well: small data, zeroed storage, `.rodata` jump tables and `.data` tables. For each one
the table needs the symbol, section, size, offset and address, with evidence. An absolute or common symbol is
not owned storage. The digest beside an offset covers at least 16 bytes: for a shorter object it is that of the 16
bytes that end with it (`tools/build/retail_spans.py`), so the small variables of a zeroed area share one digest. Two steps
help where the storage does not lie in one piece:

- `data_pieces` names single small-data allocations that lie apart in the game
  ([evidence](evidence/gp_data_pieces.md)).
- `tools/build/slus_rodata_trim.py` cuts the padding that GNU `as` adds at the end of a section and the original
  linker did not ([an example](evidence/slus_script_opcode_handlers.md)).

`bash tools/build/build_slus.sh -j 4` builds only the executable and compares its SHA-1. It needs your disc but
not Psy-Q.

## Partitions

Some files hold functions that need different recipes or belong with different data.
`config/slus_partitions.json` gives such functions to other compiler inputs. The file you edit stays the same,
and so do the row identities; the parts are written below the build folder.

- Every function must be compiled exactly once over all parts. The check reads the finished objects, because a
  macro can create a function that a reading of the source misses.
- After an edit, check the moved functions and all that stayed behind.
- A file that has given away every function can retire. Delete it and add `"retired": "slus/<row>"` to its entry; without
  that the table is refused. The row stays in the ledger with its old extent, and every function it held must still
  have exactly one owner. Its path in `ledger/layout.jsonl` then names one of the files that took its functions.
- An owner made only of such parts has `partition_only: true`. It may own data, or it may serve only a recipe
  ([an example](evidence/sound_tu_code_partition.md)). It does not count as a module for the
  [quality levels](PLAN.md).

The [first partition](evidence/gp_e0_partition.md) and the
[change that put them into use](evidence/gp_partition_only/production_transition/README.md) are recorded as evidence.

## Complete modules at a second place

A descriptor in `config/overlays/module_placements.json` (`azure-clean.module-placements.v1`) has these
fields. When the literals lie apart it also has `allocations`, the full list of the pieces at
the second place.

| Field | Meaning |
| --- | --- |
| `key` | A unique snake_case name, different from every module key |
| `module` | The key of the module in `modules.json` |
| `image`, `home_image` | The image it is linked into, and the image of its home, both from `config/link/` |
| `recipe` | The recipe of the module, `cfg` and `row_asflags` |
| `members` | Every member in order, as `{home, row}` |
| `imports` | Every symbol the module refers to, with its value in the second image |
| `review`, `review_inputs` | Who the members are and why, and what that rests on; `pending` allows a trial only |

It accepts whole modules of one container and one recipe, whose members lie next to each other. Literals that lie
apart are accepted when each one moves by the same distance (`separated-literal-allocations-v1`). It refuses
zeroed storage, switch tables that lie apart, copies into another container and incomplete modules.

Imported data needs a stated size and an image map that contains it; storage that exists
only at run time must keep its address. A map that fits does not prove what the data
is. The linked module must equal the disc in full, with nothing masked.

## Tables of callbacks

Use the model `separated-symbolic-allocations-v1` when a module's code and its table of function pointers lie
apart. Define the table in the C file that owns it and declare it in that feature's header. A `const` table goes to
`.rodata`, a writable one to `.data`. A table of pointers alone is registered as a `function_table` row, a table of
records as a `descriptor_table` row. Its owner is a member of the same module.

- `function_pointers` slots hold plain tables: every word must be a full 32-bit reference to a registered function.
- `typed_records` slots hold records that mix callbacks with numbers. The header has the C structure; the table
  states each field, the stride, the count and how the end is known. A record needs at least one callback.

Numbers in place of addresses, casts and sums are refused, and so are missing or extra references. The first use is
`town_object_callbacks` in the window module. One pointer in an unknown record shows neither the size of a table nor
its type, so such data has to be understood first.

An existing module can also have a data prefix taken out of its first code row. `prefix_provenance` keeps the
original member, and the new rows divide the bytes exactly. This changes the accounts, not the bytes.
