# Original Azure Dreams bugs and their causes

Most bugs here were found by players and documented in the [adrando randomizer guide](https://adrando.com/guide/bugs.html); this page maps reports to their causes in the code. Credit belongs to the Azure Dreams community. The guide uses bullet entries; the labels below identify them.

The retail logic is preserved. Most entries are static code and stock-data checks; the Golem button and movement
branches also have host executions of their C definitions. Entries from B030 on carry a mark:

- **SEEN**: watched in a PC build made from this source. It was not run on a console or in an emulator,
  unless the entry says so.
- **READ**: settled by reading the code. It was not watched in play.

## Community bugs

### Spawning monsters past level 99

[adrando entry: Spawning monsters past level 99](https://adrando.com/guide/bugs.html).

- **B016**: Egg bombing at the capped level 99 leaves a leveling loop running forever. The same uncapped-loop pattern exists in floor spawn/restore. Source: [advance_egg_bomb_sequence](../src/dungeon/effect/advance_egg_bomb_sequence.c).
- **B016S**: On second-tower floor 99, the uncapped spawn groups can request level 100. The game loops forever after the monster reaches level 99. Source: [spawn_floor_monster_from_table](../src/dungeon/item/spawn_floor_monster_from_table.c).

The egg-bomb formula can already reach the problematic capped index at Koh level 49. The guide describes 50+. Both ordinary second-tower floor-99 spawning and egg bombing share the uncapped leveling loop.

### Large EXP reward crashes

[adrando entry: Large EXP reward crashes](https://adrando.com/guide/bugs.html).

- **B005**: Awards of 32768..65532 take an invalid message-pointer lookup; 65533, 65534 and 65535 show the words for level down, level up and MISS; this is the community EXP crash / MISS!! text bug (targets 2 and 21). Source: [create_actor_value_popup](../src/dungeon/effect/create_actor_value_popup.c).

The signed C branch begins at 32,768; the guide’s reported crash range starts at 32,767. The exact crash/text cutoff is a player report, not an emulator observation made for this page.

### Mazarr and an exhausted U-Boat

[adrando entry: Mazarr and an exhausted U-Boat](https://adrando.com/guide/bugs.html).

- **B017**: Feeding a Mazarr seed to an exhausted U-Boat restores 3 MP and queues a level-up, but its exhausted-state handler then waits on its own pending EXP owner. Source: [wait_u_boat_mp_recovery](../src/dungeon/monster/u_boat/advance_actor_action_animation.c).

### Off-screen Salamander kill softlock

[adrando entry: Off-screen Salamander kill softlock](https://adrando.com/guide/bugs.html).

- **B023**: A final-action off-screen Salamander kill worth at least 8 EXP can block its removal forever by making it the pending level-up actor. Source: [can_entity_gain_level](../src/dungeon/player/object/can_entity_gain_level.c).

A sufficient code path needs the Salamander’s last action and at least 8 EXP from its kill. The expired actor becomes the pending level-up owner while its removal waits for that owner to clear. The watchdog leaves its EXP intact and the cycle repeats.

### Oleem and an item-form Manoeva

[adrando entry: Oleem and an item-form Manoeva](https://adrando.com/guide/bugs.html).

- **B024**: Oleem on an item-form Manoeva starts two completions against one pending action, leaving -1 until the watchdog resets it. Source: [update_manoeva_stand_in_and_restore](../src/dungeon/monster/manoeva/linked_entity_state_g00259.c).

The Oleem route reserves one completion, but the pentagram and the returning Manoeva each consume one. The signed action counter reaches −1 until the watchdog clears it after 901 unchanged updates.

### Golem idle animation and Select

[adrando entry: Golem idle animation and Select](https://adrando.com/guide/bugs.html).

- **B028**: Select keeps the Golem's idle reservation and null callback armed. After watchdog recovery, Koh's movement check admits a ready familiar's tile even though this Golem cannot move away, allowing both actors onto the same tile. Source: [update_golem_idle_pose](../src/dungeon/monster/golem/update_directional_transition_state.c), [classify_adjacent_tile_height](../src/dungeon/level/tile.c), [update_golem_motion_and_facing](../src/dungeon/monster/golem/update_golem_motion_and_facing.c).

The collared Golem starts idle state 23 after 61 eligible idle updates. Completion requires nonzero input with Select clear, so Select keeps its normal callback null. After Koh leaves idle, 901 unchanged busy updates let the watchdog clear the pending count. With ordinary turn scale 0x100 and Golem scale 0x100, the movement classifier permits Koh to enter a healthy familiar's occupied tile because it expects the familiar to move away. The Golem's ready-pass wrapper instead skips its null callback, and Select still blocks idle completion. This proves a sufficient overlap route after watchdog recovery without clearing occupancy. Separate host executions check the actual button handler and the actual movement classifier; no emulator replay is claimed.

### The Strength increased talent

[adrando entry: The Strength increased talent](https://adrando.com/guide/bugs.html).

- **B010**: Collared Ashra/Arachne's Strength increased talent gives Koh none of its intended one-eighth attack bonus. Source: [count_familiars_for_strength_talent](../src/dungeon/actor/object/count_occupied_entity_slots.c).

### Salamander attacks that miss

[adrando entry: Salamander attacks that miss](https://adrando.com/guide/bugs.html).

- **B025**: A diagonally facing Salamander can waste an attack on a monster sharing its tile when either flanking side has blocking terrain. Source: [prepare_directional_attack](../src/dungeon/effect/screen/change.c).

The Salamander attacks a monster sharing its tile with distance zero. When facing diagonally beside a mapped wall above height 0x200, the attack helper can reject the corner and clear the target; the attack still spends an action.

### Gaia Shoot uses water

[adrando entry: Gaia Shoot uses water](https://adrando.com/guide/bugs.html).

- **B018**: DeoRock's Gaia Shoot passes water damage flags (0xA) instead of wind (0xC), changing affinity and the impact effect. Source: [update_warp_projectile_and_water_hits](../src/dungeon/effect/travel/warp.c).

### Barong item rarity

[adrando entry: Barong item rarity](https://adrando.com/guide/bugs.html).

- **B001**: Barong accepts the first otherwise eligible replacement regardless of the thrown item's rarity. Source: [select_random_replacement_item](../src/dungeon/monster/barong/select_random_replacement_item.c).

### EXP reward overflow

[adrando entry: EXP reward overflow](https://adrando.com/guide/bugs.html).

- **B012**: An 81590 EXP award becomes 16054 before accumulation; exactly 65536 would become zero. Source: [distribute_experience_awards](../src/dungeon/player/object/can_entity_gain_level.c).

### Stat underflow after evolution

[adrando entry: Stat underflow after evolution](https://adrando.com/guide/bugs.html).

- **B013**: A level-20 Nyuel evolved into Battnel, then lowered to level 7, can turn 1 attack into 255. Source: [lower_entity_level](../src/dungeon/player/object/can_entity_gain_level.c).

### Manoeva/Picket item duplication

[adrando entry: Manoeva/Picket item duplication](https://adrando.com/guide/bugs.html).

The community report is credited here, but its complete cause still needs verification.

Theft stores the item word at actor +0x48. The transformed actor and hidden native Manoeva have separate live pointers, while recall snapshots a separate familiar registry. Recall dispatches the transformed Picket through fade removal, not its death-time item-drop callback. A copied item word alone does not establish two usable items; the second owner and the precise reported input sequence remain unverified.

### De-curse leaves the curse effect

[adrando entry: De-curse leaves the curse effect](https://adrando.com/guide/bugs.html).

- **B014**: De-curse removes the Cursed slot and item flag but can leave Koh's reduced-luck effect active after cursed equipment. Source: [use_item_to_remove_curse](../src/dungeon/item/use_item_to_remove_curse.c).

### Lifted familiar clears the player tile

[adrando entry: Lifted familiar clears the player tile](https://adrando.com/guide/bugs.html).

- **B015**: Recalling a lifted familiar clears Koh's occupied tile, allowing another actor to enter it. Source: [store_recalled_familiar](../src/dungeon/player/store_recalled_familiar.c).
- **B015F**: When a lifted familiar stops being a frog, reattaching the replacement clears Koh's tile occupancy after its constructor set it. The turn-back itself takes a count off Koh's tile once more, although the lift had already taken the familiar off its own tile. Source: [end_actor_status_effect](../src/engine/message/end_status_effect_message.c).
- **B015T**: Feeding Tumna to an already lifted familiar restarts lift setup on Koh's shared tile, clearing Koh's occupancy. Source: [update_idle_actor_turn](../src/dungeon/actor/movement_path_g00371.c).
- **B015E**: Feeding Roche to a lifted familiar turns it into an egg and clears occupancy at Koh's tile. Source: [apply_monster_egg_reversion_item](../src/dungeon/item/apply_monster_egg_reversion_item.c).
- **B015V**: Freeing a lifted familiar clears actor occupancy at its cached sprite tile, which still names Koh's tile after the carry flag is cleared. Source: [advance_actor_removal](../src/dungeon/actor/advance_actor_removal.c).

Recall, Free, Tumna, Roche and frog expiry are mapped. Free selects removal state 2. Its phase 3 clears the carried flag; the departure effect moves world coordinates but retains the cached sprite tile on Koh. The final removal clear therefore empties Koh’s occupancy.

### Luck dodge and evasion

[adrando entry: Luck dodge and evasion](https://adrando.com/guide/bugs.html).

- **B011**: The luck-based dodge roll runs only for incapacitated targets; its zero evasion byte and ordinary luck cannot reach the 128 threshold. Source: [prepare_directional_attack](../src/dungeon/effect/screen/change.c).

### Fusion while frogged

[adrando entry: Fusion while frogged](https://adrando.com/guide/bugs.html).

- **B026**: Fusing a frogged donor leaks its native familiar resource slot; a different third species cannot be deployed while both slots stay occupied. Source: [merge_creature_abilities_and_state](../src/dungeon/actor/state/merge_creature_abilities_and_state.c).
- **B026H**: A frogged Hikewne can accept Ovum and survive a fusion that normally absorbs it. Source: [fix_monster_fusion_appearance](../src/dungeon/item/fix_monster_fusion_appearance.c).

The verified parts are Hikewne survival through the frog/Ovum restriction bypass and a leaked native sprite slot that blocks another species from being deployed. Recalling the survivor restores its own species. The additional report of a different monster receiving a parent’s appearance still needs a complete sprite-resource trace. The failed-allocation path also leaves the earlier load-completion fields untouched before the upload phase; the later constructor still requires a nonnull allocation. This is a trace point, not proof that a third species gets another sprite.

### Items and traps on regenerated floors

[adrando entry: Items and traps on regenerated floors](https://adrando.com/guide/bugs.html).

- **B019**: A special room can leave its items/traps on terrain that was regenerated into walls, corridors or void. A second way: if the corridors cannot be linked, the layout is made again, but the lists of items and traps were cleared only once, before the first try. Source: [generate_room_until_connected](../src/dungeon/level/generate.c).

### Special encounter and item records overwritten

[adrando entry: Special encounter and item records overwritten](https://adrando.com/guide/bugs.html).

- **B020**: A trap room on floor 31 can replace the reserved Beldo vision in slot 0 with a trap, preventing that vision from spawning. Source: [place_room_trap_records](../src/dungeon/level/generate.c).
- **B029**: An item room that fills every slot below the ordinary item limit suppresses Blue Collar or Healing Herb selection: ordinary population reaches its limit without calling the special selector. Guru's Pot on floor 15 and the Blue Cape on floor 20 are chosen by the same test. Source: [scatter_floor_items_in_room](../src/dungeon/level/generate.c).

Scene 17’s callback list runs room generation at index 7 and ordinary item population at index 17. Item rooms fill a low slot prefix with special selection disabled. If this covers every slot below the ordinary limit, population skips the occupied prefix and exits at its first empty slot without invoking special selection. This suppresses selection rather than overwriting a previously reserved item. Blue Collar requires floor 12 and the collar flag clear. Healing Herb requires floor 28, event bit 0xFC3 set, bit 0xFAD clear, and no category-1/index-8 item owned. Beldo’s trap-room collision is a separate mechanism.

### Invisible Salamander particles

[adrando entry: Invisible Salamander particles](https://adrando.com/guide/bugs.html).

- **B027**: The Salamander particle command is only 1x1 world units at unit scale, making the intended rising particles too small at combat camera distances. Source: [spawn_salam_particles](../src/dungeon/actor/spawn_salam_particles.c).

The sprite command has width and height 1. At unit scale the perspective renderer uses these as world-space spans, so the geometry can disappear at camera distance. The exact camera/GTE packet bounds needed to prove zero area in every case have not been established here; no off-viewport position is asserted.

### Large EXP reward text glitches

[adrando entry: Large EXP reward text glitches](https://adrando.com/guide/bugs.html).

- **B005**: Awards of 32768..65532 take an invalid message-pointer lookup; 65533, 65534 and 65535 show the words for level down, level up and MISS; this is the community EXP crash / MISS!! text bug (targets 2 and 21). Source: [create_actor_value_popup](../src/dungeon/effect/create_actor_value_popup.c).

### Moonwalking after egg heating

[adrando entry: Moonwalking after egg heating](https://adrando.com/guide/bugs.html).

- **B022**: Rotating the camera while heating an egg, canceling, then walking in the same mirrored view direction leaves Koh facing backward while moving. Source: [update_player_and_actor_turns](../src/dungeon/player/update_player_and_actor_turns.c).

### Agility without a known use

[adrando entry: Agility without a known use](https://adrando.com/guide/bugs.html).

The community report is credited here, but its complete cause still needs verification.

Byte 2 is initialized, copied, grown and lowered. The reviewed turn updater’s HP-regeneration block uses current/max HP at +0x28/+0x29 rather than byte 2. An exhaustive alias-aware consumer audit and a specified intended agility mechanic are still missing; no unused-stat defect is asserted.

## Other bugs seen while reading the code

These entries are **not on the adrando list (may be known elsewhere)**. “Likely” marks an inferred intended behavior.

### B002 — fusion truncates the MP sum before averaging

Fusion loses 128 MP from the average when the two fixed-point MP values sum to at least 256 MP; two full 128-MP creatures can produce a zero-MP result.

Source: [merge_creature_abilities_and_state](../src/dungeon/actor/state/merge_creature_abilities_and_state.c).

### B003 — an exact 256-MP food total wraps to zero

Food that brings the fixed-point MP total to exactly 256 MP empties MP instead of filling it to the creature's limit.

Source: [feed_actor_restore_mp](../src/dungeon/actor/feed_actor_restore_mp.c).

### B004 — cumulative boundaries lose floor items

A random roll on a category's cumulative endpoint selects that exhausted category, then returns category/item zero instead of an item from the next category.

Source: [select_weighted_floor_item](../src/dungeon/level/spawn.c).

### B006 — numeric popup prefixes are overwritten

Numeric format-0x50 popups from attack/defense reductions lose their stat glyph; format 0x30 likewise loses its plus sign.

Source: [create_actor_value_popup](../src/dungeon/effect/create_actor_value_popup.c).

### B007 — one XP bonus tier is unreachable

**Likely.** Every recipient below the defeated creature's level gets double the party share, including a one-level gap; the apparent 50-percent bonus tier never occurs.

Source: [distribute_experience_awards](../src/dungeon/player/object/can_entity_gain_level.c).

### B008 — positive spell affinity skips division by four

**Likely.** A single favorable elemental affinity doubles spell power before defense, while a single unfavorable affinity reduces power by about one quarter.

Source: [apply_attack_power_and_element_effects](../src/dungeon/effect/screen/change.c).

### B009 — leveling can empty a full-health Naplass's HP

A full-health Naplass can lose all HP on leveling from 53 to 54: its doubled maximum is already 255, and the one-point growth wraps current HP to zero.

Source: [raise_entity_level](../src/dungeon/player/object/can_entity_gain_level.c).

### B009A — attack byte wraps on level-up

An Arachne kept unevolved with Leva can lose all attack at level 74 to 75; a naturally evolved Ashra can fall to 1 at 68 to 69.

Source: [raise_entity_level](../src/dungeon/player/object/can_entity_gain_level.c).

### B009D — defense byte wraps on level-up

A naturally evolved Metal can drop from 255 defense to 1 on leveling 53 to 54.

Source: [raise_entity_level](../src/dungeon/player/object/can_entity_gain_level.c).

### B021 — frog species masks erase native fusion talents

Fusing two frogged familiars masks both saved talent words with the frog's zero native-talent mask. An Arachne can permanently lose its doubled-attack talent after reverting.

Source: [merge_creature_abilities_and_state](../src/dungeon/actor/state/merge_creature_abilities_and_state.c).

### Dungeon audit DB001-DB007

These entries are not on the adrando list (may be known elsewhere). IDs identify comment sites;
DB003-DB006 share one return-value defect. DB001 and DB007 occur in the same food path.

- **DB001 — low-MP creatures eat recovery food without recovering MP.** When a creature with
  nonzero MP below 64 reaches category-12, subtype-6 food, the selector deletes the item but
  writes the original fixed-point MP value back unchanged. For example, 1 MP stays 1 MP;
  the ordinary feeding path adds up to 10 MP for that food.
  Source: [select_creature_action_and_target](../src/dungeon/actor/select_creature_action_and_target.c).
- **DB002 — a level-99 user blocks the area level-up item.** The actor-list loop tests the
  original user's level instead of each recipient's level. With Koh at 99, otherwise eligible
  lower-level actors receive no level, and the item is still consumed.
  Source: [use_item_to_level_up_enemies](../src/dungeon/item/use_item_to_level_up_enemies.c).
- **DB003-DB006 — four status items test a slot index as a Boolean.** Inserting a status in
  slot 0 succeeds without the associated feedback. A rejected insertion returns -1 and
  produces that feedback despite no change. Poison, slow, MP-drain-stop, and enrage handlers
  have this error; the slow handler also reverses its sound feedback in these cases.
  Sources: [use_item_to_apply_poison](../src/dungeon/item/use_item_to_apply_poison.c),
  [use_item_to_apply_slow](../src/dungeon/item/use_item_to_apply_slow.c),
  [use_item_to_stop_magic_drain](../src/dungeon/item/use_item_to_stop_magic_drain.c),
  [use_item_to_enrage_actor](../src/dungeon/item/use_item_to_enrage_actor.c).
- **DB007 — creature-eaten food leaves its tile marked as holding an item.** When the food is
  not the player's selected floor entry, the generic clear helper deletes its record without
  clearing tile flag `0x800`. The floor-item placement search then rejects the empty tile
  and moves a subsequent drop to a neighboring tile.
  Source: [select_creature_action_and_target](../src/dungeon/actor/select_creature_action_and_target.c).

### Dungeon spell feedback DB008-DB013

These entries are not on the adrando list (may be known elsewhere). They are six more
sites of the slot-index return-value defect described in DB003-DB006.

- **DB008-DB010 — successful spells can report no effect.** With three status slots
  occupied, inserting into free slot 0 applies the status but prints the no-effect
  message if the target belongs to Koh's party. Updating an existing status in slot 0 does the same.
  With all four slots holding IDs 2, 3, 5 and 6, insertion of status 18, 19 or 20 fails and
  instead prints the success message. Insertion into slot 3 reports success normally.
  Sources: [try_apply_fire_protect_status](../src/dungeon/effect/particle/view_parameter_transition.c),
  [apply_water_protect_status](../src/dungeon/effect/particle/project_textured_quad_or_callback.c),
  [try_apply_wind_protection](../src/dungeon/effect/mesh/transform_and_queue_mesh_primitives.c).
- **DB011-DB013 — three more spells suppress success and announce rejected statuses.**
  The handlers for status IDs 21, 22 and 23 also treat the returned slot index as a
  Boolean: success in slot 0 loses its message, and rejected insertion returns -1
  and announces success. The status operation itself still follows the allocator's result.
  Sources: [try_apply_fire_mirror_status](../src/dungeon/effect/travel/tint_and_advance_effect.c),
  [apply_timed_status_to_target](../src/dungeon/effect/sprite/create_radial_effect_from_source.c),
  [try_apply_wind_mirror_status](../src/dungeon/effect/shade/apply_conditional_target_effect.c).

### Dungeon audit DB014

- **DB014 — Manoeva writes before the familiar slots.** When the linked actor is absent
  from all four slots, the lookup returns -1. The transfer uses that index for both
  stores. The new actor pointer overwrites the player's attack spell fields and the
  second store clears the word immediately before the alternate menu slots.
  See [update_manoeva_stand_in_and_restore](../src/dungeon/monster/manoeva/linked_entity_state_g00259.c) and
  [find_player_familiar_slot](../src/dungeon/item/find_linked_object_slot_index.c).

## Found while the names were settled

These entries are not on the adrando list (may be known elsewhere). "Likely" marks an inferred intention.
The number B049 is not used.

### In the tower

#### B030: an odd number of hit points changes a healing spell

**SEEN** for DeaForth, **READ** for the others. **Likely** a mistake. Five healing routines give a bonus when a certain
bit of the target's current HP is set. DeaForth heals twice as much when the HP are odd: in the PC build the same cast gave
20 points at 7 or 9 HP and 10 points at 8 or 10 HP. DeoHeal adds a quarter for bit 4 (12 HP, but not 11), DeHeal an eighth
for bit 2, and two more spells add half for odd HP. The bits 1, 2 and 4 are also the marks of the three elements, so the
element of the target was probably meant.

Sources: [apply_random_hp_gain](../src/dungeon/effect/travel/cycle_seven_color_fade.c),
[apply_random_wind_hp_gain](../src/dungeon/effect/mesh/follow_brighten.c),
[apply_large_random_water_hp_gain](../src/dungeon/effect/travel/update_rotating_fading_effect.c),
[apply_large_random_wind_hp_gain](../src/dungeon/effect/shade/apply_random_value_gain.c),
[apply_small_random_fire_hp_gain](../src/dungeon/effect/sprite/create_coordinate_sprite_effect.c).

#### B031: the shaking of the picture does not fade

**SEEN.** The picture shakes at full strength to the last moment and then stops dead. The strength is stored as a number
with 16 binary places, but the loss per update is worked out without them. A shake of strength 24 for 12 updates loses
about 0.00003 an update instead of 2. A den trap shows it well.

Sources: [start_camera_shake](../src/engine/resource/advance_timed_entity_motion.c),
[apply_camera_shake](../src/engine/resource/advance_timed_entity_motion.c).

#### B032: two Wind Crystals replace one on floor 40

**SEEN.** After the ending, floor 40 drops a new Wind Crystal when Koh has none. The count of 64 updates starts when no
crystal is in the bag, in the hands or on the floor, and nothing stops it again. If the crystal was used up, two new
ones fall. If it was only thrown or put down, one falls as well. It works every time, but never gives more than two at once.

Source: [animate_and_schedule_dungeon_spawn](../src/dungeon/actor/animation/animate_and_schedule_dungeon_spawn.c).

#### B033: an evolved familiar keeps looking at the camera

**SEEN.** Before it changes, the familiar turns to the camera. The last step should turn the new monster back, but the
loading routine never reports that it is done, so that step is not reached. The new monster looks at the camera
until it acts.

Source: [load_and_replace_actor](../src/dungeon/actor/entity_spawn_load.c).

#### B034: a confused frog leaps one way and hits another

**SEEN.** Koh is a frog and confused, and attacks. The direction is rolled twice: first for the aim, then again for the
leap. If the first roll keeps the aim on a monster and the second does not, the frog leaps another way and the monster
can still lose hit points. That is 7 of 64 attacks by the code; 4 of 40 were counted. Mostly the first roll already
turns the aim away, and nothing is hit.

Sources: [begin_actor_attack](../src/dungeon/actor/begin_actor_attack.c),
[prepare_directional_attack](../src/dungeon/effect/screen/change.c),
[update_player_frog_attack](../src/dungeon/actor/motion/update_airborne_actor_motion.c).

#### B035: a frog's other ailments last one count longer

**SEEN** for poison that ends together with the frog form, **READ** for the rest.
When the frog form of a familiar ends, the familiar gets a new body in the middle of the count of its
ailments. The rest is then counted on the old body, which is thrown away. An ailment caught after the frog form as a rule lasts
one count longer. If both would end in the same count, the ailment caught second is ended twice: the message
that the poison is gone came with the end of the frog form and again one turn later, and that turn cost one more hit point.

Sources: [advance_status_timers](../src/dungeon/actor/ability_eligibility.c),
[end_actor_status_effect](../src/engine/message/end_status_effect_message.c).

#### B036: a sleeping Kid falls asleep again

**SEEN.** Kid has separate pictures for falling asleep, sleeping and waking. The test "does it already lie there?" asks
for the waking pictures instead of the sleeping ones. When a sleeping Kid comes back to its normal routine, for
example after a hit that does not wake it, it plays the falling asleep again.

Source: [update_kid_behavior](../src/dungeon/monster/kid/update_kid_behavior.c).

#### B037: the edge of the floor lags behind after a random warp

**READ.** The game keeps four corners of the visible part of the floor. After a warp all four should jump to the new
place. Only the first one does; the other three move half of the way in each update. Some cells at the edge can be
missing for a few pictures.

Source: [render_map_cell_mesh](../src/dungeon/effect/mesh/render_map_cell_mesh.c).

#### B038: three spells do not look as planned

**SEEN**: the light of Fire Shoot was watched, the other two were measured in the colour values.

- **Neabrid:** when the spell hits, the sparks of the burst flash blue before they go out. Blue fades twice as fast as
  red and green and has no lower limit, so it runs below zero and starts again near full strength for five updates.
  The trail of the same spell uses the same routine without this fault, because its sparks begin with much more blue.
  Source: [advance_delayed_fading_sprite](../src/dungeon/effect/particle/advance_delayed_fading_sprite.c).
- **Fire Shoot:** the first light should fly outward and turn for 16 updates before it comes to Koh. It stands still. Its
  step is put into the upper half of a word, and the rotation reads only the lower half.
  Sources: [build_offset_transform](../src/dungeon/effect/sprite/build_offset_transform.c),
  [update_following_color_blend_effect](../src/dungeon/effect/sprite/update_following_color_blend_effect.c).
- **Wind Cutter:** the swing leaves three strips of light. The first one gets no colours. It is black and is added to the
  picture, so it cannot be seen.
  Source: [update_wind_cutter_spell](../src/dungeon/effect/particle/draw_linked_effect_chain.c).

### In town

#### B039: one coin of the casino wheel can pay twice

**SEEN.** Touch a coin in the very last update before it starts to blink. The touch pays and marks the coin as taken, but
the timer runs out in the same update and writes the next state over that mark. If Koh still touches the coin, the next update pays again. In the PC build a
coin of 1,000 G paid 2,000 G. The window is one update, so by hand it is luck. The last update of the bouncing has the same
fault (read).

Source: [update_bouncing_pickup](../src/town/minigame/update_bouncing_pickup.c).

#### B040: a race ticket can win although it was given back

**SEEN.** At the choice of the number of tickets press Cross and Circle in the same update. Cross sets the prize, and
Circle, which is tested next, returns the money. The prize stays set. If the pair wins, it is paid: 10
tickets that cost nothing brought 2,000 G in the PC build. If another pair wins, nothing is lost (read).

Source: [update_race_track_bet_menu](../src/town/minigame/update_keima_selection_menu.c).

#### B041: the last mark in a shop cannot be taken back

**SEEN.** Koh may carry 20 things, and for things that go into the bag the shop accepts a mark only while carried and marked goods together are fewer than
20. The same test runs when Cross should take a mark away. With 19 things in the bag and one marked, the shop
answers that the bag is full. Paying or leaving with Circle still works.

Sources: [confirm_selected_entry](../src/town/shop/confirm_selected_entry.c),
[has_room_for_shop_item](../src/town/shop/check_entry_limit_or_combined_value.c).

#### B042: clearing the furniture also removes what is on the same bill

**SEEN.** The goods of a bill are handled in the order of the list, and the removal stands last. Furniture bought together
with it is paid for and removed at once. A bed and a canopy were lost that way. The shop sells them again.

Source: [process_flagged_goods_entries](../src/town/scene/general_store/flagged_entry_actions_g00711.c).

#### B043: the town camera turns a whole circle back

**SEEN.** Turn the view once round with R1 until it is straight again, then walk north to the tower. On the narrow way the
picture turns round Koh once. The angle is brought back at half a turn for L1, but for R1 only past a whole turn; after one turn with R1 it stands at
minus one turn, and the way to the tower counts it back to zero in small steps. By the code every R1 turn of more
than half a circle and up to a whole one goes the long way back (read).

Source: [update_player_camera_turn_and_sprite](../src/town/player/initialize_scene_for_mode.c).

#### B044: the slot machine is deaf while Up is held

**SEEN.** With less than 100 G left and room for another coin, hold Up. After a short delay the cursor sound comes in every update, and
then neither Cross nor Circle works until Up is let go. The sound is played before the purse is tested, and the refusal
leaves the routine before the other buttons are read.

Source: [process_slot_machine_state](../src/town/minigame/state/process_slot_machine_state.c).

#### B045: a faster mole game can make one mole late

**SEEN.** A mole comes when the timer divides evenly by the interval. If the interval drops from 42 to 41 while the timer
stands at 42, that moment is missed and the next one is 82. One gap measured there was 82 updates between gaps of 42 and
41.

Source: [update_mole_game_controller](../src/town/minigame/object/update_spawn_controller.c).

#### B046: a weak spin of the snowball works better to one side

**SEEN**; to the side without effect only the third step was watched, the first two are read. The spin is set in steps of 4
and divided by 16 when the ball rolls. The division rounds down, also below zero. So the three weakest spins to one side
do nothing, and the same three to the other side bend the ball a little, about 3.6 degrees over the whole roll.

Sources: [update_snowball_minigame_actor](../src/town/minigame/update_snowball_minigame_actor.c),
[update_snowball_minigame](../src/town/minigame/update_collection_cutscene_step.c).

#### B047: a throw in the moment of landing is lost

**SEEN**, with the fall started by a command and not from a real ledge. Carry something off a ledge and press Cross in the
update in which Koh lands. The throw is started, but the landing, which is handled later in the same routine, sets the
carrying again. The thing stays in Koh's hands. One update earlier or later the throw works.

Source: [update_actor_movement_with_radial_effects](../src/town/player/update_actor_movement_with_radial_effects.c).

#### B048: after a throw in the air Koh lands without a sound

**READ.** It may be meant. The other landings that the player steers play a sound and most raise dust. The one after a throw in the air
does neither.

Source: [update_airborne_object_until_ground](../src/town/player/object/update_airborne_object_until_ground.c).

#### B050: two sets of lights ignore their size

**READ.** The lights at the tower door are created at two thirds of the normal size, and the light at the angel at one and
a half. The routine that draws them never reads the size, so all of them appear at the normal one.

Sources: [create_shaded_primitive_object](../src/town/menu/object/create_shaded_primitive_object.c),
[create_gray_sprite_following_owner](../src/town/person/object/initialize_object_resources_g01178.c),
[draw_sprites_with_dimmed_copies](../src/engine/object/draw_sprites_with_dimmed_copies.c).

#### B051: two moving backgrounds are not seamless

**SEEN.**

- **At the angel who asks for the name in every new game:** two layers of light move and start again after a while. The
  sky slowly gets brighter, and at that point it gets darker at one stroke, by 10 to 13 of 255 steps. It happens every
  112 updates in one layer and about every 50 in the other.
  Sources: [project_visible_textured_strips](../src/town/map/textured_resource_strips_g00571.c),
  [advance_animation_phase_and_frame](../src/town/menu/animation/advance_animation_phase_and_frame.c).
- **The dark green ground outside a room in town:** the moving pattern should climb 64 rows over a cell. For every position
  but the first the numbers run 193 rows the other way, so the pattern is squeezed to about a third and upside down (that
  it is upside down is only read). Once in a round of 128 updates, about four seconds in town, it has its proper shape for a moment.
  The pattern is faint and hard to make out.
  Source: [draw_empty_map_cell_quads](../src/town/map/shaded_tile_rendering_g00594.c).

#### B052: in the race a bump moves only Koh

**READ.** It may be meant. When two other runners touch, both are pushed. When Koh touches a runner, only Koh is pushed,
because the loop ends before the push of the partner. It also ends before the other runners are tested against Koh in that update.

Source: [update_race_track_minigame](../src/town/minigame/update_keima_minigame.c).

#### B057: a slow bump in the race pushes Koh the wrong way

**SEEN.** When a runner touches Koh, Koh should be pushed aside. If Koh hardly moves, the game makes up a speed from the
direction in which Koh looks and works out the push from it. It takes cosine for x and sine for y, but Koh's own
movement uses them the other way round. So Koh, standing on the track, jerks forward and back instead. The made-up speed
is also written into Koh's own, so Koh slides a little to the side. From 4 units per update on, the push is right.

Sources: [update_race_track_minigame](../src/town/minigame/update_keima_minigame.c),
[update_player_minigame_motion](../src/town/map/motion/update_player_minigame_motion.c).

### Films and memory card

#### B053: a held button skips a story film

**SEEN** in an emulator that ran the original code, with the film of floor 40. A story film asks for a new press of a
button. The buttons "of the picture before" start as "none", so a button that was held already counts as new in the
first picture. The sound fades out and the film ends within about ten pictures: with Cross held from before it ended after picture 11,
without a button it ran to picture 81. The films at the start of the game accept a held button on purpose.

Source: [play_movie_stream](../src/ovmovie/game_movie_playback_g01063.c).

#### B054: Circle and Cross together still copy a save

**SEEN.** On the screen that asks where to copy a save, Circle sets the way back, but the routine goes on and tests Cross.
If both are pressed in the same update, the chosen slot is empty and the card has room, the copy is made. Nothing is lost by it.

Source: [card_boot_update_copy_destination_selection](../src/frontend/libcard/card_boot_update_copy_destination_selection.c).

#### B055: two card errors are not reported correctly

**READ.** Both need an error of the card at one exact moment.

- **Deleting:** the slot is marked as empty without a look at the result. After a failed deletion the menu treats the slot as
  empty until the card is read again, although the save is still there.
  Source: [card_boot_erase_slot_file](../src/frontend/libcard/card_boot_erase_slot_file.c).
- **Saving:** a save is written under a temporary name and then renamed. The result of the renaming is not looked at, so the
  game reports a good save even if the last step failed.
  Source: [card_boot_write_save_via_temporary_path](../src/frontend/card/save_file_updates_g00378.c).

#### B056: the number of tower visits differs from the 1000th on

**READ.** In the list of saves the number has room for four digits. The details of the same save stop at 999.

Sources: [card_boot_format_occupied_slot_window](../src/frontend/libcard/occupied_slot_window_g00386.c),
[card_boot_format_saved_slot_details](../src/frontend/libcard/card_boot_format_saved_slot_details.c).

### Faults that nobody notices

**READ**, unless marked. These do nothing that a player can point at, but each shows a typical slip.

- **A random number below 1 is always 0.** The Aura Bike should raise extra dust when it speeds up or turns. The number of dust
  clouds is a random number below 1, so there are none.
  Source: [update_camera_steered_bicycle](../src/town/player/effect/initialize_effect_and_adjust_value_g01140.c).
- **A test that cannot be true.** In the same routine a second brake asks for "Circle without Triangle" inside the part for
  "Triangle is held".
- **A value that is filled in and never read.** The landing dust in town is given an upward pull that its routine ignores.
  Source: [spawn_person_offset_effect](../src/town/person/spawn_person_offset_effect.c).
- **One of three values forgotten.** After its wobble the fallen bookshelf gets two of its three scales back. The third
  stays at 0.96. Source: [update_three_axis_scale_effect](../src/town/menu/effect/update_three_axis_scale_effect.c).
- **Two table sizes mixed up.** Lodown wipes the picture with 48 columns and 44 rows in random order. In the last three
  updates six rows are read from behind the row table.
  Source: [update_shuffled_rect_clear_effect](../src/dungeon/effect/motion/raise_position_toward_height.c).
- **A ring that starts one step late.** In the second band of the DeaForth light the first of eight pieces has no width at its
  outer edge, and the last one is twice as wide.
  Source: [draw_two_radial_effect_bands](../src/dungeon/effect/travel/cycle_seven_color_fade.c).
- **Once becomes thirty times.** After a win at the wheel a routine should put Koh back to standing once. Its counter
  falls below zero again in every update, so it does this until a wait of 30 updates is over: 30 times with the
  smallest stake, fewer times with a larger one. The older wheel in the unused town games does it once.
  Sources: [update_wheel_betting_round](../src/town/minigame/effect/update_betting_effect.c),
  [old_wheel_update_controller](../src/town/old_minigame/old_wheel_update_controller.c).
- **Counted out twice.** A wild monster that turns back from a frog is taken off the number of monsters on the floor,
  though it is still there (**SEEN**: 9 before, 8 after, all monsters alive). For a familiar under an enemy's control
  the end of the frog form is booked on the wrong side of its tile.
  Sources: [detach_record_and_update_slot_state](../src/dungeon/player/object/can_entity_gain_level.c),
  [end_actor_status_effect](../src/engine/message/end_status_effect_message.c).
- **The wrong neighbour is asked.** On floor 31, before the scene with Beldo, the game looks for a starting place whose
  neighbours to the north-east, east and south-east are not blocked and at most one step higher or lower. It counts these directions -1, 0 and 1. The question
  "is this tile blocked" forgets to turn -1 into 7, reads a number in front of the table and asks the tile to the south
  instead of the one to the north-east. The question about the height looks at the right tile. At worst Koh starts beside a
  blocked tile of about the same height; this was not seen in play.
  Sources: [initialize_dungeon_player_and_camera](../src/dungeon/level/setup.c),
  [get_offset_map_cell_value_and_flags](../src/dungeon/level/tile.c).

#### B058: reads (and one write) through empty pointers

**SEEN** in the PC build, which reports every such access. A player notices none of them. In the places of this table the game
follows an empty pointer, so it reads or writes at the very start of the console's memory. The console does not stop there. That memory
belongs to its kernel and always holds the same few values. The column "on a console" follows the published memory map
(the first word is 3, the word at 0x64 is 0). We have not measured it on a console.

| Routine | Address | When | On a console |
|---|---|---|---|
| [equip_or_remove_weapon](../src/dungeon/player/equipment_status_g00319.c) | 1 | a weapon is taken off | reads 0, "not a wand": nothing wrong |
| [get_weapon_spell_id, resolve_spell_effect_resource_id](../src/dungeon/actor/spell_resource_ids_g01008.c) | 1 | a finger spell is cast without a weapon | reads 0, which happens to mean "bare hand": nothing wrong |
| [use_item_to_increase_ball_charges](../src/dungeon/item/use_item_to_increase_ball_charges.c) | 1 | the item is used and no second item is chosen | reads 0, "not a ball": nothing wrong |
| [count_carried_items](../src/dungeon/system/util.c) | 0 | items are counted; once for each empty place in the bag | reads 3, which is no item: nothing wrong |
| [retire_effect_when_owner_or_value_ends](../src/dungeon/effect/screen/menu.c) | 0 | an item is dropped, thrown, used or held up | reads 3: the shadow of the item stays, as it should. With a 0 there the shadow would vanish at once |
| [place_at_owner_sprite_offset](../src/town/person/position/place_at_owner_sprite_offset.c) | 3 | in town, the owner of an attached sprite has no picture yet | reads 0: no offset |
| [town_map_mod_yorozu_item](../src/town/map/town_map_mod_yorozu_item.c) | 0, 2 | Koh's home is set up, and one of the goods is of a kind that has no place of its own there | reads 3 and 0 and takes them for the place |
| [emit_particles_then_expire](../src/dungeon/effect/shade/emit_particles_until_expired.c) | 0x13 | coloured dust rises after an item for level, attack, defence, luck, speed or genus is used; no creature is noted as its source | not known; it changes only the height at which the dust starts |
| [select_creature_action_and_target](../src/dungeon/actor/select_creature_action_and_target.c) | 0x13 | a Baloon chooses its action with nobody in front of it | not known; with a 0 it may use its special on nobody |
| [end_selfi_scene_and_relink_familiars](../src/dungeon/monster/ghosh/teardown_boss_secondary_state.c) | 0x66 | **write**: the scripted scene with Selfi and Ghosh ends; why the pointer is empty then is not known | clears a bit that is already 0 |

More places can do the same by the code. They were read, not watched:

- [count_entries_matching_first](../src/engine/menu/category_sort.c), used when items are sorted, looks at address 1 when it
  comes to the end of the list. The 0 there is no kind of item, so the count ends where it should.
- [initialize_menu_pair](../src/dungeon/menu/cache_menu_pair.c), at the start of an item menu, looks at address 1 when nothing
  lies on the tile and nothing is in Koh's hands. The 0 means "no item", so no extra page is added.
- Several routines make an object and, when there was no room for it, still go on with an
  empty pointer later. The [title menu](../src/frontend/settings/create_settings_controller.c), the
  [gym](../src/town/minigame/update_gym_minigame.c) and the [snowball game](../src/town/minigame/initialize_snowball_minigame.c)
  are examples. Whether the room ever runs out there is not known.

The shadow is the clearest example of the luck in this: with a 0 at address 0, a PC build drew thrown and held items without one.

An emulator with a free kernel in place of the original one differs. Before a yes-or-no question in the tower, for example
about an elevator, the game looks for the end of its text with a kernel routine. The original returns the end of the text
(by its published description). The free one returns an empty pointer, and the game writes the last 11 bytes of the question
to address 0. From then on the byte at address 1 is 2, and a finger spell without a weapon is treated as if Koh had one.
Memory recordings show both halves: the question without its last bytes, and those bytes at address 0. This comes from the
free kernel, not from the game. Source: [dispatch_two_choice_message_with_suffix](../src/engine/message/message_commands.c).

## Find the bugs in the source

In the source a comment that starts with `BUG:` stands beside many of the places where the original game goes wrong.
Most of the entries from B030 on have no such comment yet. The comments do not carry the numbers of this page; the
links above lead to the files. Some comments describe small faults that have no entry here. List the comments with:

```sh
rg --max-filesize 4M 'BUG:' src/dungeon src/town src/engine src/frontend include
```

Two reports of players have no confirmed cause, so no comment marks them:

| Entry | Missing evidence |
| --- | --- |
| Manoeva/Picket item duplication | Second usable item owner and precise input sequence remain unverified. No symbol is asserted as its complete cause. |
| Agility without a known use | Exhaustive alias-aware consumer audit and intended mechanic are missing. No unused-stat defect is asserted. |
