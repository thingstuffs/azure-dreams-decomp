# Open work

<!-- generated:remaining-work -->
As of landing 289, from [its account](../docs/landings/accuracy_289.md):

| What is open | Count |
| --- | ---: |
| Pointer casts | 427 |
| Prototypes | 261 |
| Record types | 134 |
| Unions | 5 |
| Data types | 113 |
| Casts in macros | 16 |
| Together | **956** |
| Unclassed disc bytes | 186,855 |
<!-- /generated -->

The [newest landing account](landings/) has a section "what stays open". Pick something small: one function, one record
or one name. Correcting a page or a comment is welcome too and needs no disc.

| Kind | How to find examples | What to bring |
| --- | --- | --- |
| Pointer casts | `rg --max-filesize 4M -n '\((s8\|u8\|s16\|u16\|s32\|u32\|void) \*\)' src/town/shop` | The type of the value that is cast, shown by all its users |
| Prototypes | `rg --max-filesize 4M -n 'Unprototyped:' src include` lists accepted exceptions; an open one has no such mark | What the routine reads and what its callers pass ([typing tools](../tools/typing/README.md)) |
| Record types | `rg --max-filesize 4M -n 'S_[0-9A-F]{8}' include` and the files in `include/records/` | Offsets, widths, signs and the proof that it is the same object ([shared types](TYPE_CONSOLIDATION.md)) |
| Unknown fields | `rg --max-filesize 4M -n 'unk_[0-9A-F]+' include/shared` | Every place that reads or writes the field |
| Unions | `ledger/unions.jsonl`, status `unproven` | Proof that both members describe one object ([union policy](union_policy.md)) |
| Names | `python3 tools/evidence.py show town/func_8032F844` prints what is known about a row | A string, a table, the callers or the use of the data ([choosing a name](EVIDENCE.md#choosing-a-name)) |
| Unclassed bytes | [The disc census](evidence/physical_coverage.md) | The code that reads them, with start and length |

A search finds places to look at. Not every hit is open: some casts are needed, and a `BYTES:` comment beside a line
says that plainer C was tried and gives other bytes.

Before you start, look for earlier attempts in the [decision record](history/decisions.md) and in
[evidence/](evidence/). Old lists can name work that is finished. When you stop without a result, say what you tried;
that helps the next person. [One change from start to finish](WORKED_EXAMPLE.md) shows the way from edit to proof.
