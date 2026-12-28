#include "dungeon/player/familiar_record.h"
#include "dungeon/player.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "shared/monster_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "engine/entity.h"
#include "dungeon/player/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/object.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "slus.h"
#include "dungeon/item.h"
struct Entity;

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor.h"

/* Which of one creature's three ability slots the merge has already taken. */
typedef struct AbilitySeenRow {
    u8 seen[3];
} AbilitySeenRow;

/* Merges two creatures' abilities and state, optionally copying the result and removing the donor. */
ActorRecord *merge_creature_abilities_and_state(ActorRecord *first, ActorRecord *second, ActorRecord *destination) {
    AbilitySeenRow used[2]; /* ability slots already merged: the result's, then the donor's */
    ActorAbility merged[3];
    u16 merged_element;
    u16 ability_limit;
    s32 element_mask;
    u8 *clear_donor_seen;
    u8 *clear_result_seen;
    ActorAbility *clear_abilities;
    ActorAbility *abilities;
    AbilitySeenRow *seen_rows;
    u8 *seen;
    s16 result_primary;
    s16 donor_primary;
    ActorAbility *merge_out;
    s16 result_match;
    s16 other_match;
    s16 ability_count;
    s16 source_side;
    s16 next_clear;
    s32 donor_traits;
    s32 clear_shifted;
    s32 clear_slot;
    s32 ability_index;
    s16 slot_index;
    s32 owner_action;
    s32 scan_index;
    ActorAbility *matched_output;
    ActorAbility *merged_entry;
    SpriteFrameState *donor_position;
    ActorAbility *fallback_output;
    DungeonItemEntry *donor_runtime;
    ActorAbility *clear_entry;
    ActorRecord *source;
    ActorRecord *other;
    ActorRecord *result;
    ActorRecord *donor;

    ability_limit = 2;
    result = choose_fusion_form_and_element(first, second, &merged_element);
    if (result == 0) {
        return 0;
    }
    if (destination != 0) {
        copy_entity_record(destination, &result->creature);
        if (first == result) {
            first = destination;
            result = first;
        } else {
            second = destination;
            result = second;
        }
    }
    donor = second;
    if (first != result) {
        donor = first;
    }
    ability_count = 2;
    clear_abilities = merged;
    clear_result_seen = used[0].seen;
    clear_donor_seen = used[1].seen;
    clear_shifted = result->creature.property_flags & ~ACTOR_ELEMENT_MASK;
    result->creature.property_flags = clear_shifted;
    element_mask = merged_element;
    clear_shifted |= element_mask;
    result->creature.property_flags = clear_shifted;
    do {
        clear_shifted = ability_count << 0x10;
        next_clear = ability_count - 1;
        ability_count = next_clear;
        clear_slot = clear_shifted >> 0x10;
        clear_entry = &clear_abilities[clear_slot];
        clear_entry->id = 0;
        clear_entry->stored_level = 0;
        clear_donor_seen[clear_slot] = 0;
        clear_result_seen[clear_slot] = 0;
    } while (next_clear >= 0);
    ability_count = 0;
    result_primary = find_actor_slot_by_initial_ability_group(result);
    if (result_primary >= 0) {
        used[0].seen[result_primary] = 1;
        element_mask = find_ability_slot_by_group(donor, result->creature.abilities[result_primary].id);
        if (element_mask >= 0) {
            used[1].seen[element_mask] = 1;
        }
        if (element_mask >= 0 &&
            result->creature.abilities[result_primary].stored_level < donor->creature.abilities[element_mask].stored_level) {
            merged[ability_count].id = donor->creature.abilities[element_mask].id;
            merged[ability_count].stored_level = donor->creature.abilities[element_mask].stored_level;
        } else {
            merged[ability_count].id = result->creature.abilities[result_primary].id;
            merged[ability_count].stored_level = result->creature.abilities[result_primary].stored_level;
        }
        ability_count += 1;
    }
    donor_primary = find_actor_slot_by_initial_ability_group(donor);
    if (donor_primary >= 0) {
        if (used[1].seen[donor_primary] == 0) {
            result_match = find_ability_slot_by_group(result, donor->creature.abilities[donor_primary].id);
            if (result_match >= 0) {
                used[0].seen[result_match] = 1;
            }
            used[1].seen[donor_primary] = 1;
            if (result_match >= 0 &&
                donor->creature.abilities[donor_primary].stored_level
                    < result->creature.abilities[result_match].stored_level) {
                merged[ability_count].id = result->creature.abilities[result_match].id;
                merged[ability_count].stored_level = result->creature.abilities[result_match].stored_level;
            } else {
                merged[ability_count].id = donor->creature.abilities[donor_primary].id;
                merged[ability_count].stored_level = donor->creature.abilities[donor_primary].stored_level;
            }
            ability_count += 1;
        }
    }
    if (result->creature.abilities[2].id != 0 || donor->creature.abilities[2].id != 0) {
        ability_limit = 3;
    }
    source_side = 0;
    scan_index = 0;
    seen_rows = used;
    merge_out = merged;
    for (; scan_index < 6; scan_index++) {
        if (ability_count >= ability_limit) {
            break;
        }
        source = source_side == 0 ? result : donor;
        ability_index = scan_index >> 1;
        if (source->creature.abilities[ability_index].id != 0
            && seen_rows[source_side].seen[ability_index] == 0) {
            other = source_side != 0 ? result : donor;
            other_match = find_ability_slot_by_group(other,
                (source_side == 0 ? result : donor)->creature.abilities[ability_index].id);
            if (other_match >= 0) {
                seen = source_side == 0 ? used[1].seen : seen_rows[0].seen;
                seen[other_match] = 1;
            }
            if (other_match >= 0 && (source_side == 0 ? result : donor)->creature.abilities[scan_index >> 1].stored_level
                    < (source_side != 0 ? result : donor)->creature.abilities[other_match].stored_level) {
                matched_output = &merge_out[ability_count];
                matched_output->id = (source_side != 0 ? result : donor)->creature.abilities[other_match].id;
                matched_output->stored_level = (source_side != 0 ? result : donor)->creature.abilities[other_match].stored_level;
            } else {
                fallback_output = &merge_out[ability_count];
                fallback_output->id = (source_side == 0 ? result : donor)->creature.abilities[scan_index >> 1].id;
                fallback_output->stored_level = (source_side == 0 ? result : donor)->creature.abilities[scan_index >> 1].stored_level;
            }
            merged_entry = &merge_out[ability_count];
            if (merged_entry->id == 0x2E) {
                merged_entry->id = 0;
                merged_entry->stored_level = 0;
            }
            ability_count += 1;
            seen_rows[source_side].seen[scan_index >> 1] = 1;
        }
        source_side ^= 1;
    }
    if (ability_count == 0) {
        merged[0].id = species_default_ability[result->creature.species];
        merged[0].stored_level = 1;
    }
    abilities = merged;
    for (scan_index = 2; scan_index >= 0; scan_index--) {
        if (abilities[scan_index].id != 0) {
            if (!(spell_definitions[abilities[scan_index].id].element_flags & 7 & result->creature.property_flags)) {
                if (result->creature.property_flags & ACTOR_ELEMENT_FIRE) {
                    abilities[scan_index].id = (abilities[scan_index].id - 1) / 3 * 3 + 1;
                } else if (result->creature.property_flags & ACTOR_ELEMENT_WATER) {
                    abilities[scan_index].id = (abilities[scan_index].id - 1) / 3 * 3 + 2;
                } else if (result->creature.property_flags & ACTOR_ELEMENT_WIND) {
                    abilities[scan_index].id = (abilities[scan_index].id - 1) / 3 * 3 + 3;
                }
            }
        }
        result->creature.abilities[scan_index].id = abilities[scan_index].id;
        result->creature.abilities[scan_index].stored_level = abilities[scan_index].stored_level;
    }
    /*
     * BUG: frogged participants still carry their original talents, but both masks use frog species
     * 0x2E, whose native talents are zero. Fusion erases those talents; use the saved original species.
     */
    donor_traits = monster_native_trait_masks[donor->creature.species] & donor->creature.talent_flags;
    result->creature.talent_flags = (result->creature.talent_flags & monster_native_trait_masks[result->creature.species]) | donor_traits;
    apply_entity_effects(&result->creature);
    /*
     * BUG: the MP sum is truncated to 16 bits before halving. A sum of 256 MP or more loses 128 MP from
     * the average; the sum should be halved before narrowing.
     */
    /* BYTES: The 8.8 MP value is read and written as one halfword; the two byte members change the code. */
    *(u16 *)&result->creature.mp_fraction = (u16)(*(u16 *)&result->creature.mp_fraction + *(u16 *)&donor->creature.mp_fraction) >> 1;
    if (result->creature.max_mp < result->creature.mp) {
        result->creature.mp = result->creature.max_mp;
    }
    result->creature.mp_fraction = 0xFF;
    if (result->creature.mp != 0) {
        result->creature.state_flags &= ~ACTOR_MP_EMPTY;
    }
    if (destination == 0) {
        set_monster_sprite_clut_by_class(result);
    }
    if ((result->creature.carried_item.kind != 0) && !(result->creature.carried_item.flags & ITEM_IN_USE)) {
        CLEAR_ITEM_ENTRY(&result->creature.carried_item);
    }
    owner_action = 0;
    if (result->creature.town_monster_slot < TOWN_MONSTER_COUNT) {
        owner_action = (donor->creature.town_monster_slot < TOWN_MONSTER_COUNT) * 2;
    } else {
        if (donor->creature.town_monster_slot < TOWN_MONSTER_COUNT) {
            result->creature.town_monster_slot = donor->creature.town_monster_slot;
            result->creature.taken_from_hut = 1;
            owner_action = 1;
        }
    }
    if (destination == 0) {
        mark_linked_manoevas_to_leave(donor);
        /*
         * BUG: A frogged donor has species 0x2E, but its familiar sprite slot is keyed by its saved native
         * species. Releasing 0x2E leaks that slot and can prevent deployment of another species.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        decrement_monster_entry_count(donor->creature.species, MONSTER_SLOT_FAMILIAR);
        slot_index = find_player_familiar_slot(donor);
        donor_runtime = ((PlayerRecord *)primary_actor_record)->familiar_items[slot_index];
        donor_position = NODE_HEADER(donor)->sprite;
        update_map_cell_flags_with_item_limit(donor_position->tile_x, donor_position->tile_y,
                                              donor->creature.state_flags & ACTOR_PLAYER_SIDE ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(donor);
        if (owner_action == 1) {
            GAME_STATE->town_monster_entries[donor->creature.town_monster_slot].subtype = result->creature.species;
            donor->creature.town_monster_slot = 0xFF;
        } else if (owner_action == 2) {
            CLEAR_ITEM_ENTRY(&GAME_STATE->town_monster_entries[donor->creature.town_monster_slot]);
        }
        slot_index = find_player_familiar_slot(donor);
        ((PlayerRecord *)primary_actor_record)->familiar_items[slot_index] = 0;
        zero_words(&familiar_record_storage[donor_runtime->flags & FAMILIAR_RECORD_MASK], 0x23);
        familiar_record_slots[donor_runtime->flags & FAMILIAR_RECORD_MASK] = 0;
        clear_item_slot(donor_runtime);
        if ((result->creature.talent_flags & TALENT_KEEPS_APPEARANCE) && result->creature.species != MONSTER_KEWNE && result->creature.species != MONSTER_KEWNE_FIRST_VISIT) {
            result->creature.talent_flags &= ~TALENT_KEEPS_APPEARANCE;
        }
        NODE_MARK_REMOVE(donor);
    }
    return result;
}

