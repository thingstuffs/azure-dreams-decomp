# Unused content

[Guide index](README.md) · [Save data](save-data.md) · [Oddities](oddities.md) · [Disc census](../evidence/physical_coverage.md)

The disc holds programs and data that the released game does not use: an older
build of the town games, development tools, draft scenes, old copies and a
large amount of filler. This page lists them and says how each one was
recognised.

The older town games were started in a PC build of the game, see
[below](#what-a-test-run-showed). Everything else on this page was read in the
code and on the disc, not run. "Not used" means that no code, table
or script that loads or calls it was found. That is strong evidence for a whole
program that is linked to an impossible address, and weaker evidence for a
single routine. All offsets are offsets in the named disc file.

| What | Where | Why we think it is unused |
| --- | --- | --- |
| [Older town games](#the-older-town-games) | `TOWN.BIN` `0x78B800` to `0x796000` | Linked above the memory of the console |
| [Card server of the development kit](#the-development-card-server) | `MAIN.BIN` `0x269000` to `0x275800` | Linked above the memory of the console |
| [Draft scenes](#draft-scenes-and-test-programs) | `TOWN.BIN` from `0x7F4000` | Only one script call leads there, and no shipped script makes it |
| [Old monster programs](#old-monster-programs) | `DUNGEON.BIN` | Linked against another version of the tower program |
| [Developer files](#developer-files) | `TOWN.BIN` | Text and tables of the build, no program reads them |
| [Filler](#filler) | all four container files | Output of a random number generator |
| [A second Mia](#a-second-mia) | the resident town program | A complete entry in the table of persons, but nothing that asks for it was found |
| [Routines without a caller](#routines-without-a-caller) | in the shipped programs | No reference found |

The PlayStation has 2 MB of main memory, `0x80000000` to `0x801FFFFF`.
Development hardware had more. A program that is linked to an address such as
`0x80400000` therefore cannot run on the console without being linked again.

## The older town games

43,008 bytes in `TOWN.BIN` hold an older build of the town games. It is linked
at `0x80526400`, and it calls routines at addresses that belong to an older
development build of the main program. In the released program those addresses
are in the middle of routines, in data or in nothing. No loader for these sectors was found. The
header file of its imports also states that the Japanese `TOWN.BIN` has the same
sectors.
Source: [the list of its imports](../../include/town/devkit/old_minigame_imports.h).

It has six starting routines. They are the six rows marked "linked above the
2 MB of the console" in the
[list of unreferenced routines](../../ledger/unreferenced_routines.tsv).
Several file names below were chosen before the games were recognised, so a name
such as "title menu" does not describe the file.

| Game | Old start | Released start |
| --- | --- | --- |
| Mole game | [old_mole_initialize](../../src/town/old_minigame/old_mole_initialize.c) | [create_mole_minigame](../../src/town/minigame/mole/initialize_mole_minigame.c) |
| Tako (octopus) game | [old_tako_initialize](../../src/town/old_minigame/old_tako_initialize.c) | [create_tako_minigame](../../src/town/minigame/initialize_tako_minigame.c) |
| Snowball | [old_snowball_initialize](../../src/town/old_minigame/old_snowball_initialize.c) | [create_snowball_minigame](../../src/town/minigame/initialize_snowball_minigame.c) |
| Casino wheel | [old_wheel_initialize](../../src/town/old_minigame/old_wheel_initialize.c) | [create_casino_minigame](../../src/town/minigame/initialize_casino_minigame.c) |
| Slot machine | [old_slots_initialize](../../src/town/old_minigame/old_slots_initialize.c) | [create_slot_machine_objects](../../src/town/minigame/slots/create_slot_machine_objects.c) |
| Gym | [old_gym_initialize](../../src/town/old_minigame/old_gym_initialize.c), only a beginning: it counts up and has no game | [create_gym_minigame](../../src/town/minigame/initialize_gym_minigame.c) |

The monster race is not in the older image.

### What is different

| | Older build | Released game |
| --- | --- | --- |
| Step of a wheel bet | [1,000](../../src/town/old_minigame/old_wheel_update_controller.c) | [100, up to 10,000](../../src/town/minigame/wheel/update_wheel_betting_round.c) |
| Value of one slot machine unit | [1,000](../../src/town/old_minigame/old_slots_update_machine.c) | [100](../../src/town/minigame/state/process_slot_machine_state.c) |
| Button that acts in the games | Circle | Cross |
| Address of the records in the save | `0x339C`, `0x339E`, `0x33A0` | `0x35BC`, `0x35BE`, `0x35C0` |

The basic rules did not change. The timing table of the tako game, the target
table of the snowball game, the reels and the payouts of the slot machine are
equal byte for byte in both builds. The start time of the mole game and the
formula for its speed are also equal
([old](../../src/town/old_minigame/old_mole_update_controller.c),
[released](../../src/town/minigame/mole/update_mole_game_controller.c)).

### What a test run showed

The older games were run once in a PC build made from this source, not on a
console or in an emulator. The old game code, tables, texts and layout came from
the disc. The pictures, models, rooms, sound, player movement and shared helper
routines came from the released game, and the start was made by hand, because
nothing on the disc starts these games. So the run shows how the old code
behaves, not how the old build looked in every detail.

* **All six starts ran.** The mole, tako and snowball games were played to the
  end. The slot machine did one full spin, and the wheel was run for a loss and
  a win. The gym start creates one object. It only counts up and passes
the number on with a text format.
* **The mole game is the same game.** With the same input and the same random
  seed, all 145 compared pictures of the old and the released version were
  identical.
* **Tako:** the released game moves the camera to the side so that the targets
  are in view. The old one does not, and they stand at the right edge.
* **Snowball:** the camera differs during the first hop. The released game shows
  an end banner, the old one only removes its panel.
* **Slot machine and wheel:** the old versions have no window for the prize. The
  larger stakes were seen in the run.

### The two unexplained save fields

Two 16-bit fields in the [save data](save-data.md), `0x339C` and `0x339E`, look
like records of an unknown game. They are the old places of the
[mole](../../src/town/old_minigame/old_mole_update_controller.c) and
[tako](../../src/town/old_minigame/old_tako_update_controller.c) records. The
[snowball](../../src/town/old_minigame/old_snowball_update_actor.c) record was
next, at `0x33A0`. In the released game all three are `0x220` bytes later.

The released game does not use the first two. It **does** use `0x33A0`, for
something else: the display style of the tower screen. There is no missing game
and no missing score.

Money moved too: the older build has it at `0x2BCC`, the released game at
`0x2D5C`.

## The development card server

`MAIN.BIN` has a second memory card program next to the real one. It is linked
at `0x80400000` and still has its checks with messages, which name the file
`c_server.c`. A part of another copy is in `TOWN.BIN` at `0x26E000` to
`0x272000`. The C is in [`src/frontend/card/`](../../src/frontend/card/), most of it
in files with `card_dev` in the name. Sources:
[imports](../../include/frontend/card/server_imports.h),
[notes](../evidence/devkit_card_server1.md).

Its checksum covers four words more than the released one and so reads
[past the end of the save file](../../src/frontend/card/card_dev_store_save_xor_checksum.c).

## Draft scenes and test programs

A table in `TOWN.BIN` lists 25 draft scenes. Five of them begin with a program
that is linked at `0x80700000`; the other 20 do not. They are drafts for the theater, the library and the clinic. The only way to
them is call number 22, `S_flgtst` in the developers' own list. The shipped
scripts never make that call. Older versions of these scenes (24 or all 25; the
analyses differ), linked at address 0, are also on the disc. Nothing refers to those at all.

Near them are small test programs: a person for tests and a test shop, each
found twice. The C of the development programs is in
[`src/town/devkit/`](../../src/town/devkit/).

Sources: [the analysis of the scenes](../evidence/konami_assertion_sites.md),
[imports](../../include/town/devkit/flag_test_imports.h),
[the lists of the pieces](../../link/leftovers/README.md),
[script calls](script.md#8-what-the-shipped-game-does-not-use).

The Japanese event files have more voice commands than the US ones. The
[script guide](script.md#8-what-the-shipped-game-does-not-use) lists these and
the script commands that no shipped script uses.

## Old monster programs

Each monster species in the tower has a small program of its own. `DUNGEON.BIN`
also holds versions that do not fit the released tower program:

* seven old programs for **Beldo** at `0x129B000` to `0x12C5000`. They are linked
  `0x1000` bytes below the regular place and call an older tower program
  ([source](../../src/dungeon/monster/beldo_old/),
  [imports](../../include/dungeon/stale_bank_imports.h));
* nine short programs near the start of the file, from `0x7800`, that belong to
  another build. Their C counts as C like that of the released programs
  ([addresses and evidence](../evidence/older_dungeon_head_banks.json)).

There are also two older versions of the compressed menu program and ten pieces
that are equal to parts of `TOWN.BIN`. The
[disc census](../evidence/physical_coverage.md) counts them.

## Developer files

`TOWN.BIN` contains pieces of the developers' own files:

* a **list of script names** with 3,587 names and numbers. It gives the
  original names of event flags and script calls and is the best source for the
  meaning of the flags. The names are in
  [`script_symbols.h`](../../include/script_symbols.h);
* tables with type information for a debugger;
* paths of scene files on a developer's computer;
* a piece of assembler text and a command line of the linker.

The [list of the pieces](../../link/leftovers/README.md) leads to the offsets.

## Filler

15,808,505 bytes of the container files are filler that looks like data but is the
output of a simple random number generator:

```text
state = state * 22695477 + 1        output = bits 16 to 23 of the state
```

From a few bytes one can calculate the rest of a filler area. This is useful
for anybody who searches the disc for hidden content: high-entropy areas in
these files are often not compressed data.

| File | Bytes of this filler |
| --- | ---: |
| `DUNGEON.BIN` | 9,337,323 |
| `OVMOVIE.BIN` | 2,873,221 |
| `MAIN.BIN` | 2,068,461 |
| `TOWN.BIN` | 1,529,500 |

The end of the executable is filled in the same way. What wrote the filler is
not known. The [census](../evidence/physical_coverage.md) explains the check,
which calculates every one of these bytes again.

## A second Mia

The town makes its persons from [a table of kinds](../../src/town/menu/window.c). Kind 101
is Mia, holding the book to the chest, with a star that flickers in the glasses. No
list of persons in `TOWN.BIN` names this kind, and no scene program that writes the
number into a list was found. A number that the game calculates could have been missed,
and the programs of the development tools were not searched.

The picture itself is used: scripts in the library give this pose to the ordinary
Mia, several times. So kind 101 looks like an earlier way to the same picture
(inferred). This was read in the data; it was not run.

## Routines without a caller

The [ledger](../../ledger/unreferenced_routines.tsv) lists the routines for which no
reference was found in the source, in the disc data or in the decoded scripts,
about 160 at present. It records a search, not a proof. An address that the game calculates in an
unusual way would be missed. The grouping below was made by name and folder.

| Kind, largest group first | Examples |
| --- | --- |
| Small setters and getters that many scenes have as their own copy | [set_scene_entry_value_a](../../src/town/scene/casino/set_scene_entry_value_a.c), [get_scene_entry_buffer_d](../../src/town/scene/general_store/get_scene_entry_buffer_d.c) |
| Other town routines: flag tests, player positions, list searches | [give_healing_herb](../../src/town/scene/cherrl_house/give_healing_herb.c) |
| Tower routines, mostly visual effects that are never made | [apply_countdown_scaled_effect_intensity](../../src/dungeon/monster/hikewne/apply_countdown_scaled_effect_intensity.c) |
| Empty routines | [return_zero_hook](../../src/dungeon/actor/return_zero_hook.c) |
| Starts of the older town games (six) | see above |
| Shared engine, one routine | [clear_image_rect_with_scratch_buffer](../../src/engine/scene/clear_image_rect_with_scratch_buffer.c) |

Many of the first kind are probably part of a common set that was built into
every scene whether the scene needed it or not (inferred from the number of
copies).

For one more routine no caller was found in any of the five program files of the disc:
[`store_normalized_building_code`](../../src/town/map/store_normalized_building_code.c).
No jump, no stored or built address and no script call leads to it. The packed data were
not searched for it, and it has no row in the ledger. It takes the number of a building
and enters the building as ordered on the lot where it belongs:

- The circuit, the temple, Koh's home, the fountain, the hospital, the library and the
  monster hut have a fixed lot. Four numbers that stand for no building are changed
  first: 55 becomes the circuit, and 63, 57 and 56 become the three sizes of the home.
- The casino, the gym, the arcade, the theater, the bowling alley and the numbers 42
  and 43 share five lots. All of them are entered as the arcade, on the first of the
  five where nothing is ordered, and only if there is no arcade yet.
- A few more numbers (4, 15, 17, 44, 45 and 64 to 66) go to one of the fixed lots as they
  are. Every other number does nothing.

The scripts order a building through
[`BuildLandBuilding`](../../src/town/map/build_land_building.c), which keeps the number as
it is and is given the lot, except for the hut. So this looks like an earlier way to do
the same (inferred). It was read, not run.
