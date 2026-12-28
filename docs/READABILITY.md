# Readability score

`tools/readability/score.py` reads the C files and gives each function points for things that make it hard to read. It
helps to choose what to clean next. It does not judge whether the code is right, and a high score does not mean that
the C can be written better with the same bytes.

```sh
nice -n 10 python3 tools/readability/score.py --root . --out build/readability
```

It needs neither a disc nor a compiler and takes seconds. Look at these files under `build/readability/`:

| File | Content |
| --- | --- |
| `scores.tsv` | Every function with its measures and scores |
| `queue/` | One list per kind of problem, the most useful function first |
| `tidy_misses.tsv` | Long functions that the older score called tidy and that score worse now, the worst 30 |
| `duplicates.tsv` | Equal passages of at least eight lines |

## What gives points

| Measure | Points |
| --- | ---: |
| Byte pointer plus a number, such as `(u8 *)p + 0x24`; `M2C_` macros count 12 | 8 |
| `goto` | 8 |
| Pointer cast | 3 |
| Function that is named by its address | 5, and 2 for each use of a name with `func_`, `D_` or `unk_` |
| Name left by the decompiler, such as `temp_v0` or `arg1` | 1 |
| Number in an assignment or comparison, except 0, 1 and -1 | 2 |
| Braces deeper than two levels | 4 per level, at the deepest place |
| Length above 40 lines | 2 per 40 lines |

The second version adds patterns from `ledger/readability_oddities.jsonl`: numbers as offsets or addresses, local copies
of a record type, shifts that stand for a sign extension, `do { } while (0)`, double casts, repeated passages and states
written in hexadecimal. A new pattern is a new line in that table.

One line can count under several measures. Comments and macro definitions are not read. Strings count only in the search for repeated
passages. Both sides of an `#if` are read. Do not compare totals of the first version (`v1_score`) with totals of the second.

The current number of files and named functions is in the [reader guide](guide/README.md#counts-and-identities). The
[remaining-work count](OPEN_ITEMS.md) is a different measure: it counts what is not settled, not what is ugly.
