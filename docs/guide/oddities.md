# Oddities

[Guide index](README.md) · [Save data](save-data.md) · [Unused content](unused-content.md) · [Known bugs](../BUGS.md)

Surprising but true facts about how Azure Dreams works and how it was built.
Every entry links to the code. "In play" says what the code means for a player.
These facts were **read in the code, not tested in the game**, and "inferred"
marks a conclusion. Bugs with a number, such as B011, are explained in
[Known bugs](../BUGS.md) and are not repeated here. Oddities of the script
language are in the [script guide](script.md#9-original-game-quirks).

## Little-known controls

Whether the printed manual explains some of these was not checked.

**1. After the ending, a second controller changes the speed.** In the tower,
when the flag `F_end_ending` is set, L1 or R1 on controller 2 selects 60 updates
per second and L2 or R2 goes back to the normal 30.
In play: the tower should move more smoothly, and things that count updates
instead of time may run faster (inferred).
[Source](../../src/dungeon/player/update_sound_settings_from_pad.c)

**2. The second controller moves the town map.** Up and Down on controller 2
shift the height of the map picture by 16 units. This was probably used to
adjust the picture (inferred).
[Source](../../src/dungeon/level/townmap.c)

**3. A building selector for developers.** A routine reads the direction buttons
of controller 2, goes through the 67 building records, and enters the chosen
one with Triangle + Cross. It looks like a test tool (inferred). What
starts it is not known: no C code does.
[Source](../../src/town/map/map_cursor_input_g00641.c),
[its start](../../src/town/map/object/create_map_cursor_input_object.c)

**4. Circle on controller 2 ends a Beldo effect.** The routine is in Beldo's
shipped program and looks at controller 2 only. No C code names it as a
callback; whether a data table does is not settled, so it may never run.
[Source](../../src/dungeon/monster/beldo/cancel_beldo_effect_on_button.c)

**5. Triangle changes the view in the tower.** Triangle + L1 changes
the distance, Triangle + L2 the angle, and Triangle + R2 the style of the
screen display. All three choices are saved.
[Source](../../src/dungeon/player/update_sound_settings_from_pad.c),
[display style](../../src/dungeon/menu/callback_position_updates_g00373.c)

**6. Reset without the reset button.** Hold Select and Start together for
about one second. The game stops the sound and returns to the start.
[Source](../../src/engine/camera/update_reset_button_hold.c)

**7. The window shade has no row in the options menu.** There, hold L2 + R1 and
press R2 to step through four shades.
[Source](../../src/frontend/settings/handle_settings_menu_input.c)

## Saves and records

**8. Loading a tower save writes to the card.** The save is marked as used. If it
is loaded a second time, the game starts in town and deletes the carried items.
[Details](save-data.md#a-tower-save-can-be-continued-once),
[source](../../src/engine/object/dispatch_town_transition.c)

**9. A broken overwrite can cost the old save too.** To overwrite a slot, the
game renames the old file to a temporary name, writes the new data **into that
file**, and renames it back. Both card menus delete a file that still has the
temporary name. In play: if the power fails during the write, the old save is
not kept.
[Writer](../../src/frontend/card/save_file_updates_g00378.c),
[deletion](../../src/frontend/libcard/card_boot_erase_temporary_file.c)

**10. A floor is saved as a random seed.** The game does not store the map. It
builds the floor again from the saved seed.
[Source](../../src/dungeon/level/generate.c)

**11. The save holds a recording of the player's actions.** Each action on the
current floor is written as two bytes; equal actions in a row share one entry. Recording
stops after about 3,840 entries.
[Source](../../src/dungeon/item/append_packed_action_record.c)

**12. The demos are save states with such a recording.** When the title screen
waits, it starts four different tower demos between other scenes. Each demo is
a complete `GameState` image of 24,576 bytes that is read over the real one;
then the recorded actions are played. In play: the demo is the real game that
plays itself.
[Loading](../../src/dungeon/level/setup.c),
[choice](../../src/frontend/settings/update_settings_menu_animation.c)

**13. Your gym record makes the gym harder.** The time between two targets is
32 minus a tenth of the **record**, never less than 1. In play: a good result
makes every later game faster, also when you play badly.
[Source](../../src/town/minigame/update_gym_minigame.c)

**14. Records start above zero.** The game raises low records to a minimum: mole
game 20, tako 40, snowball 30, gym 20. The race starts at 20 seconds. You must
beat these to get a "new record".
[Mole](../../src/town/scene/monster_bash/init_sbs09_scene.c),
[tako](../../src/town/scene/monster_bash/init_town_event_counter.c),
[snowball](../../src/town/scene/bowling/invoke_callback_and_set_shared_pointer_second.c),
[gym](../../src/town/minigame/initialize_gym_minigame.c),
[race](../../src/town/minigame/initialize_keima_interface.c)

**15. Equal can be a record.** In the gym an equal score counts as a new record.
In the snowball game this is true only for a perfect 64.
[Gym](../../src/town/minigame/object/update_gym_score_object.c),
[snowball](../../src/town/minigame/update_snowball_minigame_actor.c)

**16. Two scores in the save belong to no game.** They are the old places of two
records from an earlier build.
[Details](unused-content.md#the-two-unexplained-save-fields)

**17. The Ghosh counters have the wrong byte order.** The console stores the low
byte first. These two numbers are stored high byte first and one byte at a
time. The first counts the player's wins and sets Ghosh's level, the second
counts the losses.
[Source](../../src/dungeon/monster/ghosh/read_or_increment_capped_counter.c),
[level](../../src/dungeon/monster/ghosh/clamp_level.c)

**18. Ghosh's second gift has a rhythm.** After every win Ghosh throws a herb
(kind 1, type 15). Then the win is counted. While Ghosh leaves, a crystal
(kind 6, type 3) can drop as well, but only if the new number of wins divided
by 4 leaves 1: the 1st, 5th, 9th win and so on. Even then the chance is one
half. After a loss, or when the player refuses the fight, nothing drops.

The count stops at 9,999, and 9,999 divided by 4 leaves 3. So after win 9,997
there is never a crystal again.

Both gifts need a free object in memory and a free place on the floor.
Otherwise they are lost. The order of these steps is in the encounter script in
`DUNGEON.BIN`: the herb at `+8198894`, the win at `+8198999`, the crystal at
`+8199059`.
[Herb](../../src/dungeon/monster/ghosh/spawn_ghosh_item.c),
[crystal](../../src/dungeon/monster/ghosh/spawn_ghosh_item_sometimes.c)

## Rules that the game does not explain

**19. Some talents are never shown.** By the notes in the
header, the game's own list leaves out these talents: protection from a Zu's bark, from being carried off by a Garuda and
from a Picket that steals, and two that decide which body a fusion keeps.
[Source](../../include/shared/actor_property_flags.h)

**20. A talent without an owner.** One more talent bit doubles the experience for
defeating a monster. The header
states that no named species has it.
[Source](../../include/shared/actor_property_flags.h),
[use](../../src/dungeon/player/object/can_entity_gain_level.c)

**21. Tyrant forgets its friends.** After its two hops, Tyrant attacks anyone near
it for 8 to 15 turns, its own side too.
[Source](../../src/dungeon/monster/tyrant/update_tyrant_go_wild.c)

**22. A talk about money that probably never happens.** The home dialogue
compares an amount with 10,000 and 20,000. The only code found that writes this
amount sets it to 0, so the lines seem out of reach (inferred).
[Dialogue](../../src/town/scene/player_home/dialogue/select_next_dialogue_line.c),
[reset](../../src/engine/entity/reset_state_defaults.c)

**23. The first visit is special by number.** Visit number 1 starts on a guided
first floor. The game looks at the counter of visits and not at a flag for the
tutorial.
[Source](../../src/dungeon/level/generate.c)

**24. Flags 0 and 1 are not flags.** Flag 0 is always off and flag 1 is always on,
whatever the save says. Tables use them for "never" and "always".
[Source](../../src/engine/object/test_resident_bitmap_bit.c)

**25. A floor can have up to four elevators.** It is chance and nothing else.
After each elevator the game draws a number from 0 to 63, and a 0 places
another one. Four is the limit. The code tests nothing else: not the floor, your
familiars or your items. Measured by running the game's own floor builder for
16,777,216 seeds, on floor 10 of the normal tower:

| Elevators on a floor | Chance |
| --- | --- |
| Two | about 1 in 66 |
| Three | about 1 in 4,000 |
| Four | about 1 in 930,000 (18 floors found) |

Seed 1951290190 is one of those with four.

By the rule alone four would come once in 262,144 floors. They are rarer because
the random numbers are not independent. Choosing a place normally takes three
numbers, so the tests are four numbers apart. At that distance only 2 of the
4,194,304 generator states that matter pass three tests in a row, where 16 would
be expected.

The rule holds for floors that the game generates, normally floors 3 to 39 and the
second tower. Prepared floors bring their elevators from the disc.
[Source](../../src/dungeon/level/generate.c)

**26. One giant room is a special case, and also a fallback.** Two different
things in the floor generator lead to it:

* A draw made for this purpose. By the code its chance is exactly 1 in 256 for
  each attempt to build a floor. Measured, it made about 1 in 249 finished
  floors. That is a little more, because a floor whose corridors fail is built
  again.
* Bad luck. The generator tries to place up to 16 rooms, and when fewer than two
  fit, it makes one big room instead. Measured: about 1 in 1,500 floors.

Together about 1 in 214 floors has one giant room (measured with the same seeds
as above). It can also have several elevators: three such floors were seen. The
room fills the map up to a small border: 60 × 60 tiles on the 64 × 64 map. Such
a floor also has its own numbers of items and traps.
[Details](mechanics/dungeon-generation.md#one-large-room)

The Flat scroll (kind 5, type 6) does not make a giant room. It levels a
generated floor and turns walls into floor that one can walk on, but only the
rim, one tile wide, round rooms and corridors. The empty space between them
stays closed.
[Source](../../src/dungeon/item/flatten_floor_terrain.c)

## Odd code in the original

The entries below are mistakes or left-overs. The C keeps them, because it must
give the same program.

**27. "Or" written for "and".** Several effect routines test a mark with `|` in
place of `&`. The result is always true, or in two files always false, so the
mark is never really tested. In play: some effects always use the direction of
Koh, even when they were meant to use their own.
[Travel effects](../../src/dungeon/effect/travel/random_rotation_sprite_effects.c),
[transformation spell](../../src/dungeon/effect/update_transform_spell.c),
[particles](../../src/dungeon/effect/particle/create_randomly_rotated_sprite_object.c),
[Cyclone](../../src/dungeon/monster/cyclone/advance_source_adjusted_motion_action.c)

**28. X used for Y.** When a certain directional spell has no target, its end
point is calculated from the X position for both axes. In play: the end point
can be wrong when the caster's X and Y differ.
[Source](../../src/dungeon/effect/update_directional_spell_sprites.c)

**29. A step back that is too long.** When some flying effects hit a wall, the
code takes back more than the last move. The effect ends one small step from
where it was.
[Source](../../src/dungeon/effect/particle/propagate_target_flags_effect.c),
[second place](../../src/dungeon/effect/sprite/route.c)

**30. A missing "else" removes an idle movement.** Some townspeople choose one of
several idle actions at random. A choice for one action is replaced at once by
the next test, so that action is never started there. In a second routine the
random number is 0 to 3 but the code has a case for 4.
[First](../../src/town/map/update_random_idle_wander.c),
[second](../../src/town/map/paired_actor_motion_g00645.c)

**31. Kewne's lost sound.** The code has a CD sound for a spell of two casters. It
is played only if a mark is **not** set, but the mark is set a few lines
earlier. In play: the sound is never heard.
[Source](../../src/dungeon/monster/kewne/advance_item_action_and_cleanup.c)

**32. The width that stays the same.** The movie player multiplies a width by
`3 / 2`. In whole numbers that is 1, so nothing changes.
[Source](../../src/ovmovie/game_movie_playback_g01063.c)

**33. Reading and writing at address 0.** Some routines use an empty pointer. The
end of the Ghosh fight, for example, clears a bit near address 0. On the
console this does no harm, because low memory exists. It matters for a port to
another system.
[Ghosh](../../src/dungeon/monster/ghosh/teardown_boss_secondary_state.c),
[item sorting](../../src/engine/menu/category_sort.c)

**34. A mark that nobody reads.** The programs of the monster Kid set and clear a
bit that no code tests.
[Source](../../src/dungeon/monster/kid/allocate_kind_object_with_children.c)

## How it was built

**35. Three compilers.** Most of the game was built with one version of the
compiler, parts of the main program with an older one, and the card program and
town games mostly with a third. The first two are confirmed against Sony's own
programs; the third is the best candidate.
[Details](../FIDELITY.md#compiler-and-assembler-evidence)

**36. Many programs in one address.** Memory is small, so town scenes and
monsters are separate programs that replace each other. The same address
therefore means different things at different times, and many scenes have their
own copy of the same small routine.
[An example that exists twice](../../src/town/devkit/load_record_list_by_index.c),
[loading](engine.md)

**37. Dialogue calls program routines by number.** The story is not in the
compiled code alone. Scripts use a table of numbered routines and can also
contain the address of a routine.
[Script guide](script.md#5-call-numbers-system-variables-and-flags)

**38. The developers' names are on the disc.** A list of 3,587 script names was
left in `TOWN.BIN`. Many are Japanese words in Latin letters. The translations
are inferred: `mogura` mole, `tako` octopus, `funsui` fountain, `huusya` windmill,
`otera` temple, `koya` hut, `zukan` picture book, `akichi` free lot.
[Names](../../include/script_symbols.h)

**39. Error checks for developers stayed in the game.** The code still has checks
that print a source file name and a line number. They show, for example, that a
scene program came from a file called `main.c`.
[Example](../../src/town/scene/draft/find_entry_28_index_or_assert_rev_b.c),
[full list](../evidence/konami_assertion_sites.md)

**40. The same memory under a second address.** The console shows its memory again
at `0xA0000000`. The tower uses this second address of Koh as a secret mark: an
item routine called with it knows that this is the second call and applies the
effect.
[Explanation](../../include/dungeon/item.h),
[call](../../src/dungeon/player/advance_category_action_callback.c)

**41. The stack moves for one drawing routine.** The routine puts its stack into the
console's small fast memory. The macro comes from a Sony example and was
changed a little.
[Macro](../../include/slus/spadstk.h),
[use](../../src/engine/graphics/draw_tinted_node_sprites_scratch.c)

**42. Almost 16 MB of the disc files are random numbers.** They are filler and
can be calculated from a short formula.
[Details](unused-content.md#filler)
