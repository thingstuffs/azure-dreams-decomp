# Library code in the executable

The segments of `config/slus_006.14.yaml` that begin with `asm, psyq/` are
Sony's library code. They are taken from the disc. The build fills them from the
disc, so an equal image does not prove them. This comparison does, and it can
fail:

    python3 tools/library_signatures.py

`ledger/library_signatures.jsonl` has one line for each object, without any of
its bytes. The disc census runs the program, so `make check` does.

The signature says what the code is. It leaves out the bytes that the linker
filled in: of those it asks only that the address leads to the right place. So
each line also has one digest of all bytes of its range on the disc, and no
byte can change unseen. The digest says nothing about where the code comes
from.

## What was compared

- The 248 segments, 54,852 bytes, are 163 whole library objects; 12 zero bytes
  at the end of two objects lie outside the segments. Every byte outside the
  address fields is equal to the signature of the object.
- 162 objects are equal to release 4.0. One is not: `S_GVA.OBJ` is equal to 3.7.
- Every jump leads to a label of an object, or to one of three routines that are
  C here: `main`, `_SpuSetAnyVoice` and `SpuSetVoiceAttr`.
- Every data address lies in an area of its own library. Each library has its
  constants, its data and its memory apart from the others, in the order in
  which it was linked. Three addresses of LIBGTE lie before its table of sines:
  the code takes an index off first. The start code has ten addresses that the
  linker gives.

An area ends where the lowest and the highest address of the code lead, so it
says nothing about the true end of the last variable in it, and a variable of
the game between two of the library's would not show. The areas give no byte a
class.

## Borders that this comparison moved

| Object | Began at | Begins at | Why |
| --- | --- | --- | --- |
| libapi/C114 | 0x3D7CC | 0x3D7C4 | the version record stands before the routine |
| libgte/MSC00 | 0x37E88 | 0x37E80 | the same |
| libc/A63 | 0x3D610 | 0x3D608 | the same |

## Two routines of the library that stay C

From 0x30270 to 0x3E014 the objects follow each other without a gap, but for
these two routines:

| Routine | On the disc | 3.7 | 4.0 | 4.1 | 4.4 |
| --- | --- | --- | --- | --- | --- |
| `_SpuSetAnyVoice` (`S_SAV.OBJ`), 0x8005E4C4 | 712 bytes | 520 | 520 | 704 | 704 |
| `SpuSetVoiceAttr` (`S_SVA.OBJ`), 0x8005F134 | 1,548 bytes | 1,688 | 40 | 1,536 | 1,536 |

The names come from the library: `SpuSetReverbVoice` jumps to the first,
`SpuSetKeyOnWithAttr` to the second, and the library file of 4.4 says which
routines they call there. The disc has a state of the two that no release at
hand has, so there is no object to compare them with, and they are C. The
nearest is 4.1; 4.4 and 4.6 are the same there. The C is in `src/sdk/libspu/`:

| Routine | Words on the disc | Equal in 3.7 | Equal in 4.0 | Equal in 4.1 | Places that differ from 4.1 |
| --- | ---: | ---: | ---: | ---: | ---: |
| `_SpuSetAnyVoice` | 178 | 121 | 121 | 168 | 7 |
| `SpuSetVoiceAttr` | 387 | 202 | 4 | 332 | 28 |

## No other library routine found among the C

`SpuInit` (`S_I.OBJ`, 0x8005CA70, 32 bytes) stood as C until this comparison was
made routine by routine. It is short, and many small routines that only call
another one have the same few instructions. So equal bytes alone do not decide.
What the call reaches does: `SpuInit` calls `_SpuInit`, and its object lies
directly before that one.

The 1,073 routine starts of the executable from 0x80033AA8 to the library were
compared with every library routine of 16 bytes or more, in the releases from
2.6 to 4.7 that are at hand. 67 more begin with the bytes of some library
routine, all of them short:

- 61 call routines of the game only.
- Three call nothing and have four instructions.
- Three also call the library. `initialize_memory_card_services` and
  `audio_reset_sequence_subsystem` go on after the 16 equal bytes with calls of
  their own; `shut_down_spu_audio` calls two routines of the game first.

[The table](slus_library_shapes.tsv) names each with what it calls. None of them
is taken as library code.

The C routines that touch a library object were looked at once more, in the
executable and in the MAIN, TOWN and movie programs. They are the game's own.

A library routine in a state that no release at hand has would not show in this
comparison, as `_SpuSetAnyVoice` and `SpuSetVoiceAttr` did not.
