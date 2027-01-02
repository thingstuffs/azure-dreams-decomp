# Physical byte coverage

The full `make check` compares the [summary table](physical_coverage.tsv)
against the census. The census tool's `--check` also verifies the record
and payload section below and the README census row.
To regenerate them, pass the linked executable and its GNU linker map from the same build.

```sh
python3 tools/physical_census.py --write-docs \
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
slot. Width bit 0 disables the upload in `upload_vram_row_and_cache`.
When set, commands 2 and 6 contribute no source bytes. Command 7 still
modifies every color except the first, and command 8 modifies every color
except the first in each row. Only the modified colors count in that case.
The source follows the list and the extent lies inside the file. The class
takes 382,010 bytes that no earlier class owns
(Dungeon 301,562, Town 80,448); it comes after the compressed streams, so an
encoded image or a stream inside an extent keeps its own class. The extent
is checked and the content is not interpreted. The compiled reader of nine
Dungeon lists is traced under `image_list_sprite_frames`. The other sectors
have no traced reader.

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
content. Later checks can classify a source independently. The census prints
the remaining size under `NOTE first_instances`. "First" refers only to the
fixed order used here. It makes no claim about which copy was written first.

By target and source container, the records cover Town equal to Town
136,894, Dungeon equal to Town 132,414, Dungeon equal to Dungeon
106,872, Town equal to MAIN 12,380, Dungeon equal to MAIN 10,510, Town
equal to Dungeon 9,434, MAIN equal to MAIN 276 bytes.
Of the Dungeon bytes equal to Town, 13,598 lie in Dungeon
+0x4E000..+0x9C000, with 13,510 equal to Town at the same offsets, as the
stale Town copy before that block does. In that block the 18 lists and their
raw images and palette rows hold 286,858 bytes. At the copy step, 706
bytes still lack an owner. The subsequent checks use only the gaps left
by these records.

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
   39 first instances (802 bytes) have no owner at this step.

Regenerate the manifests after a change to ownership, in this order:
`--write-fill`, `--write-streams`, `--write-copies`, then `--write-docs`.

<!-- physical-census:begin -->
## Record and payload checks

The census preserves earlier ownership, including complete copy records. Checked counts
include only bytes assigned to a class. Structural only means the layout passes a test
but lacks independent support for ownership. These observations are disjoint subsets of
unclassed bytes. The per-container `structural_only` counts in `--json` describe the
same subsets. A verified read establishes its bounds and matches the bytes from the
disc. It does not establish that a particular selection occurs during play.

Of the 186,855 unclassed bytes, 183,880 have structural evidence only.

**Checked reads with opaque contents.** The reads below account for **94,571 bytes**
within the checked total, after subtracting all earlier owners. The reader bounds the
transfer. Only the container hash and the byte comparison with the ISO guarantee
detection of a single-byte change anywhere in an opaque read. Format and layout checks
can reject some changes while accepting others. The `opaque_reads` counts in `--json`
cover these records. Other transfer classes can also contain opaque data.

For aligned card strings the read ends at the first terminator, inclusive. A partially
constrained string counts as opaque in full. Alignment after the terminator provides
structural evidence only.

**Dungeon** includes `status_portrait_payload` (31,452), `familiar_spell_module_read`
(23,786), `game_state_image` (4,555), `monster_factory_slot_read` (790),
`image_list_sprite_frames` (10,530).

**Main** includes `card_header_template` (2), `card_file_parameters` (45),
`card_dialog_layout` (120), `card_slot_labels` (122).

**Town** includes `palette_upload_list` (9,823), `object_set_cache_payload` (5,671),
`town_hut_scene_read` (4,353), `home_side_room_read` (286), `room_script_map_change`
(1,829), `exit_home_cache_read` (279), `relative_script_sector` (928).

**Paired copies.** The paired home, script and scene checks locate corresponding regions
in separate images. A match alone leaves both unclassed. Only the later site can gain
copy credit, within identical 32-byte windows containing at least 12 distinct values.
Every source byte must already have C or checked ownership before copies, or a direct
optional script read. Rebased addresses, changed markers and inserted fields can
establish correspondence without proving the original bytes. No pair supplies evidence
for another pair.

**`image_list_sprite_frames` (17,720 bytes checked including 10,530 opaque, 509
structural only).** The Dungeon lists with commands 1, 1, 6 and 9 supply two adjacent
image rectangles and a palette. The frame table and its parts must fit between the list
and the first stream or start immediately after the palette. Three groups of timed
frames must end in links to their own first records. Each kind-2 reference must land on
a chain start, as determined independently by the end flags in the 12-byte parts. The
check bounds every texture rectangle and palette index to the uploads. See
`src/engine/texture/offset_sprite_part_chains.c` and
`src/dungeon/effect/dispatch.c:1044-1075,1195-1200,1243-1245`. Within referenced chains
count the command and page, plus palette and rectangle bytes only where the other fields
leave a single value. The flip bit leaves the flag byte variable. Both signed
coordinates are free. Timed records allow several durations and group ends allow two
kinds, so omit the respective low bytes. Count back-links and only the bytes of a frame
offset that cannot change to select another valid chain while retaining a reference to
the first one. All other record bytes, including unreferenced chains, supply structural
evidence only. The command 9 loop itself changes only the first pointer. With frame
targets held fixed, `--check` shuffles whole parts 512 times per table and refuses any
surviving layout. Nine of the ten lists have a compiled reader. In all seven cache slots
of nine species the monster code passes one CD descriptor to
`src/engine/graphics/run_cd_image_commands.c:29-37`, first to load the list and then to
run it. The descriptor gives the sector and the number of sectors. The bytes of the
frame tables that the layout does not fix are opaque reads: the transfer bounds them and
their content is not checked. No descriptor names the tenth list, so its free bytes stay
unclassed.

**`displaced_sprite_bundle` (0 bytes checked, 62,247 structural only).** Dungeon species
48 fails the normal metadata pointer check. Its second index repeats alternate group
positions as frame numbers and byte offsets. At a unique group boundary the remaining
frame links, part count and reverse texture offsets agree on a single displacement. The
check follows the offset lists
(`src/engine/graphics/upload_entry_textures_wide.c:15-20`) and parses nibble packets
(`src/engine/resource/decode_or_copy_resource_pixels.c`) to each next offset. The same
displacement splits the four-block page across transfers. Each distinct rectangle has
color, none overlap and all pixels outside them are zero. `--check` rejects all 512 byte
shifts of the page. The word after the second index is omitted. The two descriptor
formulas in `src/engine/graphics/` (`build_sprite_metadata_read_descriptor.c:17-24` and
`build_sprite_image_read_descriptor.c:15-21`) give separate 26- and 17-sector reads.
Both are compared with the disc. The proposed split is structural evidence only. The
actual 26-sector metadata read contains pointers outside its bounds. The relocator
(`src/engine/texture/relocate_sprite_metadata_pointers.c:15-31`) applies no such
correction.

**`familiar_spell_module_read` (23,786 bytes checked).** For each usable ball below
subtype 16 the three elements select three abilities
(`src/dungeon/item/use_magic_ball.c:69-95`). Hikewne gets a separate initial ability
from the resident stat table (`src/engine/entity/init_monster_from_stats.c`). Its action
handler uses the first slot for both normal and coordinated casting
(`src/dungeon/monster/hikewne/update_hikewne_spell_cast.c:46-89,128-143`). The census
checks the normal and equipped alternate mappings, the 12-sector extent and the entry
word returned by `src/dungeon/spell/casting_and_effect_loading.c:17-34,200-248`. The
entry must point at compiled C. Where the first unit owns the entry and switch tables,
its registered body offset must agree and every case must point into compiled text in
the bank. This checks additional transfer extents. It leaves individual payload field
meanings open.

**`game_state_image` (5,055 bytes checked including 4,555 opaque, 19,957 structural
only).** Only the four Dungeon presets at LBA 0x399D + 12 times the index have a reader
for the whole body through +0x5C83 (`src/dungeon/level/setup.c:197-206`). Town images
have no such reader. Count fixed header words, active inventory pointers, the carry
index permutation and consecutive indices, the map rectangle and the ordered item keys
that continue across two headerless tables. Stop at the first null pointer or vacant
storage slot. Leave empty space, species matches, masked flag bytes, names, matching
inventory and snapshot prefixes, and the four-byte repetitions at the ends of 84-byte
snapshots as structural observations. The separately checked carry indices start at
+0x2234 and refer to a layout with 136-byte records. The title, nonempty icons, log
bounds and text index help identify the layout. Counted actions follow the coalescing
rule in `src/dungeon/action_log/append_packed_action_record.c:35-65`, but the rule
cannot recover their counts or tags. Leave these observations unclassed without separate
evidence. No checksum validity or Town disc read is inferred. `--check` rejects 512
snapshot shuffles per image. Both Town state checks pair consecutive images at 12-sector
stride, using the preceding image for an odd final member. The comparison requires 95%
agreement, at least as many nonzero matches as differences and 32 distinct shared
nonzero values. `--check` rejects rotations of the second body by 1 to 512 bytes.
Neighbor agreement alone is structural only.

**`palette_upload_list` (9,823 bytes checked).** Standalone Town palette lists use
16-byte command 6 entries ending in a zero command. Each entry uploads 16 blocks of 16
colors to a distinct aligned slot. The source offsets may be out of order and one strip
can supply multiple destinations. The distinct 512-byte strips must fill the area
immediately after the terminator without holes or overlap. Flag 2 skips caching and
leaves the upload enabled (`src/engine/graphics/run_image_load_commands.c:47-54,83-90`,
`src/engine/graphics/upload_vram_row_and_cache.c:17-31`).

**`reproduced_compressed_stream` (0 bytes checked, 15,277 structural only).** An earlier
parse can hide a second stream by taking a few bytes at its boundary. The census tries
Town sector starts and the aligned space between two checked streams when the first word
overlaps unclassified bytes. It requires the ordinary scan floor and token tests, an
exact terminator and byte-for-byte reproduction by the greedy encoder from
`tools/decoded/lz.py`. The manifest and its non-overlap rule are unchanged. These round
trips lack an independent digest of the decoded output. They locate possible streams
without establishing ownership. Alignment bytes are omitted.

**`relinked_scene_script` (0 bytes checked, 23,246 structural only).** The table passed
in `src/town/script/flgtst.c` bounds a set of Town draft scenes. For scripts beginning
with two absolute jumps (`src/engine/script/vm/script_jump.c:5-9`), the check seeks a
unique separate sector with the same target pair linked at zero. Every 32-bit address on
page 0x8070, including unaligned words, must point inside the image and equal the
corresponding offset after rebasing. At least eight different targets are required.
Through the last such word, at least 97% of bytes must agree after rebasing and a marker
substitution (0xF9 to 5 with the same index below 64). These matches locate
corresponding fields. The remaining edits and suffix are excluded. `--check` shifts each
counterpart by 1 to 512 bytes after the initial jumps and rejects any surviving pair.
This proves correspondence between builds. Execution remains open.

**`draft_symbol_table` (6,042 bytes checked, 482 structural only).** Two sector-aligned
Town symbol tables have 678 and 2,909 entries. A 32-byte identifier precedes its
little-endian value. Names must be unique ASCII identifiers with a null terminator and
only zero padding. Values fit in 16 bits or equal the all-ones word. At least the first
64 values must be consecutive. At least three quarters of all adjacent pairs must
increment by one. An empty name and an all-ones word end each table. `--check` shuffles
the values 512 times per table while keeping the names fixed. Count only zero padding,
the terminal record and values predicted by consecutive values on both sides. Identifier
spellings and other values have structural evidence only. The earlier ID check retains
its fields.

**`town_state_template` (4,800 bytes checked, 30,919 structural only).** The headerless
Town templates have an empty action log and scale 0x5000. The check requires adjacent
12-sector images, two terminated double-byte names, a bijection between the item
pointers and active inventory, no creature records, matching floor words 84 bytes apart
and the map rectangle. Every occupied building ID must be unique. Each of 34 pairs at
+0x33A4 must be an initial pair from the Town slot table
(`src/town/map/load_building_slot_states.c:15-19`), a reciprocal upgrade or a
dimension-compatible replacement on an eligible plot
(`src/town/map/building_animation_and_lots.c`, `CheckBuildBuildingLand`). The pending ID
can become the current one (`src/town/map/apply_building_pending_updates.c`). `--check`
shuffles the 34 pairs 512 times per image. The word at +0x22C predicts both pairs of
empty indices inside the cleared carry area. Both Town layouts compare the 80 bytes
starting at +0x2D0C and +0x2D60, the preceding words separately and the last two bytes
of each of 17 speaker records
(`src/engine/script/vm/script_set_speaker_resource_and_fallback.c:13-19`). With no
pending palette update, require equal palette pairs. With one, require its ID followed
by the previous ID (`src/town/map/build_land_building.c:10-37`,
`src/town/map/apply_building_pending_updates.c`). A building byte counts only if the
slot tables and all the other slot bytes determine it uniquely. Also count active
pointers and fixed viewport fields. The name padding, vacant slots, cleared areas,
indicators, sentinels and all internal repetitions are structural only. Neither an
internal mirror nor an equal neighbor proves a byte.

**`paired_home_layout` (0 bytes checked, 9,639 structural only).** The descriptor blocks
in the Town engine and Square agree on two adjacent home images after the primary entry.
In each, four object sets encode the rank, the initializer binds the third table and all
referenced first choices lead to terminated spawn lists. Both direct lists agree on all
three doors. Their placement is checked against the corresponding home variant, allowing
horizontal changes in whole tiles. The hut and side maps have a common sector
displacement. The four cache headers have a separate, unique common displacement that
fits consecutive sectors, IDs, lengths and trailers. Compare normalized bytes at both
sites. The stored sector addresses do not identify current cache reads. Each pair must
match at 99% of offsets after accounting for the verified fields. Differing bytes
outside those fields are excluded. Rotating the second member by 1 to 512 bytes gave 0
matches in 1,536 trials over the three pairs.

**`home_side_room_read` (286 bytes checked).** The home event handler selects either of
two tables through service 0x2D4
(`src/town/scene/player_home/event/home_event_phases_and_object_sets.c:28-46,82-89`). It
calls `src/town/shop/get_player_homerank.c:9-23` using the building in slot 11. Both
tables agree on a direct spawn list for each rank. Each has a single variant-0 interior
door with a constant true bitmap entry.
`src/town/map/door/entry_and_transitions.c:235-275` passes its map record directly to
the same scene loader as the hut. Check all three transfers, plus the short cache at
rank 1 through the object-set reader. Two empty choice lists provide no such cache
evidence.

**`relative_script_sector` (1,394 bytes checked including 928 opaque, 231 structural
only).** The optional selectors in
`src/engine/resource/optional_map_resource.c:17-24,27-31,34-38` each name one sector
through a CD descriptor. Require an identical sector elsewhere, a numeric tag, at least
two entries, 128 script instructions or glyphs, four distinct direct destinations and an
inline choice. Check all relative offsets and walk every instruction after the tag
through the last operand, excluding sector padding. Independent entries cannot reach
back into an earlier entry. A joint graph rejects conflicting operand and instruction
boundaries. Rotating both copies together with the tag and padding fixed gave 0 matches
over all 2,675 nonzero shifts of the two programs. Only the two descriptor targets have
independent reads. Their contents remain opaque. Only those reads enter the opaque
subtotal. The other instances need a supported earlier source under the paired copy
rule.

**`directory_remainders` (21 bytes checked, 3 structural only).** Every row after the
first follows a reserved area and a three-byte remainder. Require eight distinct
remainders. Exactly one earlier sector of that image reproduces all 24 bytes at the same
offsets. Count only whole remainders with independently verified sources. The source
inside a parsed choice has structural evidence only. None of 512 shifts reproduced the
set.

**`draft_jump_directory` (0 bytes checked, 140 structural only).** Find one sector of
nine word-aligned rows with 26 distinct direct jumps. Reconcile the ordered groups
against the preceding image. Require all dispatch initializers, the two unindexed setups
and checked program, table or direct jump boundaries. Include a prefix of eight
consecutive flag clears before one initializer and the stop before another. None of 512
shifts of all destinations passed.

**`unindexed_draft_messages` (0 bytes checked, 626 structural only).** Identify two
standalone copies of the flag setup in a checked dispatch image. Each writes to the word
immediately after its stop. Check the intervening and adjacent messages, including every
inline choice address, with independent bounds from the dispatch and the two variables.
Preserve already checked text with single-byte digits, and omit inter-entry residue.
None of 3,072 shuffled groups passed.

**`post_table_programs` (0 bytes checked, 106 structural only).** Parse the space
between four checked dispatch tables and their variables as consecutive direct jumps
with optional terminators. All nine distinct word-aligned targets must decode together,
separately cover complete contiguous programs, and avoid each other and the jump
records. Include zero alignment after a variable when a target immediately follows. None
of 512 word shifts of the destinations passed.

**`draft_menu_fragments` (0 bytes checked, 353 structural only).** Two more tables share
an initializer and index variable with the checked handlers. Both have one unfinished
menu. Require two option markers matching a complete sibling, a full fit between
adjacent entries and intact surrounding programs. One fragment has both addresses and
both clear/stop arms without a choice opcode. The other has a two-choice header with
just one address leading to its response. These are stored structures, excluded from
normal script dispatch. None of 1,024 shifted tables passed.

**`bounded_draft_messages` (0 bytes checked, 267 structural only).** Use the accepted
handler groups to bound intervening entries. Fit whole messages, choice targets and zero
word alignment exactly between checked spans. Require at least 24 glyphs, a marker or
menu and an end instruction. Permit a nonstandard glyph only if repeated in the checked
handlers of that image. None of 5,632 shuffled bodies passed. Separately derive short
zero gaps between a terminal instruction or the end of a dispatch variable and the next
aligned entry.

**`early_scene_helpers` (0 bytes checked, 196 structural only).** The fourth counterpart
ends at two adjacent subroutines of the checked seven-way dispatch. Compare both
subroutines with the third page. Resolve both calls by ordinal, match six full handlers
and require the remaining handler to end at an instruction boundary of a longer version.
The extra initial message has the same marker, a complete graph and a terminator
touching the next entry. Follow the post-table jump back to the fourth counterpart. None
of 512 body rotations passed.

**`early_scene_pages` (0 bytes checked, 93 structural only).** Locate the unique four
consecutive sector IDs before the drafts. A choice arm following each inline table gives
the same link address five times in three pages. Compare pages one, two and four with
the first entry and two direct jump targets of a single relative image. Require each
full instruction graph, normalized address, glyph and marker to agree. Leave the gap
between separate entries out. None of 2,560 shifted entry addresses passed. This
identifies stored versions only.

**`stored_choice_program` (0 bytes checked, 28 structural only).** In one room selected
by a checked map change, follow `src/town/scene/race_track/init_keima2_scene.c:4-6`, the
object-set table and `src/town/scene/common/dispatch_first.c:7-9` to a second sector and
position key 21. Both addresses, the cache key and the length must fit the two adjacent
choice arms and their terminators. None of 443 body rotations passed. The spawn list
contains only a terminator.
`src/town/scene/library_of_scenes/build_object_set_and_select_lists.c` skips
installation for that count. This checks stored structure.

**`scene_reporter_copy` (36 bytes checked).** Resolve the six diagnostic strings used
under `src/town/devkit/` in `dev_report_kind_mode_sno.c:8-13` and
`redraw_busy_entry_list.c:12-15`. Match the argument types, label boundaries and zero
alignment, then require the entire block to equal an independently verified asset
immediately preceding a second reporter of the same size.

**`paired_fixed_scenes` (0 bytes checked, 480 structural only).** Two pairs of Town list
loaders locate their rows using the same offsets in the compiled code. See
`src/town/devkit/` `redraw_busy_entry_list.c:9-22` and
`setup_data_and_resolve_record_indices.c:9-23`, each used by two images. Require
identical nonpointer fields and compare the resolved callbacks, flag pairs, list
pointers, numbered keys and every program after relocation. The long layout leaves one
differing halfword outside the proof. Zero of 1,024 code rotations and zero of 1,024
metadata shuffles passed.

**`devkit_local_programs` (0 bytes checked, 18 structural only).** Between the devkit
jump records and the second initializer, decode the adjacent programs as one graph.
Derive their displacement from the first flag row in each compilation. Require exact
agreement after relocating every local target and the final zero word referenced by the
table load. Check the zero alignment between programs only in the linked copy. None of
512 shifts of the other image matched.

**`numbered_scene_programs` (20 bytes checked, 713 structural only).** The file
descriptors pack a one-sector transfer to the word before the numbered names. Its
initial value is the sector length of the enclosing image. Require consecutive IDs on
the following eleven pages. Two have no body. Match the parallel 32-byte rows by flag
links. Each nonempty page has one unique counterpart at a corresponding address. Decode
both instruction graphs, including every choice, and compare their full bodies after
relocation and marker normalization. None of 4,608 shifted addresses matched. The
agreement does not establish which files actually load.

**`paired_scene_rows` (0 bytes checked, 570 structural only).** The devkit row tables
have a second compilation at a sector origin determined from the repeated list pointers.
Require four complete lists with identical nonpointer fields and a bijection between the
twelve distinct targets. Trace nine jumps to consecutive native call records, a default
message and a loop. Every call in both images must point to a registered function.
Compare the leading record and reconcile the duplicated start routine and entry pointer.
No permutation among 512 shuffled lists of whole records matched. This checks layout
beyond the fields consumed by the list initializer.

**`indexed_scene_files` (100 bytes checked).** Under `src/town/devkit/`,
`shop_run_open_sequence.c:17-23` passes the same selection to
`load_scene_data_block.c:28-34` and `invoke_indexed_runtime_operation.c:6-15`. Check
both calls, use the parallel populated row pointers to bound the selector bytes and
verify all 11 eight-byte entries. Each has the same packed destination just before the
file names and points to a different reverse-ordered path ending in its own decimal
index. Zero of 512 record permutations matched. This includes entries that the selector
omits.

**`eight_jump_scene` (0 bytes checked, 322 structural only).** Rebuild the scene behind
the assembler fragment from a linked draft. Follow eight jumps, a three-address switch
and both stores to its local data. The linked build adds two menus with identical
normalized bodies. Remove these, insert the source prefix, move every pointer and
reconcile all instruction boundaries. Compare all rebuilt bytes except for the seven
nonzero alignment gaps in the second image. No rotation by one to 512 bytes before
initialization passed with all entry jumps fixed.

**`assembly_source_prefix` (0 bytes checked, 256 structural only).** A sector starts
with assembler directives cut at a power of two immediately before eight distinct
in-bounds jump addresses. Check the data section, two numbered includes, one export,
three imports, the matching label and the low and high byte expressions for its flag.
The source ends at a partial directive. Zero of 512 operand-letter shuffles passed.

**`six_jump_scene` (0 bytes checked, 480 structural only).** Trace six word-targeted
jumps in linked and relative images. One more flag clear moves the destination of a
store, the following word and the later entries. Check every branch, the zero word and
alignment. Require identical normalized programs on both sides of the initializer,
including an extra entry before it. The final two-way menus end at self-addressed calls
in one version and a table reference to the next byte in the other. Zero of 1,024
rotations after the header fit.

**`paired_flag_scenes` (0 bytes checked, 2,933 structural only).** Align the end of the
paired menus to the next word. Match the following selector to a second build whose
relative case address gives an independent sector origin. Decode the adjacent programs
with no overlapping operands and at least twelve inline menus in each. Replace addresses
with displacements and compare the four opening entries, a block bounded by two flag
targets, the final two entries and the position and context of the one nonstandard
glyph. Omit two bytes between entries in the second build. None of 512 shifts after its
initial marker matched.

**`draft_menu_pair` (0 bytes checked, 215 structural only).** The first call in a Town
draft targets an array of eight six-byte self-addressed placeholders. Derive the second
entry from the first menu and follow both three-way choices, including the second loop.
All branches must land on instructions, all stubs must be called and the combined graph
must be contiguous. Zero of 512 shuffles preserving the first call and pool fit.

**`numbered_draft_scenarios` (0 bytes checked, 928 structural only).** A linked Town
draft starts with eight self-addressed call and return pairs. Decode the opening and
five continuations together, using the older two-byte marker checked in the relinked
pairs. Follow consecutive flag tests into numbered records that supply the continuation
addresses. Each continuation sets the matching flag, calls its own placeholder and
parks. The graph and tables must cover every byte from the opening stub to the last
park. No rotation by one to 512 bytes of the five bodies validated. These stubs and the
extra register in the records are evidence of draft layout only.

**`ability_label_ending` (2 bytes checked).** Resolve 19 labels and their separator from
the compiled addresses in `src/dungeon/fusion/build_actor_talent_name_list.c:17-145`.
Validate the direct double-byte form read by
`src/dungeon/item/message/expand_text_control_codes.c:14-48`. Every terminator rounds up
to the next label. The final one aligns to the start of the following compiled text.
Count that last terminator and its zero alignment.

**`sequence_alignment` (3 bytes checked).** Two directory offsets relative to byte 16
resolve to verified sequences. Check the event grammar including variable-length deltas,
repeated status and channel programs. All 3,513 note starts have matched stops. The
first end marker reaches the second sequence exactly. Rebuild the zero bytes needed to
round the second end up to a word. With headers held fixed, none of 1,024 rotations of
the event bytes parsed.

**`relinked_dispatch_words` (16 bytes checked).** Find seven equal compiled text extents
spaced twelve sectors apart and require each initial pointer to name its first function.
After the code, take arrays with at least ten distinct local destinations, keeping
interior nulls. Require six complete verified assets and reproduce every word in the
seventh by relocation. All nonzero entries must match registered functions in all seven
images. No resource selection is inferred.

**`single_image_directory` (50 bytes checked).** Ten consecutive Dungeon records each
have a count of one and a single 16-byte relative offset. Follow the offset and require
the 672-, 5,760- or 8,192-byte image to recompress exactly under one of the two
encoders. Rounding each end up to a sector reaches the next record. Require at least
four records and a zero eight-byte prefix in all but at most one. Leave the exceptional
prefix unclaimed. No shifted page reproduced in 5,120 trials.

**`empty_floor_spawn_record` (65 bytes checked).** Step back one sector from the 39
checked floor reads. The two 32-byte tables and track byte follow
`src/dungeon/level/generate.c:1174-1185`. All sixteen species are zero with level one. A
zero species stops the spawn in
`src/dungeon/item/spawn_floor_monster_from_table.c:83-99`. Reproduce the other 33 bytes
from floor one, check the shared species pool on floors one through five and require
generated fill immediately afterward. None of 512 shuffles of the first table preserved
all slot pairs. This does not claim selection of floor zero.

**`linked_card_entry` (4 bytes checked).** Rebuild the first word of the developer card
image from its link address and compiled placements. Three consecutive adapters call the
same initializer and screen constructor, differing only in the argument in the second
call’s delay slot. Check selectors one, two and zero in that order and all three
symbols. The first word exactly equals the relocated address of the first adapter. This
does not establish a caller.

**`card_background_packets` (40 bytes checked).** Under `src/frontend/card/` check the
three word loads for each record in `card_background_init_prims.c:11-18`,
`card_background_init_overlay_prims.c:10-18` and
`card_background_init_selected_prims.c:14-22`. The triples are consecutive. Each has a
zero middle word and a 24-bit third word. The last two triples agree exactly. Check all
four tag bytes indexed by `card_background_build_border_packets.c:15-27`.

**`card_panel_indices` (65 bytes checked).** Seven compiled wrappers set the same call
target, a linked panel list and a different immediate argument for each panel size.
Check the common instructions and resolve the list and limit in each wrapper. Each list
is a permutation starting at zero or one. Its final entry is its maximum and equals that
argument. No common shift of one to 512 bytes preserves all seven relationships. Exclude
the bytes between each list and the following word boundary. The external callee is not
required for this structure check.

**`card_slot_labels` (132 bytes checked including 122 opaque, 42 structural only).**
Check the four command labels, two slot titles and selected and optional labels read
under `src/frontend/card/` by `card_dev_bind_row_labels.c:13-19`,
`card_dev_layout_title_entries.c:13-15`, `card_dev_layout_selected_slot_entries.c:23-24`
and `card_dev_layout_dungeon_save_badge.c:17-18`. For
`card_build_selected_slot_details.c:44-64,83-88,108-115` and
`build_memory_task_text.c:25-40`, check the 42-, three- and five-byte copies, glyph
boundaries, controls and numeric fields. Only the first of the two prefix pointers is
used there. The second fills the interval up to the icon table and addresses the
adjacent string with the same final glyph. Exclude that unused string. The empty title
and space separator are fixed. Count the remaining strings as opaque reads, including
the fixed-length copies. None of 512 shuffles of the detail and prefix group parsed.

**`card_dialog_layout` (208 bytes checked including 120 opaque, 18 structural only).**
The compiled functions in `src/frontend/card/` address all four layout fields. See
`message/card_dev_build_message_window_packets.c:33-48,58-78`,
`message/card_dev_position_dialog_text.c:15-33`,
`card_dev_update_message_choice_highlight.c:12-17` and `init_menu_object.c:15-19`. The
two table lengths agree on 20 rows. Check ordered command IDs, the copied quad template
and all 80 text pointers. The longest line exactly fills each width. Unused entries
point to empty text. The last active lines of the three choice dialogs have the same two
words under `find_text_word_bounds.c:18-48`. None of 512 permutations of the pointers
fit all the layouts. The strings, variable row heights, initial choices and copied quad
dimensions are opaque reads.

**`card_file_parameters` (70 bytes checked including 45 opaque, 18 structural only).**
Under `src/frontend/card/`, `card_dev_build_slot_path.c:11-17` and
`service/count_dev_card_entries_matching_search_path.c:16-22` select the same two device
paths. Check the wildcard, prefix and five numbered suffixes plus temporary slot 5
(`card_dev_write_save_via_temporary_path.c:12-17`). Match format arguments in
`service/card_dev_run_selected_operation.c:19-32`, `card_dev_print_status.c:10-13` and
`card_dev_store_save_xor_checksum.c:21-24`. Require zero alignment up to the next
independently addressed string. Only the wildcard and numbered suffixes have exact
string values. Device paths, the prefix, the counter label, the temporary suffix and
diagnostic formats are opaque reads.

**`ordered_palette_ramp` (0 bytes checked, 64 structural only).** At 32-byte boundaries
require a transparent entry and fifteen distinct RGB555 shades. Each channel must
descend from at least 24 to at most four, in steps of at most six. Require a peak of 31
and channels within five of each other at each index. Five rows qualify, including three
in an independently read sprite resource. None of 2,560 shuffles passed with
transparency, brightest and darkest entries held fixed.

**`paired_card_cursors` (112 bytes checked).**
`src/frontend/card/card_dev_refresh_slot_pair_display.c:21-42` loads two row mappings,
brightness values and frame pointers. Check both permutations, the two levels and the
stationary and animated lists. Each closes at its own start by the tag rules in
`src/engine/graphics/advance_timed_tagged_stream.c:20-42`. The eight moving frames
follow two identical timing cycles and point to consecutive centered parts sharing one
palette and disjoint texture rectangles. The stationary cursor uses the first part. Both
slots start selected but disabled
(`src/frontend/card/menu/card_dev_init_slot_pair.c:10-13`,
`src/frontend/card/card_dev_set_paired_choice_animations.c:14-28`). None of 512 shuffles
of the eight rows kept that order.

**`card_header_template` (269 bytes checked including 2 opaque).**
`src/frontend/card/save/init_save_header_buffer.c:11-21` copies 512 bytes and then
replaces the title with 39 bytes. Resolve both addresses from the compiled copies and
check them against their linked symbols. Check the three-block header, title lengths,
terminators, reserved bytes and palette. The glyphs in the header and replacement title
are opaque reads. Each of the three frames is a solid square in the corresponding
primary colour. Exclude the byte after the title terminator.

**`image_page_alignment` (238 bytes checked).** Rebuild the zero to three bytes needed
to round a compressed page to the next four-byte boundary. Decode the named page to its
declared size and require the next source to start exactly at that boundary. Any
intervening unlisted page must expand to 8,192 or 16,384 bytes and recompress exactly.
Also check internal boundaries in the verified palette pack and in a pair repeated
before a third reproducible page. Exclude the end of the final page. This proves the
alignment without assuming a read of the padding by the decoder.

**`linked_spell_sprites` (689 bytes checked, 24 structural only).** Seven spell images
have a sprite block between the compiled body containing the entry and the regenerated
fill. Resolve address operands from that text. Check the flags, textured rectangles and
palette slots of each 12-byte part. Two blocks have local animation loops over eight
parts, and a third reverses a complete 16-frame resident sequence with its own terminal
link. Two images install a single part at sprite offset 8, one with a separate byte
load. Two more have five parts and a zero counter with both halfword loads and stores.
Exclude parts without a source reference in those blocks. Shuffling each block 512 times
gave 0 matches in 3,584 trials. These are linked structures. Spell selection remains a
separate question.

**`same_offset_copy` (1,783 bytes checked).** Some sectors in Town and Dungeon share a
suffix or an interior range after unrelated data at their starts. Compare the same
physical offsets across files and require at least 64 consecutive equal bytes in one
sector, including a 32-byte window with at least twelve distinct values. Require
independent coverage by C or checked ranges for every source byte before copies. Count
only the gaps remaining after other checks.

**`reconstructed_tree_stream` (0 bytes checked, 2,149 structural only).** One Dungeon
page uses a different LZ format. A sector-relative offset of 16 follows a count of one.
Decode 8,192 bytes from eight flags per group, literals, short references of two to five
bytes or long references of three to 34 bytes. Require the flagged end marker. Re-encode
from the output alone using a 1,024-byte ring with 34 bytes of lookahead. A binary
search tree selects the nearest equal-length match on its search path. Even the final
reference, chosen using the old ring contents before shortening, must reproduce. All
2,165 input bytes agree. Rotating the stream by 1 to 512 bytes yielded no complete
pages. There is no independent digest of the decoded page. The round trip is structural
evidence only.

**`relinked_factory_data` (2,044 bytes checked).** The seven banks after the normal
slots for resource 55 repeat their factory headers and compiled text boundaries with a
common 4,096-byte shift in link address. The data from the end of that text to the
script terminator agrees after relocating all 45 local addresses, including 15 data
targets. Exactly two aligned external addresses change identically across the seven
pairs. One intervening byte varies and stays open. Ten identical zeros then precede the
independently regenerated fill. Rotating the data before the gap by 1 to 512 bytes gave
0 matches in 3,584 trials. Resource 56 selects a separate fixed transfer. No normal load
is inferred for these copies.

**`monster_factory_slot_read` (790 bytes checked).** The normal path in
`src/dungeon/monster/load_monster_code_module.c:42-76` selects twelve sectors from the
resource and cache slot and reads the first word as a factory pointer. Exclude both
fixed-read cases. Require three previously authenticated slots, then check all seven
disc windows. Each first pointer must reach the start of compiled text or a registered
function inside it. All seven must agree on the text boundaries, the first 64 bytes at
the factory entry and all 21 initial words after relocation. Every nonzero word points
to an aligned instruction in that text, with at least ten distinct targets. Only
transfer bounds are claimed for the remaining bytes.

**`paired_page_palette` (128 bytes checked, 343 structural only).** Two consecutive
equal-sized pages each start with 256 colors. A transparent index precedes 127 colors
with bit 15 set, red at least green and green at least blue. Brightness decreases or
stays constant at stride four. The unused half exactly reproduces an eight by sixteen
red and green grid. Only the transparent entry and generated grid count. The warm colors
have structural evidence only. Each following stream recompresses exactly and yields
16,384 indices covering at least 127 of the 128 active slots, none in the grid. The rest
of its last sector is zero. Shuffling the 127 colors with the grid and transparent index
fixed gave 0 matches in 1,024 trials.

**`copy_of_checked_sector` (1,822 bytes checked).** Compare complete aligned 2,048-byte
sectors with at least twelve distinct byte values. Every source byte must have C or
independent checked ownership before the copy step. Same-file sources must precede the
target. This proves equality across adjacent ownership boundaries, including the short
gaps between existing copy records. The check makes no claim about which copy the game
selects.

**`matched_palette_pack` (4,690 bytes checked, 588 structural only).** A sector begins
with four rotations of a 15-color strip. After 13 palettes of 256 colors, eleven aligned
streams reproduce exactly by recompression. Each corresponding page in three checked
image lists agrees in dimensions and at least two thirds of decoded bytes. In every 128
by 128 page each 16 by 16 tile uses one palette half. Seven palettes reproduce exactly.
The rest require uniform high bits and agreement by 16-color strips, including the
rotating colors, ramp endpoints and empty upper halves. Both versions of the replaced
half-palette have 128 distinct colors with decreasing brightness at stride eight.
Shuffling each palette 512 times, preserving empty upper halves, gave 0 matches in 6,656
trials. Count only whole colors equal to the corresponding upload entry. The ordering
and strip checks cannot recover edited colors.

**`draft_handler_table` (0 bytes checked, 2,219 structural only).** In two zero-based
drafts each indexed jump table gives the same sector-aligned image base as its
neighbors. Require the matching store to the selector word, a zero initial value and
matching variable numbers on both loads and the jump. Both six- and seven-byte load
forms occur here. The shorter layout is structural only and cannot be assumed to work
with the seven-byte opcode in `src/engine/script/opcode_54_load_indexed_word.c:7-26`.
Require at least four complete tables, three distinct selector words, 12 different
destinations and 80% complete tables per image. Discard each table with a malformed
target. Recheck the remaining handlers together for conflicting instructions or data.
Shifting every target by 1 to 512 bytes gave 0 matches in 1,024 trials.

**`moved_script_section` (49 bytes checked, 5,658 structural only).** Some sections of
the Town drafts moved within the zero-based versions. Index the difference between each
pointer location and its target modulo the sector size. Require a single displacement of
both coordinates for at least 12 links to eight distinct targets over 256 or more bytes.
Every internal reference must agree and at least 97% of the section must reproduce after
relocation and marker conversion. Omit external pointers, edits and ambiguous
placements. One section crosses the descriptor boundary. Four consecutive corresponding
links into the following sector and matching links there locate the continuation. This
does not extend a read. Rotating one member by up to 512 bytes gave 0 matches in 4,568
trials over nine sections.

**`indexed_script_draft` (0 bytes checked, 1,523 structural only).** Within two
identical sector-aligned drafts, a table load by variable is followed by a jump through
the same variable (`src/engine/script/vm/script_load_table_word_by_variable.c:6-41`,
`src/engine/script/vm/script_jump_to_variable.c:4-9`). Two tables independently give the
case count and each target returns its argument through variable 15. Two others select
aligned message handlers in ascending order with a common block index per table, then
optional parked cases. Validate all targets jointly with both opening jumps. Allow at
most one nonstandard double-byte position occurring at least three times. Check disjoint
code, tables and referenced word storage. The third opening jump is excluded because its
target would overlap an indexed load. Shifting the body by 1 to 512 bytes with all four
tables fixed gave 0 matches.

**`polygon_type_records` (1,459 bytes checked).** A sequence of debug declarations
describes TMD polygon types. Infer the color bytes, normals, vertex indices and
alignment from the shading mode and vertex count in each typedef. Reconstruct every
member name, type and offset, plus the header, end record and typedef with the same
computed size and tag. Require at least three consecutive complete types and compare
partial neighbors only where their bytes reproduce. The leading suffix must include
eight members and both closing records. The final prefix must reach a sector boundary
and agree with the four-vertex form of an earlier triangle. Shuffling the member records
inside each complete declaration preserved 0 of 512 series.

**`exit_home_cache_read` (279 bytes checked).** The Dungeon exit selects the secondary
home map by rank (`src/engine/object/dispatch_town_transition.c:45-55` and
`src/engine/scene/change_map_by_home_rank_secondary.c:11-12`). The three map records
share the checked transition scene. `src/town/menu/window.c:418-445` copies the
one-based map index and invokes its initializer.
`src/town/scene/player_home/process_history_and_copy_entry_value.c:11-15` uses that
index to select an object-set table. Check three distinct, terminated tables with
matching keys and require the same cache extent through each nonempty spawn list and the
masked-key installer.

**`room_script_map_change` (1,829 bytes checked).** Three checked rooms link choices to
eight-byte position records. The lookup in
`src/town/scene/library_of_scenes/main.c:16-36` returns an index. Use the corresponding
result field as a candidate cache address. Parse both sides of branches, subroutine
calls and inline choice tables (`include/engine/script.h:16-108`,
`src/engine/script/vm/interpret_script_opcodes.c:121-172` and
`src/engine/message/render_message_glyphs.c:18-40`). Require at least two distinct
direct destinations, a choice table, no overlapping instructions and complete coverage
from entry to native call. Opcode 0x4C reads the function address
(`src/engine/script/vm/script_call_native.c`, `script_call_native`). Each linked wrapper
calls service 0x218 with a local map record
(`src/town/scene/common/service/change_map_to_town_scene.c:6`). Check its area,
descriptor, load window and any supported child cache as for the home doors. Replay only
the descriptor reads and installed bytes. Event reachability depends on the selector and
game state. Keeping the cache ID fixed and rotating the rest of each payload gave 0
matches over all 58,537 nonzero shifts of the three payloads.

**`town_hut_scene_read` (4,353 bytes checked).** From the verified room 1 image, both
direct home object sets have a variant-1 door
(`src/town/menu/window.c:357-373,613-645`).
`src/town/map/door/entry_and_transitions.c:256-275` indexes the destination table using
the capacity-building ID in slot 33
(`src/town/scene/monster_hut/get_monster_hut_size_index.c:7-31`). The five IDs match the
possible upgrades. All five maps name the same sector transfer to the scene base, via
`src/engine/object/change_map.c:50-68`,
`src/engine/resource/optional_map_resource.c:10-14,17-24`. The five hut tables selected
by `src/town/scene/monster_hut/select_scene_data_table_by_entry_index.c:11-26` also
agree on a short cache record. Check its sector count against the installed length and
count just that length, following the same masked-key installer as for the other object
sets (`src/town/menu/window.c:440-445` and `src/dungeon/system/resource.c:205-219`).

**`object_set_cache_payload` (5,671 bytes checked).** Starting from the checked Town
Square and door modules, the census follows each supported initializer to the object-set
table and cache buffer
(`src/town/scene/library_of_scenes/init_object_set_runtime_pointers.c:18-25`). It checks
the linked instruction patterns and the agreement of separately bound pointers. In the
28-byte table it follows choices to a nonempty spawn list ending in flag 0x80
(`src/town/scene/library_of_scenes/build_object_set_and_select_lists.c`,
`src/town/scene/library_of_scenes/populate_and_dispatch_entry_records.c`).
`src/town/scene/library_of_scenes/find_masked_record_and_initialize.c` installs the byte
count from the end pointer and buffer origin. The sector address comes from the second
descriptor word. The first payload word must match the descriptor ordinal starting at
eight. The check follows the cache allocation (`src/dungeon/system/resource.c:105-148`)
up to the installed byte count, excluding extra bytes transferred by
`src/engine/cd/cd_read_requests.c:19-25`. Reject choices blocked by flag 1
(`src/town/player/state/get_script_flag_mask.c`). Which other choice is active depends
on game state.

**`status_portrait_payload` (31,452 bytes checked).** The decoded menu selects a player
status code or a species for each status slot.
`src/engine/menu/monster_status_portrait_cache.c:11-41,65-90` supplies the two sector
formulas and queues the transfer. The census follows the player mapping
(`src/engine/menu/display_icons.c:45-61`) and four texture pointers from the reproduced
menu. Each slot uploads 32 by 32 four-bit pixels. Nonzero slots can also upload one of
three 16-color palettes at byte 512 (`src/town/shop/stat_display.c:256-289`,
`src/engine/menu/display_icons.c:18-30,33-42`). Each palette must start with a zero
entry and contain color data. The species records fill the consecutive sectors up to the
next checked image list. The check covers the possible upload sources only and leaves
individual selections open.

After all checks, 14,418 first-instance bytes of repeated blocks remain unclassed.
<!-- physical-census:end -->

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
The second copy of `mark_devkit_list_busy_and_remap_callbacks` reads a list directly from a different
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
  `run_indexed_callback_list` to `load_floor_callback_module`. The census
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
  `create_background_cylinder`. On an index change, the creator passes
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
`choose_floor_layout_and_load_encounters` and `load_floor_spawn_tables` in both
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
- **`older_dungeon_head_bank`.** Extent: what has no C of the nine banks recorded
  in `docs/evidence/older_dungeon_head_banks.json`, with one ledger record per
  bank (scope `bank`): the word at the start of each and what lies between its
  routines. The routines count as `c_text`. Checked by
  `older_head_bank_problems` in `tools/lint/ledger_integrity.py`: each record
  spans its complete bank; each bank's entry word,
  both call targets, the resident function's body hash, the hash of the call
  sequence and each record's hash equal the disc. Limit: that no loader reaches
  these banks rests on the evidence file's stated absence of references in the
  surveyed resident code, which the tool does not test.
- **`bank_pointer_table`.** Extent: two DUNGEON records, each between a bank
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
- **`sdk_asm`.** Extent: in SLUS, linker map inputs under `build/asm/psyq/` and `build/asm/data/psyq/`;
  in the overlays, active `sdk_asm` records of
  `ledger/coverage_regions.jsonl` (21 records in MAIN, OVMOVIE and TOWN; each
  names its evidence file), and active `sdk_data` records of the same ledger:
  the strings, tables and variables of a library object. Checked: for SLUS, the
  whole image equals the disc executable and the map bounds match its load
  header. The `sdk_asm` records of the overlays are held against the
  signatures of the library objects by `tools/library_signatures.py`: every
  byte outside the address fields, the size of the object and the place that
  each address field leads to; and every byte of the range by a digest of the
  disc. Eight calls in the card library objects of MAIN
  lead to a program that is not on the disc: `END.OBJ` calls 0x8007C938,
  0x8007CA38 and 0x8007CA48, `PATCH.OBJ` the first two of them, `INIT.OBJ` the last two and 0x8007CB08. By the library
  they are `FlushCache`, `EnterCriticalSection`, `ExitCriticalSection` and `ChangeClearPAD`, which
  the main program on the disc has elsewhere: the trace of another build of
  it. For the `sdk_data` records the census compares the digest,
  and it refuses a record that names no evidence, that no library object names,
  or that overlaps C or library code. The library segments of the executable are
  held against the signatures in the same way, as 163 whole objects; see
  [the library code of the executable](slus_library_code.md). The headline
  counts the class as declared, not checked.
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
