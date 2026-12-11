# Physical byte coverage

The full `make check` compares the [summary table](physical_coverage.tsv)
against the census. To regenerate it, pass the linked executable and its GNU
linker map from the same build.

```sh
python3 tools/physical_census.py \
  --slus-map build_slus/build/slus_006.14.map \
  --slus-image build_slus/build/slus_006.14
```

`--write-readme` regenerates the disc census row of `README.md` from the
same totals, and `--check` refuses a README whose row differs.

The census checks the size and hash of each extracted container. It uses the
user's disc image at `bin/Azure Dreams.bin` or `AZURE_CLEAN_DISC` for the ISO
directory and sector reads. Use `--disc-root` to locate extracted containers
in another checkout. For SLUS, the tool checks executable equality and the
bounds of the linker's allocations against the disc executable's load header.
The `slus_executable_trailer` class covers bytes beyond that header's load
size where the linker map identifies imported asset inputs. The linked
executable reproduces these bytes from the disc. Within the load window,
the prefix of an asset crossing that boundary counts as `linked_asset`
where it does not already have verified zero-padding evidence. The JSON
import breakdown includes the full linker asset inputs, apportioned by
physical class. The check establishes the executable file boundary and
the reconstructed link input. The trailer's content is fill: all of its
bytes regenerate with the `generated_fill` generator from a state recovered
from its own first sixteen bytes. The class stays `slus_executable_trailer`.
What reads the trailer, if anything, remains open.

C ownership is the physical union of registered source rows and native
allocations. C placements are a subset of ownership. Explicit zero alignment
counts as padding. The checked asset and padding classes verify content at
recorded map or linker extents. The retail text class checks disc hash
windows, typed declarations, and the corresponding link or native module
allocations. The ledger integrity gate also checks the recorded cross-image
comparisons. `--json` includes the breakdown of imports and unclassed bytes.

The `untyped_data_hole` class records reviewed gaps among data, assets and
padding. Each record in `config/physical_census/untyped_holes.json` must match
one unresolved physical-map entry and an explicit disc hash window of at
least 16 bytes.
The census refuses overlap with C allocations or an earlier physical class.
The checks establish boundaries and byte identity. The gaps still lack type
and reader evidence. `--json` includes their extent counts. Retire an entry
when its extent gains a more specific owner.

Readers transfer whole sectors. A read class records that a transfer covers
an extent. Transfers can overlap each other, C allocations and separately
classified residue. The census counts each byte once, in the order of
`CLASSES`. Comparison of ISO sectors with the extracted file verifies the
extraction. The payload checks below cover specific reader bounds and fields.

`--check` prints `NOTE` rows after the totals. They describe the scope of the
closing code survey, including the limits of word signatures, registered call
targets, compressed-stream discovery and the remaining runtime upload case.
The census itself checks the physical partition. Decoded menu verification
uses its own image and coordinates.

## Repeated physical extents

The census compares the full copy ranges in
`config/physical_census/repeated_extents.json`. Two Dungeon ranges match
across 2 MiB. An OVMOVIE range matches the last 857,027 bytes of those
ranges. A second OVMOVIE range matches the final 176,128 bytes of SLUS.
All 60 reviewed Dungeon bank slots also occur in copy groups. Forty-two
additional Dungeon extents of the same size have matching copies. The
comparisons establish byte equality. The origin and use of the copies
remain open.

`--json` reports the unclassed bytes inside these ranges for each container
as `unclassed_bytes_in_verified_copies`. `--check` prints their combined
count. The census merges overlapping copy evidence and intersects it with
the unclassed partition. The result describes part of the unclassed total.

## Zero fill, generated fill, image lists, compressed streams and ranges equal to other ranges

These classes come last in `CLASSES` and take only bytes that no other
class owns. Zero fill, generated fill, image command lists and compressed
streams are evaluated before the equal-range (copy) classes, so the source range of a copy record can be one of
them.

**`zero_fill`.** A leftover map entry whose bytes are all zero. The rule is
the check: the census reads every byte of the entry. In this tree the class
holds 83,443 Town bytes in 3,078 of the 3,083 leftover entries. Runs of one value inside other data
are not counted as fill.

**`generated_fill`.** Bytes that a linear congruential generator produces
byte for byte. The generator's state update is `state * 22695477 + 1`
modulo 2^32, and its output byte is bits 16 to 23 of the new state. Those
bits depend only on the low 24 bits of the state, so the census works
modulo 2^24.

`config/physical_census/generated_fill.json` lists 177 streams. Each stream
names a container and the extents (runs) where the stream's bytes appear.
It stores no state and no byte of the disc. For each stream the census:

1. recovers the generator state from the first sixteen bytes of the first
   run, and refuses the stream unless exactly one state fits;
2. advances that state to every other run, regenerates the run's bytes and
   compares each one with the disc.

Runs are at least sixteen bytes long, and runs and streams may not overlap.
Sixteen bytes fix the state: an arbitrary 16-byte window fits one of the
2^16 candidate states with odds of about 2^-104.

The class holds 15,808,505 bytes:

| container | streams | runs | bytes |
| --- | ---: | ---: | ---: |
| Dungeon | 173 | 204 | 9,337,323 |
| OVMOVIE | 1 | 7 | 2,873,221 |
| MAIN | 1 | 3 | 2,068,461 |
| Town | 2 | 5 | 1,529,500 |

Within one stream the gaps between runs hold other classes. The stream runs
on beneath them. This is consistent with fill written first and other data
written over it.

The Town stream and the first Dungeon stream have the same state at file
offset 0. How the other streams were seeded is not known. The class shows
that a linear congruential generator reproduces these bytes byte for byte.
It does not show what wrote the generator's output, or that any code reads
it.

`--write-fill` derives the manifest:

1. It probes the unclassed bytes every 256 bytes and tries the known
   streams at each probe.
2. Failing those, it recovers a new state by search.
3. It keeps the maximal runs of at least sixteen matching bytes.

A run shorter than about 272 bytes that no known stream reaches can escape
the probe.

**`image_command_list`.** At 213 sector starts of the program files a list
of 16-byte image commands, ended by a zero command, is kept (`image_lists`):
191 lists name at least one encoded image that decodes as a complete stream
filling the size the command gives (the same lists name the listed streams
below), and 22 lists have no encoded image and name only raw images
(command 5) and palette rows (commands 2, 6, 7 and 8), every one within the
bounds below, at least one of them a raw image. A list with an encoded image
that does not decode is not kept. The class holds the command bytes, from
the sector start to the end of the zero command's first word: 8,332 bytes
that no earlier class owns (Town 5,620, Dungeon 2,712). The census parses the
lists again on every run; nothing is stored. It checks the shape the image
loader reads (`run_image_load_commands`) and the images it names, not that
code reads that sector.

**`image_list_source`.** The raw images and palette rows that a kept list
names (`image_list_source`), with the extent its command gives: a raw image
is width times height halfwords and its rectangle lies inside video memory;
palette rows are 32 bytes per row at an even source, with a valid palette
slot. Command 6 uses that same geometry with caching disabled. Its source
counts when the flags enable the upload in `upload_vram_row_and_cache`. The
source lies after the list and the extent lies inside the file. The class
takes 382,010 bytes that no earlier class owns
(Dungeon 301,562, Town 80,448); it comes after the compressed streams, so an
encoded image or a stream inside an extent keeps its own class. The extent
is checked, the content is not interpreted, and no reader of these sectors
is traced.

Of the 22 lists without an encoded image, 18 lie at Dungeon +0x4E000 to
+0x9A800, one every nine sectors: each names one raw image of 16,384 bytes
right after the list and 16 palette rows (512 bytes) right after the image;
the remaining 1,500 bytes before the next list are named by no command and
keep their classes. Two controls have the same shape: MAIN +0x226800, the
list of the traced dispatch read (`dispatch_file_list_read`), names one raw
image and palette rows; and the list at Dungeon +0xF800 names two raw images
of 16,384 bytes whose extents start exactly where the two older menu streams
start (the first stream's input is the whole extent). The other two lie in
the Dungeon startup read.

**`image_list_relocation_offsets`.** A Dungeon command 9 names the start
and count of an eight-byte record table. The census checks tables that end
at the first of two decoded image stream starts. Each record's second word
is a relative offset. It either points into the payload on a 12-byte
boundary relative to the table or points back to the first record of its
group. Three groups must end at the stream boundary, and the earliest
payload target must coincide with the end of the command list.

Nine tables satisfy these checks, for 529 offset fields and 2,116 bytes.
The resident image interpreter updates the first offset in its command 9
loop. The check establishes the structure of the on-disc offsets. The
other record fields, referenced payload bodies and CD read extents have
separate evidence requirements.

**`compressed_stream`.** `config/physical_census/compressed_streams.json`
lists 262 streams in the game's compression format. They hold 1,602,325
bytes, of which the class takes 1,500,949 that no earlier class owns: Town
1,351,310, Dungeon 149,271 and MAIN 368.

Each record gives the extent, the decoded size and the SHA-256 of the
decoded output. The census decodes the extent with the tree's decoder
(`tools/decoded/lz.py`). It refuses a stream that is shorter than sixteen
bytes, does not expand, stops before or after the end of its extent, or
yields a different size or digest. Streams may not overlap one another.

`--write-streams` derives the manifest from the bytes left unclassed after
generated fill and the image lists (run it after `--write-fill` and before
`--write-copies`):

1. It tries every byte offset of each file as a stream start with an empty
   history. The format has no header, so the decoder's grammar is the only
   test: every reference must stay inside the output so far and the stream
   must reach its terminator. The parse is memoised at token boundaries,
   so the scan is linear.
2. Starts that end at the same place share one stream's tail; it keeps the
   earliest start for each end, with at least 64 output bytes.
3. Image command lists name further starts (`listed_streams`): at each
   sector start, a list of 16-byte commands ended by a zero command, as
   `run_image_load_commands` reads it. A command 1 source (an encoded
   image) is a candidate when the decoder, given the image's size in bytes
   (width times height times two, or width times height), consumes a
   complete stream that fills it.
4. It keeps a candidate whose input touches unclassed bytes and is at least
   sixteen bytes long. A scanned stream (`scanned_stream_ok`) must also have
   references in at least 5% of its tokens and expand at least 1.2 times,
   or expand and be at least 1,024 bytes long, and its input must be at
   least 128 bytes (`SCANNED_STREAM_MIN_SIZE`). A listed stream has no such
   floor. Where two candidates overlap, a listed stream is kept before a
   scanned one, then the longer input.

The 128-byte floor rests on a negative control that `--check` runs again on
every check (`strict_parse_control`): the same scan, with the same
acceptance but no floor, over the bytes with C of each file. Parses there
are not streams. In this tree it accepts 860 parses inside bytes with C; the
longest is 117 input bytes. `--check` prints both numbers as `NOTE
stream_floor` and refuses a floor that does not exceed the longest parse. It
also refuses a manifest stream under 128 bytes that no image command list
names. The floor removed 68 scanned streams under 128 bytes (2,639 bytes);
the census then took 2,582 fewer bytes as compressed streams, and with the
copies derived again the unclassed total rose by 1,215 bytes. When the
lists without an encoded image joined the list class, one scanned stream
(16,415 bytes at Dungeon +0xF805) went: it began 31 bytes inside the list
at +0xF800 and ended where the first older menu stream ends, so it touched
no unclassed byte any more.

The 1,024-byte floor for streams that expand less than 1.2 times is part of
the acceptance the control applies, so the control does not measure parses
below it; what it re-derives is that no parse it accepts inside bytes with
C reaches either floor. 65 streams (597,706 bytes) expand less than 1.2 times: 61
are named by a list (6,911 bytes and longer) and four scanned ones (7,155 to
13,789 bytes, decoding to 8,192, 8,194 or 16,384 bytes) rest on that floor.

The earliest start of an end can take in bytes before the real start (a
zero byte parses as a flag of eight literals). A list names the real start:
32 streams of the earlier manifest ended where a listed stream ends but began
1 to 2,110 bytes before it (27 of them 41 bytes or fewer), and one overlapped
a listed stream; the listed streams replace them. 213 of the 262 streams
are named by a list. A scanned stream that no list names can still hold
such head bytes.

25 short parses, 18 to 108 bytes long, lay inside image command lists and
went when the list class took those bytes.

The first manifest came from an earlier whole-disc survey with the 1.2
rule. The class checks that the bytes are a complete stream. It does not
show that code reads the stream: a list at a sector start is the shape the
image loader reads, not a traced read of that sector.

**Ranges equal to other ranges (copy records).** `config/physical_census/copies.json`
lists 1,778 copy records. Each record names a target extent, a source offset
and the source's SHA-256. What the census checks is equality of the two
ranges; "source" and "target" name the two sides of a record, and a record
makes no claim about which of the two was written first. For each record the
census checks:

- both extents lie inside their containers;
- the copy is at least 16 bytes long;
- a source in the target's own container comes before the target;
- a source that does not come before the target, by sorted container name
  and then offset, lies in a checked class (C, or a class whose content or
  extent is checked), never in unclassed bytes;
- the source does not overlap the target;
- the source is not itself a copy target;
- every target byte equals the corresponding source byte, and the source
  digest matches.

Because sources cannot be targets, every chain of copy records ends at a range
that is not a copy. The census then reads the source's owner and assigns
the class:

| class | source | what it says | bytes |
| --- | --- | --- | ---: |
| `copy_of_checked_content` | C or a class whose content is checked | the bytes are equal to a checked range elsewhere on the disc (content checked) | 4,851 |
| `copy_of_checked_extent` | a read transfer or another class whose extent is checked | the bytes are equal to a checked range elsewhere on the disc (its transfer or bounds checked); their content stays uninterpreted | 318,519 |
| `repeated_block_copy` | unclassed bytes | the bytes are equal to an unclassed range earlier in the census order | 85,410 |

The class names keep the word "copy" from the first manifest; the check
behind them is equality, and the source of the first two classes may lie
before or after the target on the disc.

The census refuses a source that spans owners of different kinds or has a
declared owner. A repeated block explains none of its first instance's
content. First instances stay unclassed, and `--check` prints their size
(24,884 bytes) under `NOTE first_instances`. "First" refers only to the
fixed order used here. It makes no claim about which copy was written first.

By target and source container, the records cover Town equal to Town
136,894, Dungeon equal to Town 132,414, Dungeon equal to Dungeon
106,872, Town equal to MAIN 12,380, Dungeon equal to MAIN 10,510, Town
equal to Dungeon 9,434, MAIN equal to MAIN 276 bytes.
Of the Dungeon bytes equal to Town, 13,598 lie in Dungeon
+0x4E000..+0x9C000, with 13,510 equal to Town at the same offsets, as the
stale Town copy before that block does. In that block the 18 lists and their
raw images and palette rows hold 286,858 bytes; 706 bytes stay unclassed. A class that later claims a target byte
takes priority over the copy record.

`--write-copies` derives the manifest from the classes as they stand before
copies. Run it after `--write-fill` and after any change to the stream list.

1. It indexes 32-byte windows of all five files at a 32-byte stride, leaving
   out windows with fewer than 12 distinct values, because fill matches
   anywhere.
2. It first probes every unclassed offset for sources in a later container,
   extends each hit in both directions, keeps the longest and of it only the
   pieces whose source is checked.
3. It then probes the unclassed offsets those pieces leave and keeps the
   longest hit whose source comes earlier.
4. It maps each source that lies inside a target of either step to that
   target's own source.
5. It splits each source by owner and drops pieces under 16 bytes and
   pieces with a declared source.
6. In Town, it groups the remaining whole gaps of 16 to 31 bytes that
   lie between two verified zero-padding ranges and avoid every
   existing copy source and target. The earliest equal gap is the
   source for each later gap. The normal copy check verifies equality
   and the source digest. This covers 440 gaps (8,894 bytes). The
   39 first instances (802 bytes) remain unclassed.

Regenerate the manifests after a change to ownership, in this order:
`--write-fill`, `--write-streams`, `--write-copies`, the summary table,
then `--write-readme`.

## Sequential name record IDs

The `name_record_id` class covers four-byte Town fields immediately before
hash-verified ASCII or Shift-JIS text slices. The slice must fit in the
32-byte name slot. A run must have at least six records spaced 36 bytes
apart, with each unsigned little-endian ID exactly one greater than the
previous one. An absent anchor, an already-owned field or a failed
increment ends the run. The census reads the first ID from the disc and
keeps every ID field in a qualifying run. It assigns no other bytes of
the record and makes no claim about a reader.

The scan finds 3,908 candidate fields with 3,447 adjacent pairs at stride
36. Of those pairs, 3,402 increment by one. The six-record floor is above
the longest run found in the controls. With the text anchors fixed,
`--check` shuffles the IDs within each 4 KiB window and stride phase, using a
fixed seed. The longest shuffled run is four fields, with 0 of 512 trials
reaching six fields (observed false-hit rate 0%). Pooling stride phases
within each window reached five fields, and shuffling across the whole
file reached three. In this partition, 41 runs account for 3,353 ID
fields, or 13,412 checked bytes.

## Town devkit scene fields

`load_scene_data_block` selects a scene list through a pointer table or
selects the override list directly. The census locates the reader using its
ledger placement and name binding, checks its code witness, and uses the same
file-to-link relation for the table and override symbols.
`redraw_devkit_list_and_rekey_rows` reads a list directly from a different
linked module, with its own file-to-link relation.

The populated table slots resolve to lists ending before the table. Each
list has 20-byte records beginning one byte after the list pointer, with a
terminator tag in the last record. The census checks that the lists fit
end to end up to the table. The `devkit_scene_fields` class covers the
populated pointers, the tags checked by the reader, and the four-byte
row indices that the reader uses for its runtime lookup. The census
applies this class after the copy checks to preserve complete copy
witnesses. The lookup's values and the other row fields remain outside
this check.

## Compressed menu streams

The live cache's `compressed_code_stream` class uses the consumed input
ranges in the decoded image manifest and coverage ledger. The census
checks the upload bounds, compressed and decoded hashes, and classified
decoded imports. The decoded build links the C and recompresses the image
for byte comparison. Its executable import totals are in decoded bytes.

The `older_menu_stream` class covers two older compressed inputs with
29,380 consumed bytes and 61,624 decoded bytes. The census checks both
hashes for each stream and verifies the exact input consumption and output
size. The two stream classes take precedence over generic asset
slices and sector reads. One former 20-byte hole and 740 bytes of a
verified data slice belong to the older stream's consumed input. The
checks leave the older build's load and execution history open.

## Reads derived from disc tables

The table checks use addresses and selection rules recorded in
`tools/scene_read_spans.py`. The census reads the table contents from the disc
executable or the indicated container. It refuses altered coordinates, containers and
selections, and missing entries within a submitted class. The committed
summary detects removal of an entire counted class. A change to a table
address, selection rule or bound in the tool can change the derived claims.

- **Scene groups and movie overlay.** The executable supplies the group count
  table and the descriptor pointers for groups one through three. The scene
  loop's sector rule combines the initial count with the descriptor's tail.
  The first resident movie descriptor supplies the OVMOVIE extent. The check
  verifies transfer coordinates. It leaves these payloads uninterpreted.
- **MAIN transition resources.** The transition creator queues a texture
  read. Its callback processes the image commands and requests the data
  read into the same buffer. The census checks the executable readers,
  descriptors and disc extents. A controller replay observes both
  completion callbacks. Earlier physical classes retain their bytes.
- **Sound banks, sets and streams.** Tables at fixed executable addresses
  supply the paired effect-bank reads, the sound-mode reads and the stream
  descriptors. The bank and set checks also validate the expected destination
  mode, and the bank check bounds the channel slot. The checks read the
  descriptors and leave the transfer payloads uninterpreted.
- **Indexed sprite bundles.** Three executable table entries pair disc
  descriptors with upload destinations. The check refuses a destination or
  container mismatch and parses the upload row bounds in each payload.
- **Town texture commands and character catalog.** The executable supplies
  the texture command descriptors. The Town container supplies the character
  catalog, which selects executable descriptors and can alias a descriptor
  across IDs. The check verifies the expected Town container and destination
  for each read. It leaves the payloads uninterpreted.
- **Town setup, movie queue and default scene.** Six descriptors at fixed
  addresses in the executable and Town engine supply the setup and queue
  reads. A separate resident descriptor supplies the default scene transfer.
  The check verifies the expected containers and destinations and leaves the
  payloads uninterpreted.
- **Town building resources and tiles.** The Town transition loads building
  resources via `load_resource_data` and `file_load_com`, then issues the
  building tile read via `load_and_apply_town_building_tiles`. The census
  checks both issuing paths and their descriptors, including the two fixed
  destinations. A controller trace confirms both completed reads. The sector
  envelopes respect earlier owners, including the reviewed data hole inside
  the building resource transfer.
- **Dispatch file list.** Two entries of the dispatch record table share
  one record. Its file list names three MAIN reads, and
  `load_dispatch_entry_files` passes each one to `file_load_com`. That
  routine reads the sectors to the GPU scratch buffer and runs the image
  command list at their start (`run_image_load_commands`). The census
  checks the reader routines against their disc windows, follows both
  entries to the one record and its zero-terminated list, and requires each
  read to go to scratch and lie in one container. It parses each command
  list: every command must be an image upload, a raw image upload or a
  palette row upload, and each source must lie inside the transfer (an
  encoded image must also decode to its rectangle's size). The largest read
  is one raw image upload with its palette rows; the payload is uploaded to
  video memory, not executed. Every captured session read these files. The
  first read also belongs to the Town setup class, which keeps its bytes.
  Inside the largest read, map entries still label pieces of that image as
  text slices and zero padding; those labels predate this class and are
  not corrected here.
- **Town map file list.** A Town transition builds the selected map variant's
  file list. A controller trace confirms the scene dispatcher consumed the
  three base entries, an alternate file and the optional map entry. The
  door replays for rooms 11–23, 27, 32, 33 and 36 confirm the primary entry
  and the rooms' table-selected files. Endgame replays confirm rooms 7, 8, 9, 10 and 43.
  Interior door replays confirm the file lists for rooms 6 and 42. Both
  file slots in room 6 are used. Room 22 also reads the optional file seen
  in the earlier list. The census checks the setup callback, dispatch
  list, variant records, file pairs, distinct descriptors and the
  resident file loader. These reads use scratch. Earlier owners retain priority.
- **Town home cache.** The primary home transition loads the scene module.
  Its room 3 preload records supply the cache key and the byte count
  installed in the read descriptor. The census follows the map record,
  verifies the module and reader chain, and checks both the payload length
  and its sector rounding. The completed controller trace and RAM capture
  match the installed descriptor and the exact disc payload.
- **Town staged cache.** Completed door, opening home and Square preload captures
  show the placed initializer writing the byte count before the cache
  lookup passes the descriptor to the resident CD reader. The census
  checks the selected scene, source key, descriptor, size calculation
  and payload digest. The ledger covers each completed sector envelope.
  Earlier owners retain priority within those envelopes.
- **Town runtime resources.** The 37 resident descriptors supply Town
  sector reads to scratch. The runtime directory passes resource keys to
  `file_load_com`. The check locates each read, then bounds its command list
  and decodes one or two pixel blocks of the size used by
  `activate_resource_and_upload`. The sector envelope gives priority to more
  specific classes. Twelve former holes, 220 bytes in total, belong wholly
  to these command headers and compressed inputs and are counted in the
  read class. The check covers the catalog. Individual runtime selections
  require caller evidence.
- **Town catalog module and detail textures.** The resident scene task loads
  a 49-sector Town module and creates its catalog node. The installed updater
  dispatches grid input, detail input and both texture loaders by phase. On a
  cache miss the loader takes an entry's sector from the module's 50-entry
  table and builds an eight-sector request. The census checks those transfers,
  including the leading 256-color palette and the compressed image that expands
  to 64 by 128 VRAM words. Transfer envelopes overlap where the texture record
  starts are fewer than eight sectors apart. The physical partition counts each
  byte once. Four former untyped holes belong wholly to the palette or consumed
  compressed inputs. Entry availability and cache state determine which reads
  issue in a given playthrough.
- **Town door scenes.** The default Town scene descriptor loads the
  Square object sets. The census checks their initializer, the direct door
  spawn entries, the Town callback slot and the resident map-change and CD
  readers. It follows each selected door's map descriptor to its Town sector
  extent and checks the complete read against the extracted disc. The selected
  doors belong to active building rectangles in three Square states. Controller
  traces confirm scene reads for rooms 1 and 21 and both later returns to
  Square. The midgame state adds doors for rooms 11, 12, 16, 18 and 24. The
  endgame state adds doors for rooms 7, 8, 9, 10 and 43. Five room 11 entrances
  share one map and an inverted progression flag.
  Room 3 shares room 1's sector extent. Other door groups depend on town
  progression. The room 43 and room 9 scenes each have a verified interior
  door. Their destinations are rooms 6 and 42. Room 31 has no verified
  issuer. Earlier byte classes retain priority inside the sector envelopes.
- **Town transition scenes and minigames.** The resident Town transition
  dispatcher supplies the opening map and selects the alternate home map
  on one Dungeon exit path. The alternate maps for all three home ranks
  share a disc descriptor. The census follows these records through the map
  loader. It also checks the eight scene service slots and three direct CD
  loads for the shared minigame, race and casino modules. These modules load
  into the minigame workspace.
- **Town script-selected scenes and script cache.** The census verifies the
  Town map-change service entries that select the room 53 and 54 scene modules.
  The opening scene and both selected modules install script cache records.
  The census checks the service binding, the installed record's length and
  sector rounding, and the exact script input before sector padding. The
  room 53 controller trace confirms its scene read and the following cache
  read. Retained RAM captures verify the installed scripts for the opening
  scene and room 54.
- **Dungeon floor images, layouts and module reloads.** Two descriptors in
  the Dungeon container supply the module reloads and their destinations.
  The first module's track and variant tables, together with their layout
  descriptors, select the image and fixed layout reads. These checks read
  the descriptors and tables and leave the transfer payloads uninterpreted.
- **Dungeon callback modules.** Both loaded floor modules supply track
  records whose nonzero callback selectors pass through
  `run_indexed_callback_list` to `load_indexed_item_module`. The census
  checks both floor dispatch bodies and the indexed reader chain against
  the disc, follows the selectors to the packed read descriptors and
  verifies each selected sector extent. Compiled code, compiled data and
  reviewed untyped holes keep their ownership within those transfers.
- **Dungeon startup resources.** Both floor modules call the resident
  command loader from the same guarded reset routine. The census checks both
  routine placements and the resident readers, then locates the six reads
  from their scratch descriptors. Two lists upload the live menu rectangles.
  Each raw upload takes its last twenty bytes from scratch after the disc
  transfer, beyond the end of the compressed stream. The census counts the
  transferred bytes and gives the consumed inputs to the compressed stream
  class. The four other lists decode bounded images and read palette rows.
  Palette commands can share sources. The check bounds these reads to the
  transferred bytes and does not track subsequent writes to VRAM. Two
  former untyped holes belong entirely to consumed compressed inputs.
- **Dungeon floor graphics packages.** Both loaded floor builders pass the
  track record's graphics index or a generated index from 3 through 26 to
  `create_circular_segment_object`. On an index change, the creator passes
  it through the resident package table to `file_load_com`. The census
  checks both builders, the creator and the resident readers, then
  verifies the selected sector extents. Each package has two compressed
  images and a palette. Each image expands to 8,192 bytes. Its raw upload
  requests 16,384 bytes, so the rest of the upload depends on scratch state.
  The census verifies the inputs read from disc. Two former untyped holes
  lie inside the consumed streams. A third hole remains recorded in the
  transferred sector suffix after its package's inputs.
- **Dungeon floor chunks and Town map chunks.** The floor layout and module
  tables select the Dungeon chunks. Town variant and packed-resource tables
  select the Town chunks. The checks derive the first and continuation
  transfers from the descriptors and fixed stride. They decode each chunk
  within the read and destination limits and refuse malformed or empty
  output.

## Reads derived from formulas

**Paired sprite reads.** The Dungeon sector formula and the special
three-slot metadata transfer are specified in `tools/sprite_read_spans.py`.
Town uses two disc catalog entries and the Town sector formula in the same
tool. The check pins the whole reader routines by hash. The short Town
reservation routine uses a sixteen-byte window covering its twelve bytes
and four adjacent bytes. The hashes authenticate the reader bytes. Formula
constants are constants in the tool, not read from the hashed routines; a
changed constant with regenerated records passes. The check refuses
mismatched reader hashes and mismatched transfer coordinates, and parses
the two metadata pointer arrays and the presence of tile and palette
payloads. The Dungeon manifest can omit an individual valid pair.

**Dungeon monster banks.** Normal extents come from the loader formula and
fixed bank extents from two fixed-size loader branches. Older receipts pin
the loader and the disc windows by hash and check the first pointer against
the destination window. The placement receipts also compare loader and
resident helper bytes with the disc. Review of the older receipts is pending.
Other formula-allowed pairs can pass the older check if their first pointer
is in bounds. The registered receipts require the production view and its
entry row. When an overlay-local gate builds the entry outside the placement
list, the check binds the disc pointer to its registered C body and requires
the entry word's ledger row to name that body as its owner under the same gate. The fixed
reads require a registered C row matching the disc
pointer, physical offset and runtime address. The checker refuses a wrong
entry binding or transfer coordinate. It parses the entry pointer and leaves
the rest of the bank uninterpreted.

**Dungeon spell module.** The loader's primary selector derives
twelve-sector transfers. Three primary selectors and the direct alternate
palette transition route have registered entry records that name the C
callback. For ten more primary transfers, the census follows the Dungeon
category action table to `use_magic_ball` and derives the selector from the
item's ID and resident catalog flags. Each of those banks starts with a
pointer to the registered C callback inside its load window. Where an
evidenced entry-word record names a magic-ball callback, the census checks
the explicit four-byte record and its shared overlay gate. This includes the
directional actor effect taught by a ball and its directional travel variant
selected by direct item use. The census
checks the dispatcher, magic-ball handler, spell loader, resolver, creating
caller and resident descriptor packer against disc spans.

Fifteen additional primary transfers follow the familiar's learned ability
path. A charged ball below the training ID limit teaches the variant selected
by the familiar's element when a free slot is available and the group is new
to that familiar. The check verifies the item actions for raising charges and
choosing the element, Kewne's seed acceptance, the familiar-slot loader and
its Kewne payload, and the menu streams that let a player select an ordinary
ability action. The resulting primary selector must lead to a bank that starts
with a pointer to the registered C callback.

Five additional transfers follow coordinated familiar casting with an
equipped sword. The ordinary player attack opens the coordinated action,
and the familiar passes its selected ability in alternate mode. The anchor
used by the resolver is the same player record that receives the sword.
The census checks the menu dispatch, attack and equipment routines, then
applies the resolver's nonzero weapon-kind branch to the selected table
values. Each transfer requires an exact registered callback.

The census credits the transferred bytes where no earlier physical class
applies. Actual use of these selections and the layout of the remaining
bank contents need separate evidence.

**Dungeon floor spawn tables.** The census checks the hashes of
`setup_dungeon_floor_encounters` and `load_floor_spawn_tables` in both
modules selected by the disc reload descriptors. It also checks the resident
`pack_tagged_resource_descriptor` used by the loader. The reproduced rule
selects one sector per ordinary floor from 1 through 39. The check compares
each recorded sector with the extracted container and counts it as checked
transfer coverage. The loader copies two 32-byte tables and one track-variant
byte. The check covers the transfer and leaves the payload uninterpreted.
Changes to the reproduced formula require a review of the pinned routines.

## Linked diagnostic and foreign code

**Linked diagnostic code.** The ledger records a range in a hashed
devkit-linked image. The checker follows a direct call from a registered row,
a callback table addressed by registered rows, or a linked wrapper. It
verifies the recorded entry and a return at the recorded end and refuses a
mismatched entry, image hash, duplicate coverage or overlap with compiled
allocations. More than one end can satisfy the return check. Seventeen of
the eighteen extents this class first recorded (2,100 bytes) are now C
rows or placements whose compiled bytes fix their ends. The eighteenth, 68
bytes at MAIN +0x27185C, lies inside the 416-byte Sony library member that
`docs/evidence/r121_remnants.sdk.json` matches at MAIN +0x271848: it is the
member's text from +0x14 to its export at +0x58, the address the member's
first two relocations name. It is now an `sdk_asm` record like the
member's other parts, and the class holds no extent. The member's other
unowned parts are `sdk_asm` records too: +0x00..+0x14 (its entry stub, which
an earlier tree held as a 16-byte C row, and the word after it) and
+0xE0..+0x110; the whole member is library text.

**Foreign program fragments.** The ledger gives the source extent in MAIN for
each Town fragment. The integrity gate compares the two ranges and refuses a
changed byte or an extent that disagrees with the recorded word count. The
640-byte fragment has the same file offset in Town and MAIN. This comparison
checks the recorded extent. No payload fields are parsed and the check places
no requirement on adjacent bytes.

## Residue, copy and linked classes

Each entry gives the extent source, what the census or the ledger integrity
gate compares, and the limit of that comparison. The census applies the
`CLASSES` order, so a byte already counted by an earlier class is not counted
again. The residue classes come from the active, latest, non-overlapping
records of `ledger/coverage_regions.jsonl`. For each such record that carries
`retail_sha256`, the census hashes the disc window (`hash_size` when present,
else `size`) and refuses a difference. The gate checks below add to that and
run only where the disc is present.

- **`stale_town_copy`.** Extent: ten DUNGEON records that cite
  `docs/evidence/retail_byte_ownership.json`. Checked: each record must carry
  `compare_container`, `compare_foff` and `words`, the word count must equal
  the size divided by four, and the range must equal the named TOWN range word
  for word. Limit: equality shows the bytes are a copy, and the tool does not
  test whether any code reaches them.
- **`prior_town_image`.** Extent: records that match
  `link/leftovers/stale_images/intervals.json` (container, offset, size and
  digest). The ledger currently holds no active record, so the class counts 0
  bytes. Checked, once a record exists: the match with that index and the disc
  digest. Limit: the index is a list of ranges, and the check does not parse
  their content.
- **`formatter_remnant`.** Extent: four DUNGEON records in
  `docs/evidence/retail_byte_ownership.json`. Checked: a valid
  `retail_sha256` against the disc, and, where a record carries compare fields,
  equality with the named range word for word. Limit: the target range is the
  tool's only comparison, and no call target or data reference is parsed.
- **`formatter_build_string`.** Extent: three DUNGEON records in the same
  evidence file. Checked: a valid `retail_sha256` against the disc. Limit: the
  digest fixes the bytes and the tool reads no text from them.
- **`older_dungeon_head_bank`.** Extent: nine banks recorded in
  `docs/evidence/older_dungeon_head_banks.json`, with one ledger record per
  bank (scope `bank`). Checked by
  `older_head_bank_problems` in `tools/lint/ledger_integrity.py`: each record
  spans its complete bank; each bank's entry word,
  both call targets, the resident function's body hash, the hash of the call
  sequence and each record's hash equal the disc. Limit: that no loader reaches
  these banks rests on the evidence file's stated absence of references in the
  surveyed resident code, which the tool does not test.
- **`bank_pointer_table`.** Extent: four DUNGEON records, each between a bank
  header and its first routine in `config/link/dungeon/bank_<offset>.json`.
  Checked by `bank_pointer_table_problems`: the table starts at the end of the
  header and ends at the routine, its size is a multiple of four, its hash
  equals the disc, the null slot count matches, and every other word is a
  4-aligned address inside the bank's load window. Limit: a word inside the
  window is not checked against a particular target.
- **`proven_c_copy`.** Extent: records of `ledger/instances.jsonl` whose
  result is `proven`, in the overlay containers, unless an `instance_excluded`
  region names the same range. Checked by the census: only the extent and the
  exclusion. The byte-exact compile is recorded in each instance's source hash
  and receipt and is not repeated here. The headline counts the class as
  declared, not checked.
- **`sdk_asm`.** Extent: in SLUS, linker map inputs under `build/asm/psyq/`;
  in the overlays, active `sdk_asm` records of
  `ledger/coverage_regions.jsonl` (21 records in MAIN, OVMOVIE and TOWN, citing
  `docs/evidence/r121_remnants.sdk.json`). Checked: for SLUS, the whole image
  equals the disc executable and the map bounds match its load header. For the
  overlay records the census reads the extent only and does not compare the
  disc against the digest they carry. The headline counts the class as
  declared, not checked.
- **`hand_asm`.** Extent: SLUS linker map inputs under `build/asm/` other
  than `build/asm/psyq/`. Checked: the same image equality and load-bound
  check as for `sdk_asm`. Limit: the class is assigned by input path, and the
  headline counts it as declared, not checked.
- **`linked_asset`.** Extent: SLUS linker map inputs under `build/assets/` or
  `build/module_assets/`. Checked: the same image equality and load-bound
  check, and the census refuses map inputs that overlap or fall outside the
  executable. Limit: the class is assigned by input path, the asset content is
  not interpreted, and equality with the disc does not show the source of the
  asset. The headline counts the class as checked.
