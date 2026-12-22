#include "dungeon/player/familiar_record.h"
#include "dungeon/player.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "shared/monster_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"

#include "common.h"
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


s16 find_matching_initial_stat_slot(); /* Unprototyped: retail call passes more arguments than the callee reads */
void copy_entity_record();
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

/* Merges two creatures' abilities and state, optionally copying the result and removing the donor. */
void *merge_creature_abilities_and_state(void *first, void *second, void *destination) {
    void *copy_target;
    void *second_creature;
    u8 used[2][3]; /* ability slots already merged: the result's, then the donor's */
    ActorAbility merged[3];
    u16 merged_element;
    u16 ability_limit;
    s32 element_mask;
    u8 *clear_donor_seen;
    u8 *clear_result_seen;
    D_800E3E48_Entry *fallback;
    ActorAbility *clear_abilities;
    ActorAbility *abilities;
    u8 *result_seen;
    DefEntry *definitions;
    u8 *seen;
    D_800E3E48_Entry *other_data;
    s16 result_primary;
    s16 donor_primary;
    ActorAbility *merge_out;
    s32 result_match;
    s16 other_match;
    s16 ability_count;
    s16 source_side;
    s32 match_index;
    u16 next_clear;
    s32 donor_traits;
    s32 ability_offset;
    s32 clear_shifted;
    s32 clear_slot;
    s32 ability_index;
    s32 allowed_elements;
    s32 slot_index;
    s32 slot_flags;
    s32 owner_action;
    s32 scan_index;

    u8 *ability_data;
    ActorAbility *matched_output;
    DungeonItemEntry **slot_item;
    PlayerRecord *slot_base;
    u8 donor_owner;
    u8 room_x;
    u8 room_y;
    u8 merge_key;
    ActorAbility *merged_entry;
    SpriteFrameState *donor_position;
    s32 result_index;
    ActorAbility *fallback_output;
    DungeonItemEntry *donor_runtime;
    ActorAbility *clear_entry;
    D_800E3E48_Entry *source;
    void *other;
    D_800E3E48_Entry *result;
    ActorRecord *donor;
    void *first_creature = first;
    D_800E3E48_Entry *key_source;
    void *level_source;

    second_creature = second;
    ability_limit = 2;
    result = select_object_by_flags_and_keys(first_creature, second_creature, &merged_element);
    if (result == 0) {
        return 0;
    }
    copy_target = destination;
    if (copy_target != 0) {
        copy_entity_record(copy_target, result);
        if (first_creature == result) {
            first_creature = destination;
            result = first_creature;
        } else {
            second_creature = destination;
            result = second_creature;
        }
    }
    donor = second_creature;
    if (first_creature != result) {
        donor = first_creature;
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
    } while ((s16) next_clear >= 0);
    ability_count = 0;
    result_primary = find_matching_initial_stat_slot(result);
    if (result_primary >= 0) {
        used[0][result_primary] = 1;
        element_mask = (s16) find_slot_by_item_group(donor, result->abilities[result_primary].id);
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
merge_donor_primary:
    donor_primary = find_matching_initial_stat_slot(donor);
    if (donor_primary >= 0) {
        if (used[1][donor_primary] == 0) {
            result_match = find_slot_by_item_group((ActorRecord *)result, donor->abilities[donor_primary].id);
            if ((s16)result_match >= 0) {
                used[0][(s16)result_match] = 1;
            }
            used[1][donor_primary] = 1;
            if ((s16)result_match >= 0) {
                result_index = (s16)result_match;
            }
            if ((s16)result_match >= 0 &&
                donor->abilities[donor_primary].stored_level
                    < result->abilities[result_index].stored_level) {
                merged[ability_count].id = result->abilities[result_index].id;
                merged[ability_count].stored_level = result->abilities[result_index].stored_level;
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
    result_seen = used[0];
    merge_out = merged;
    for (; scan_index < 6; scan_index++) {
        if ((s16)ability_count >= (s32) ability_limit) {
            break;
        }
        source = (D_800E3E48_Entry *)donor;
        if (source_side == 0) {
            source = result;
        }
        ability_index = scan_index >> 1;
        ability_offset = ability_index * 3;
        if ((source->abilities[ability_index].id != 0)
            && ((result_seen + source_side * 3)[ability_index] == 0)) {
            u8 *visited_row;
            s32 visited_index;

            other = donor;
            if (source_side != 0) {
                other = result;
            }
            key_source = (D_800E3E48_Entry *)donor;
            if (source_side == 0) {
                key_source = result;
            }
            merge_key = key_source->abilities[ability_index].id;
            other_match = find_slot_by_item_group((ActorRecord *)other, merge_key);
            if (other_match >= 0) {
                seen = result_seen;
                if (source_side == 0) {
                    seen = used[1];
                }
                seen[other_match] = 1;
                level_source = donor;
                if (source_side == 0) {
                    level_source = result;
                }
                other_data = (D_800E3E48_Entry *)donor;

                ability_data = level_source + ability_offset;
                if (source_side != 0) {
                    other_data = result;
                }
                match_index = other_match;
            }
            if (other_match >= 0 &&
                (u8) ((ActorAbility *)((ability_data) + 8))->stored_level
                    < (u8) other_data->abilities[match_index].stored_level) {
                other_data = (D_800E3E48_Entry *)donor;
                matched_output = &merge_out[(s16)ability_count];
                if (source_side != 0) {
                    other_data = result;
                }
                matched_output->id = other_data->abilities[match_index].id;
                other_data = (D_800E3E48_Entry *)donor;
                if (source_side != 0) {
                    other_data = result;
                }
                matched_output->stored_level = other_data->abilities[match_index].stored_level;
            } else {
                s32 fallback_index;
                D_800E3E48_Entry *fallback_source;
                D_800E3E48_Entry *second_source;

                fallback_output = &merge_out[(s16)ability_count];
                fallback = (D_800E3E48_Entry *)donor;
                if (source_side == 0) {
                    fallback = result;
                }
                fallback_index = scan_index >> 1;

                fallback_source = fallback;

                fallback_output->id = fallback_source->abilities[fallback_index].id;
                second_source = (D_800E3E48_Entry *)donor;
                if (source_side == 0) {
                    second_source = result;
                }

                fallback_output->stored_level = second_source->abilities[fallback_index].stored_level;
            }
            merged_entry = &merge_out[(s16)ability_count];
            if (merged_entry->id == 0x2E) {
                merged_entry->id = 0;
                merged_entry->stored_level = 0;
            }
            ability_count += 1;
            visited_row = (u8 *) ((source_side * 3) + (unsigned long)result_seen);
            visited_index = scan_index >> 1;
            visited_row[visited_index] = 1;
        }
        source_side ^= 1;
    }
    if ((s16)ability_count == 0) {
        merged[0].id = species_default_ability[result->species];
        merged[0].stored_level = 1;
    }
    scan_index = 2;
    definitions = item_action_definitions;
    abilities = merged;
    for (; scan_index >= 0; scan_index--) {
        s32 ability_id = abilities[scan_index].id;
        if (ability_id != 0) {
            u8 ability = ability_id;
            allowed_elements = result->flags14;
            if (!(definitions[ability].element_flags & 7 & allowed_elements)) {
                if (allowed_elements & 1) {
                    abilities[scan_index].id = (ability - 1) / 3 * 3 + 1;
                } else if (allowed_elements & 2) {
                    abilities[scan_index].id = (ability - 1) / 3 * 3 + 2;
                } else if (allowed_elements & 4) {
                    abilities[scan_index].id = (ability - 1) / 3 * 3 + 3;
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
    *(u16 *)&result->mp_fraction = (u16) ((u32) ((*(u16 *)&result->mp_fraction
        + *(u16 *)&donor->mp_fraction) & 0xFFFF) >> 1);
    if (result->max_mp < result->mp) {
        result->mp = result->max_mp;
    }
    result->mp_fraction = 0xFF;
    if (result->mp != 0) {
        result->flags1C &= ~ACTOR_MP_EMPTY;
    }
    if (destination == 0) {
        update_owner_class_bits((ActorRecord *)result);
    }
    if ((result->carried_item.kind != 0) && !(result->carried_item.flags & 0x20)) {
        *(s32 *)&result->carried_item = 0;
    }
    owner_action = 0;
    if (result->town_monster_slot < 0x40U) {
        owner_action = (donor->town_monster_slot < 0x40U) * 2;
    } else {
        donor_owner = donor->town_monster_slot;
        if (donor_owner < 0x40U) {
            owner_action = 1;

            result->town_monster_slot = donor_owner;
            slot_index = owner_action;
            result->unk_44 = slot_index;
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
        slot_base = (PlayerRecord *)primary_actor_record;
        slot_item = &slot_base->familiar_items[(s16)slot_index];

        slot_flags = donor->flags1C & ACTOR_PLAYER_SIDE;
        donor_position = NODE_HEADER(donor)->sprite;
        donor_runtime = *slot_item;
        room_x = donor_position->tile_x;
        room_y = donor_position->tile_y;
        update_map_cell_flags_with_item_limit(room_x, room_y, slot_flags != 0 ? 0x300 : 0x3000);
        unlink_entity_node(donor);
        if (owner_action == 1) {

            GAME_STATE->town_monster_entries[donor->town_monster_slot].subtype = result->species;
            donor->town_monster_slot = 0xFF;
        } else if (owner_action == 2) {
            *(s32 *)&GAME_STATE->town_monster_entries[donor->town_monster_slot] = 0;
        }
        slot_index = find_linked_object_slot_index(donor);
        ((PlayerRecord *)primary_actor_record)->familiar_items[(s16)slot_index] = 0;
        zero_words(&familiar_record_storage[donor_runtime->flags & 0x1F], 0x23);
        familiar_record_slots[donor_runtime->flags & 0x1F] = 0;
        clear_item_slot(donor_runtime);
        if ((result->status_flags & 0x800000) && result->species != MONSTER_KEWNE && result->species != 0x39) {
            result->status_flags &= ~0x800000;
        }
        NODE_MARK_REMOVE(donor);
    }
    return result;
}

