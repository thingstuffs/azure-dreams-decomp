# LIBPRESS in OVMOVIE.BIN

`OVMOVIE.BIN` holds three objects of Sony's picture decoder library LIBPRESS.
They are library code and data and are taken from the disc; none is C of this
project. Callers use Sony's names from `include/sdk/libpress.h`.

| Object | File range | Code | Data |
| --- | --- | --- | --- |
| LIBPRESS.OBJ | 0xED8..0x1638 | 1,888 bytes, 17 routines | strings 0x0..0xA9; tables and register pointers 0x1A3C..0x1B88 |
| VLC.OBJ | 0x1638..0x19D0 | 920 bytes, 2 routines | none; its first word and the nine words that save registers lie in the code section |
| TABLE.OBJ | 0x1B88..0x12B88 | none | decoding tables, 69,632 bytes |

The images do not prove these ranges. The build fills a library range from the
disc, so an image is equal whatever stands there. The comparison with the
library's signature proves them, and it can fail:

    python3 tools/library_signatures.py

`ledger/library_signatures.jsonl` has a line for each object, without any of
its bytes: the size, the address fields, the labels and one digest for each
routine. The program stops when a byte outside the address fields differs,
when a range is longer or shorter than its object, and when an address field
leads to no label of the object, no named library routine and no block of data
that belongs to the object. An object of data only has the size and one digest
of all its data. A line of code also has one digest of its whole range on the
disc, for the bytes that the linker filled in: the signature only asks where
those lead. The disc census runs it, so `make check` does. With
`--signatures DIR` it also makes each line again from the signature files of
the library releases, without the disc, and with `--libraries DIR` the sizes and
digests of the data from the library files.

## The code of LIBPRESS.OBJ

Compared with the function signatures of the library releases, whole object
against whole object. Address fields are left out of the comparison and
checked apart.

| Release | Result |
| --- | --- |
| 3.7 and 4.0 | all 1,599 bytes outside address fields are equal |
| 3.6.10, 3.6.11 | 11 bytes differ |
| 3.5, 4.1 and later | other code |

Each of the 129 words with an address field is decoded. Each jump inside
the object goes to a label of the object, each call out of it to
`ResetCallback`, `DMACallback` or `printf`, and each data address lies in the
two data ranges above. The code alone does not tell 3.7 from 4.0.

## The data of LIBPRESS.OBJ

No library file of 3.7 or 4.0 was at hand, so the data could not be compared
with the release itself. What was measured:

- The six strings are equal to copies on the disc of the 4.1 release.
- The two tables (264 bytes) and the 15 register pointers (60 bytes) are equal
  in the library files of 4.4, 4.6 and 4.7 and to copies on the 4.1 disc.
- Between them stands a record of eight bytes with a version word. The later
  releases hold their own number at that place, so the word here is read as
  4.0. This is a reading by analogy.

So the version is 3.7 or 4.0 by the code, and 4.0 by the version word.

## VLC.OBJ

See [the remnants](r121_remnants.md#ovmovie): all 920 bytes of the object
match, its first word and the save area included. Both belong to the code
section of the object, so one record holds the whole range.

## TABLE.OBJ: the decoding tables

The library file of 4.4 has an object `TABLE.OBJ` that holds data only, 69,632
bytes. All of them are equal to the range 0x1B88..0x12B88 of `OVMOVIE.BIN`. In
4.6 and 4.7 the object has only the last 67,584 bytes, equal too. No library
file of 3.7 or 4.0 was at hand, so the release that the disc has was not
compared.

`DecDCTvlc` reads the last 67,584 bytes. It loads their address, 0x80178B88,
and 0x80188B88, the starts of two tables. It indexes the first with 13 bits in
steps of 8 bytes, which is 65,536 bytes, and the second with 9 bits in steps of
4 bytes, which is 2,048 bytes. For the first 2,048 bytes of the object no reader
was found in the code of `OVMOVIE.BIN`.

## Why each range ends where it ends

| Range | First and last byte by |
| --- | --- |
| 0xED8..0x1638, 0x1638..0x19D0 | the size of the object in its signature |
| 0x1B88..0x12B88 | the size of the object in the library file of 4.4 |
| 0x1A3C..0x1B88 | the data section of the object in 4.4, 4.6 and 4.7: 332 bytes and 4 of padding. All are equal but the version word, which the comparison leaves out. The next object begins right behind them |
| 0x0..0xA9 | no library file: later releases have four strings, not six. The code of the object loads the start of each string, and the last one ends with the zero byte at 0xA8 |

`ledger/library_signatures.jsonl` has the sizes and digests that come from the
library files, and

    python3 tools/library_signatures.py --libraries DIR

makes them again. The program lists what still rests on the word of a line
alone: here the length of the six strings and the version word.

## What is not explained

The three bytes 0xA9..0xAC between the strings and the first routine of the
player belong to neither object. They stay without a class.

## Earlier state

The 17 routines were C before: a reconstruction that compiled to the same
bytes. It left `src/` because the object is Sony's, not the game's. Its
[allocations](ovmovie_libpress.allocations.md) and its
[members](ovmovie_libpress.membership.json) describe that state.
