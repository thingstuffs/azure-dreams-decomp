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


void copy_entity_record();
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor.h"

/* Merges two creatures' abilities and state, optionally copying the result and removing the donor. */
ActorRecord *merge_creature_abilities_and_state(ActorRecord *first, ActorRecord *second, ActorRecord *destination) {
    u8 used[2][3]; /* ability slots already merged: the result's, then the donor's */
    ActorAbility merged[3];
    u16 merged_element;
    u16 ability_limit;
    s32 element_mask;
    u8 *clear_donor_seen;
    u8 *clear_result_seen;
    ActorAbility *clear_abilities;
    ActorAbility *abilities;
    u8 (*seen_rows)[3];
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
    result = select_object_by_flags_and_keys(first, second, &merged_element);
    if (result == 0) {
        return 0;
    }
    if (destination != 0) {
        copy_entity_record(destination, result);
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
    clear_result_seen = used[0];
    clear_donor_seen = used[1];
    clear_shifted = result->flags14 & ~ACTOR_ELEMENT_MASK;
    result->flags14 = clear_shifted;
    element_mask = merged_element;
    clear_shifted |= element_mask;
    result->flags14 = clear_shifted;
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
    result_primary = find_matching_initial_stat_slot(result);
    if (result_primary >= 0) {
        used[0][result_primary] = 1;
        element_mask = find_slot_by_item_group(donor, result->abilities[result_primary].id);
        if (element_mask >= 0) {
            used[1][element_mask] = 1;
        }
        if (element_mask >= 0 &&
            result->abilities[result_primary].stored_level < donor->abilities[element_mask].stored_level) {
            merged[ability_count].id = donor->abilities[element_mask].id;
            merged[ability_count].stored_level = donor->abilities[element_mask].stored_level;
        } else {
            merged[ability_count].id = result->abilities[result_primary].id;
            merged[ability_count].stored_level = result->abilities[result_primary].stored_level;
        }
        ability_count += 1;
    }
    donor_primary = find_matching_initial_stat_slot(donor);
    if (donor_primary >= 0) {
        if (used[1][donor_primary] == 0) {
            result_match = find_slot_by_item_group(result, donor->abilities[donor_primary].id);
            if (result_match >= 0) {
                used[0][result_match] = 1;
            }
            used[1][donor_primary] = 1;
            if (result_match >= 0 &&
                donor->abilities[donor_primary].stored_level
                    < result->abilities[result_match].stored_level) {
                merged[ability_count].id = result->abilities[result_match].id;
                merged[ability_count].stored_level = result->abilities[result_match].stored_level;
            } else {
                merged[ability_count].id = donor->abilities[donor_primary].id;
                merged[ability_count].stored_level = donor->abilities[donor_primary].stored_level;
            }
            ability_count += 1;
        }
    }
    if (result->abilities[2].id != 0 || donor->abilities[2].id != 0) {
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
        if (source->abilities[ability_index].id != 0
            && seen_rows[source_side][ability_index] == 0) {
            u8 *visited_row;
            s32 visited_index;

            other = source_side != 0 ? result : donor;
            other_match = find_slot_by_item_group(other,
                (source_side == 0 ? result : donor)->abilities[ability_index].id);
            if (other_match >= 0) {
                seen = source_side == 0 ? used[1] : seen_rows[0];
                seen[other_match] = 1;
            }
            if (other_match >= 0 && (source_side == 0 ? result : donor)->abilities[scan_index >> 1].stored_level
                    < (source_side != 0 ? result : donor)->abilities[other_match].stored_level) {
                matched_output = &merge_out[ability_count];
                matched_output->id = (source_side != 0 ? result : donor)->abilities[other_match].id;
                matched_output->stored_level = (source_side != 0 ? result : donor)->abilities[other_match].stored_level;
            } else {
                fallback_output = &merge_out[ability_count];
                fallback_output->id = (source_side == 0 ? result : donor)->abilities[scan_index >> 1].id;
                fallback_output->stored_level = (source_side == 0 ? result : donor)->abilities[scan_index >> 1].stored_level;
            }
            merged_entry = &merge_out[ability_count];
            if (merged_entry->id == 0x2E) {
                merged_entry->id = 0;
                merged_entry->stored_level = 0;
            }
            ability_count += 1;
            /* BYTES: Indexing the seen rows as an array swaps the operands of the row address. */
            visited_row = (u8 *)(source_side * 3 + (unsigned long)seen_rows);
            visited_index = scan_index >> 1;
            visited_row[visited_index] = 1;
        }
        source_side ^= 1;
    }
    if (ability_count == 0) {
        merged[0].id = species_default_ability[result->species];
        merged[0].stored_level = 1;
    }
    abilities = merged;
    for (scan_index = 2; scan_index >= 0; scan_index--) {
        if (abilities[scan_index].id != 0) {
            if (!(item_action_definitions[abilities[scan_index].id].element_flags & 7 & result->flags14)) {
                if (result->flags14 & ACTOR_ELEMENT_FIRE) {
                    abilities[scan_index].id = (abilities[scan_index].id - 1) / 3 * 3 + 1;
                } else if (result->flags14 & ACTOR_ELEMENT_WATER) {
                    abilities[scan_index].id = (abilities[scan_index].id - 1) / 3 * 3 + 2;
                } else if (result->flags14 & ACTOR_ELEMENT_WIND) {
                    abilities[scan_index].id = (abilities[scan_index].id - 1) / 3 * 3 + 3;
                }
            }
        }
        result->abilities[scan_index].id = abilities[scan_index].id;
        result->abilities[scan_index].stored_level = abilities[scan_index].stored_level;
    }
    /*
     * BUG: frogged participants still carry their original talents, but both masks use frog species
     * 0x2E, whose native talents are zero. Fusion erases those talents; use the saved original species.
     */
    donor_traits = monster_native_trait_masks[donor->species] & donor->status_flags;
    result->status_flags = (result->status_flags & monster_native_trait_masks[result->species]) | donor_traits;
    apply_entity_effects(result);
    /*
     * BUG: the MP sum is truncated to 16 bits before halving. A sum of 256 MP or more loses 128 MP from
     * the average; the sum should be halved before narrowing.
     */
    /* BYTES: The 8.8 MP value is read and written as one halfword; the two byte members change the code. */
    *(u16 *)&result->mp_fraction = (u16)(*(u16 *)&result->mp_fraction + *(u16 *)&donor->mp_fraction) >> 1;
    if (result->max_mp < result->mp) {
        result->mp = result->max_mp;
    }
    result->mp_fraction = 0xFF;
    if (result->mp != 0) {
        result->flags1C &= ~ACTOR_MP_EMPTY;
    }
    if (destination == 0) {
        update_owner_class_bits(result);
    }
    if ((result->carried_item.kind != 0) && !(result->carried_item.flags & ITEM_IN_USE)) {
        *(s32 *)&result->carried_item = 0;
    }
    owner_action = 0;
    if (result->town_monster_slot < 0x40U) {
        owner_action = (donor->town_monster_slot < 0x40U) * 2;
    } else {
        if (donor->town_monster_slot < 0x40U) {
            result->town_monster_slot = donor->town_monster_slot;
            result->unk_44 = 1;
            owner_action = 1;
        }
    }
    if (destination == 0) {
        mark_owned_linked_actor_actions(donor);
        /*
         * BUG: A frogged donor has species 0x2E, but its familiar sprite slot is keyed by its saved native
         * species. Releasing 0x2E leaks that slot and can prevent deployment of another species.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        decrement_monster_entry_count(donor->species, 3);
        slot_index = find_linked_object_slot_index(donor);
        donor_runtime = ((PlayerRecord *)primary_actor_record)->familiar_items[slot_index];
        donor_position = NODE_HEADER(donor)->sprite;
        update_map_cell_flags_with_item_limit(donor_position->tile_x, donor_position->tile_y,
                                              donor->flags1C & ACTOR_PLAYER_SIDE ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(donor);
        if (owner_action == 1) {
            GAME_STATE->town_monster_entries[donor->town_monster_slot].subtype = result->species;
            donor->town_monster_slot = 0xFF;
        } else if (owner_action == 2) {
            *(s32 *)&GAME_STATE->town_monster_entries[donor->town_monster_slot] = 0;
        }
        slot_index = find_linked_object_slot_index(donor);
        ((PlayerRecord *)primary_actor_record)->familiar_items[slot_index] = 0;
        zero_words(&familiar_record_storage[donor_runtime->flags & FAMILIAR_RECORD_MASK], 0x23);
        familiar_record_slots[donor_runtime->flags & FAMILIAR_RECORD_MASK] = 0;
        clear_item_slot(donor_runtime);
        if ((result->status_flags & TALENT_KEEPS_APPEARANCE) && result->species != MONSTER_KEWNE && result->species != 0x39) {
            result->status_flags &= ~TALENT_KEEPS_APPEARANCE;
        }
        NODE_MARK_REMOVE(donor);
    }
    return result;
}

