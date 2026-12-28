# Card library code in the development card program

MAIN and TOWN each hold a copy of a card program that was linked at 0x80400000
(see [the card server](devkit_card_server1.md)). The file offsets are the same
in both. At 0x271644 its libcard begins. Nine short objects of it were recorded
as library code before. Between them stood four routines in C:

| Routine | File offset | Object | Size | Equal bytes outside the address fields | Releases |
| --- | --- | --- | ---: | ---: | --- |
| `_card_clear` | 0x271684 | CARD.OBJ | 56 | 50 of 50 | 3.7, 4.0 |
| `InitCARD`, `StartCARD`, `StopCARD` | 0x2716DC | INIT.OBJ | 188 | 149 of 149 | 3.6.10, 3.6.11, 3.7 |

They are Sony's code, as their neighbours are, and are recorded as library code
in both files. CARD.OBJ of 3.6.10 differs in one byte, and INIT.OBJ of 4.0 is
another object, so 3.7 is the one release at hand that has both.

`python3 tools/library_signatures.py` holds the objects against the disc: by
the signature of the library, and every byte by a digest of the range. Their
jumps lead to libcard in the same program, and to `ChangeClearPAD`,
`EnterCriticalSection` and `ExitCriticalSection` in the development version of
the main program. That version is not on the disc. The three names are
read from INIT.OBJ of the executable (4.0), which makes the same calls in the
same order around `InitCARD2` and `StartCARD2`. In TOWN the copy ends at 0x271800, before
`_ExitCard`, `_patch_card` and `_patch_card2` are complete; those names are
read from the copy in MAIN.

The names of this copy carry the address, because the plain names belong to the
copy in the main executable.
