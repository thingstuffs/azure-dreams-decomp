# Typing tools

These programs find and check types: prototypes, record layouts, casts and field signs. They only propose. A
change counts when the compiled bytes stay the same and the reason for the type is written down
([type consolidation](../../docs/TYPE_CONSOLIDATION.md)). Each program explains its options with `--help`.

| You want to | Start with |
| --- | --- |
| Check that an edit leaves the objects alone | `tu_identity.py` |
| Settle one prototype per routine | `sig_solver.py`, then `sig_batch.py` |
| Replace generated record views by a shared type | `field_census.py`, `layout_census.py`, `layout_swap.py` |
| Find out which callbacks get the same object | `object_kinds.py`, then `param_retype.py` |
| Remove pointer casts in one folder | `cast_wave.py` |
| Compare declared signs and widths with the disc | `access_census.py` |
| Follow types through calls and assignments | `type_flow.py`, `type_flow_solve.py` |

Most of them need the toolchain, and those that compare objects need a finished build.

## One prototype per routine

The solver writes one prototype into the header that owns the routine and removes the other declarations. Bytes
decide. Two rules apply:

- **Width.** Prefer the narrow type. When callers need different return widths, publish `s32` or `u32` and narrow
  inside the definition (`return (s16)index;`).
- **Exceptions.** When no single legal prototype exists, the caller keeps its own declaration with the comment
  `/* Unprototyped: reason */`, and the name gets a row in `ledger/prototype_floors.jsonl`.

| Program | What it does |
| --- | --- |
| `abi_facts.py` | Reads from the built objects which arguments a routine takes, what it returns and how callers use the result |
| `sig_census.py` | Lists every definition, declaration and use |
| `sig_probe.py` | Compiles each caller with a candidate prototype and compares the objects |
| `sig_consensus.py` | Decides: the definition's prototype, the width rule, or a refusal with its reason |
| `sig_batch.py` | Applies the decisions of many headers, proves them together and takes back what fails |
| `sig_txn.py` | The same for one header |
| `floor_arity.py` | Sorts the exceptions where callers disagree on the number of arguments |

```sh
python3 tools/typing/sig_solver.py solve --header include/dungeon/item.h --out runs/item --workers 4
python3 tools/typing/sig_batch.py --batch runs/item --out runs/item/txn --record-floors --workers 4
nice -n 10 make -j4
```

Start from a committed tree whose build is current. `runs/item/txn/batch.json` lists what was applied, what was
taken back and why.

Look at these points in the result:

- Each exception must fit its reason. `phantom_arguments`: the caller passes more than the routine reads.
  `param_width` and `return_width`: the caller's bytes need its own width. `pointer_kind`: a pointer on one side, a
  number on the other; the definition needs a better type first.
- No cast was added at a call, and no definition changed except by the width rule.
- No generated name (`S_` and an address) went into a feature header.

### Library prototypes

Each routine of Sony's library has one prototype in `include/sdk/`, written for this project from the
documented interface. The table in `tools/headers/extra.py` holds them and `tools/headers/extern_bulk.py` adds them.
Do not append one by hand: a file that already declares the name differently stops compiling.

### Address names

`tools/headers/address_names.py` finds calls written with an address, such as `func_8002421C`, and replaces
the address with the name of the routine that the call reaches in the game.

```sh
python3 tools/headers/address_names.py plan --scope src/dungeon/item --out runs/names
python3 tools/headers/address_names.py screen --plan runs/names/plan.tsv --out runs/names
python3 tools/headers/address_names.py apply --plan runs/names/plan.tsv --hold runs/names/holds.tsv
```

`plan` needs a current code map (`tools/codemap/codemap.py`). A name qualifies when all calls of the file to that
address reach the same routine and the name links to the same address. When the call
reaches a copy of the routine in the caller's own image, `apply` also writes a
[copy link](../../docs/LINK_LISTS.md#same-image-copy-links).

## Signs and widths from the disc

`access_census.py` matches each access to a field in the C with the load or store in the compiled code, which is
equal to the disc. The opcode then shows the width and, for bytes and halfwords, the sign.

```sh
python3 tools/typing/access_census.py --out runs/access --source src/dungeon/effect/update_directed_or_scattered_particle.c
```

A match needs the same source line, register, offset, width and direction, and only one candidate on each side.
Anything else stays `unmapped` or `ambiguous` with a reason; it is never matched by order.

| Output | Content |
| --- | --- |
| `access_sites.tsv` | One row per access, with the opcode or the reason why there is none |
| `access_disagreements.tsv` | Fields whose declared sign differs from most loads |
| `shared_field_signs.tsv` | Votes per field of the actor, town object and node header records |
| `width_mismatches.tsv` | Matched accesses whose width differs from the declared field |
| `access_summary.json` | Totals. Read a percentage of agreement only together with the share of accesses that were matched |

Word loads and stores have no sign and do not vote. A vote is a reason to look, not a reason to change: the change
still needs its proof. `view_match.py` ranks records whose layout fits a view. A fitting layout does not prove
that it is that record.
