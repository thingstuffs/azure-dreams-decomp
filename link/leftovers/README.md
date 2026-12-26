# Leftovers of development on the disc

The disc holds pieces that the game does not use: drafts, test programs, tables and text of the developers' tools.
The files here list where they are, with offsets, lengths, hashes and the reason. The bytes stay on your disc.
[Unused content](../../docs/guide/unused-content.md) describes them for readers.

| Folder | What it lists |
| --- | --- |
| [town/scene_drafts](town/scene_drafts/placements.json) | Drafts of town scenes |
| [town/debug_npc](town/debug_npc/placements.json) | A test character, stored twice |
| [town/test_shop](town/test_shop/placements.json) | A test shop, stored twice |
| [devkit](devkit/placements.json) | Tables and text of the developers' tools |
| [stale_images](stale_images/intervals.json) | Old copies of game code inside other files |

That nothing loads a piece comes from reading the code, not from watching the console. Two equal slices show only that
the bytes are equal. The groups overlap, so do not add their lengths. The [byte maps](../../docs/LINK_LISTS.md) count
every byte once. Code inside a leftover keeps its class there and is left out of the totals for game code.
`tools/leftover_audit.py` checks the extents against your disc and writes
[evidence/audit.json](evidence/audit.json). The first study is in `docs/evidence/r121w_ll6/`.

## Scene drafts

A table of 25 records at TOWN offset 0x564A0 leads to drafts of dialogue scenes. Only `S_flgtst` reads the table, and
no scene of the US or Japanese release calls it. The length of a draft is the top nine bits of its record's
first word times 2,048 bytes. The code is in
[cd_command_queue.c](../../src/engine/cd/cd_command_queue.c) (case 6). Records 7 and 8 share a sector.

Three more programs, at 0x834800, 0x83A800 and 0x844000, are built for address zero. Only the part up to the last
routine that has matched C is listed; their full length is not known.

## Debug character

TOWN 0x84E000 and 0x868000 hold the same 2,048 bytes: a character that offers a map choice and clears flags. A record
in the executable at 0x54AC8 points to the second one and gives its length. No caller of the routines that would
load it was found.

## Test shop

TOWN 0x80B800 and 0x84C000 hold the same 2,048 bytes: a general buy and sell program. The record at 0x54AD0 in the
executable points to the first. No caller was found here either.

## Developer data

| Item | Place in the TOWN file | What is known |
| --- | --- | --- |
| Symbol list | 0x80C000 to 0x82B914 | 678 records, 168 bytes of unknown use, then 2,909 records; each has a 32-byte name and a number |
| Scenario paths | 0x7F877C to 0x7F8894 | A table of file paths |
| Debug types | 0x862B00 to 0x863900 | Type tables of the SDK |
| Assembler source | from 0x82E800 | Text up to the first zero byte |
| Linker command | from 0x832838 | Text up to the first zero byte |

## Old copies

`stale_images/intervals.json` lists ranges that hold old copies: town code and pieces of a disc formatter inside
the dungeon file, and a piece of MAIN inside the town file. Four of its entries are compiled data of the scene images around
them, listed for completeness and not counted as leftovers.

The town code stands at the same offsets in both files, each piece up to the end of a sector: the build left it there when
it wrote a shorter dungeon part over an older file. For the seven pieces between 0xBDD4 and 0x4E000 and at 0x8EB154, a
search of the dungeon file and the executable found no call, stored address or load record that enters them. It did not
cover packed tables, compressed data or addresses made at run time. Where the town has the same routine at the same
address, one source file serves both, and the link lists place the dungeon copy from it.
