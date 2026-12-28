# Decisions

Rulings that shape the source and that other pages, comments and tools cite by number. Each entry says what holds and
why. The [full record](history/decisions.md) has all of them in the words of the day, with the measurements behind
them, the ones that were tried and refused, and the ones that later rulings replaced.

A ruling can change when evidence speaks against it. Bring the evidence, not only the wish.

## What counts as proof

**71. `make check` is the proof.** The build compiles everything and compares every image with your disc. That
replaced a set of certificates for single modules. [What the check proves](BUILD.md#what-the-check-proves).

**47, 48. A jump and a call are not always tricks.** One system jump in the main program is really a computed jump, and
a real call that the bytes show is not counted as a disguised jump.

**49. The older assembler is a real tool of the game.** Some town files match only with Sony's assembler 2.34. That is
evidence about the game, not a workaround.

**66. Details that no byte shows.** Sometimes the bytes prove a structure but not one of its values, for example an
extra `case`. The source keeps the structure with a possible value and a comment that says so.
`ledger/unrecoverable_details.jsonl` lists the cases.

## Odd C that the bytes require

These forms are allowed only with the evidence of the retail bytes, and only after plainer C has failed.

* **36, 39.** A test with two equal arms, or a change that changes nothing, on a field that the game really reads.
* **44.** An address of a page written as a number, where the order of the loads proves it.
* **45, 46.** A branch without effect, or one that is never taken, when a value that the game loads can be explained in no other
  way. Decision 46 has extra conditions; read the record before you use it.

## Files and names

**61, 65. The tree is sorted by subject.** The top folders of `src/` are parts of the game; below them come subjects,
then files named after what they do. No folder is named after a bank, a floor or an address. Names found on the disc
are kept as they are. All other names are plain English in `snake_case`, without a prefix for the program.

**63. Details of names.** Data is named like functions, types are in `PascalCase`, macros in `UPPER_SNAKE_CASE`. When two
names collide, the later address gets `_2`.

**72. A file is what the original file was, if the bytes say so.** Functions that share one copy of a string come from
one file, with everything between them. Other groups are inferred from order, compiler and private data. One file has one
compiler recipe and one declaration for each thing. Where functions of one file need different recipes, a
[partition](MODULES.md#partitions) gives them to separate inputs. [How it is done](LAYOUT.md).

**70. Two texts of one function.** If a function exists alone and as part of a whole module, the text of the module
counts.

**75. One source for all copies.** The programs on the disc contain many copies of the same function at other
addresses. Each has one file in `src/`, and a [link list](LINK_LISTS.md) places it wherever the disc has it.

## Types and headers

**73. An object and its records are separate.** An object is a small header followed by a body that depends on its kind.
Position, sprite and actor data are records of their own (`ObjectPosition`, `ActorRecord`, `PlayerRecord`).

**74. One header owns each declaration.** Prototypes stand in the header of the folder that defines the function. Data
stands in the header of its definition. Functions of Sony's library have our own declarations in `include/sdk/`;
nothing is copied from the SDK. A declaration that cannot move without changing bytes stays where it is, with its reason.

**54. Prototypes of library functions** follow the published PsyQ prototype unless a matched call shows another one.

## What is counted

**55. Sony's library is library code.** It is counted apart and is no work for decompilation, unless C for it is already
here.

**57. Bytes that are no code** get a class even when their format is unknown. Bytes that still have none are counted as unclassed. The format is worked out only where C
reads the bytes or a loader is found. [The disc census](LINK_LISTS.md).

## What stays out of the repository

**60, 67. No game data.** Git holds no binaries, pictures, sound, or bytes copied from the disc, only offsets, sizes and
hashes. Tables that the game's own source must have held as initialised C are source and stay.
