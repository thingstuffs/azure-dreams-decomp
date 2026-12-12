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
struct EntityLinkNode;

s16 find_matching_initial_stat_slot(); /* Unprototyped: retail call passes more arguments than the callee reads */
void copy_entity_record();
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
extern void *familiar_record_slots[];
extern u8 resident_globals_page[];

/* Seen markers for the two inputs, followed by the three output slots. */
typedef struct FusionAbilities {
    u8 result_seen[3];
    u8 donor_seen[3];
    u8 pad_06[2];
    ActorAbility merged[3];
} FusionAbilities;

/* Merges two creatures' abilities and state, optionally copying the result and removing the donor. */
void *merge_creature_abilities_and_state(void *first, void *second, void *destination) {
    FusionAbilities buffer;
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
    s32 map_mask;
    s16 result_primary;
    s16 donor_primary;
    ActorAbility *merge_out;
    s32 result_match;
    s16 other_match;
    s16 ability_count;
    s16 source_side;
    s32 match_index;
    s32 result_traits;
    u16 next_clear;
    s32 donor_traits;
    s32 donor_trait_bits;
    s32 ability_offset;
    s32 clear_shifted;
    s32 clear_slot;
    s32 ability_index;
    s32 allowed_elements;
    s32 slot_index;
    s32 slot_flags;
    s32 global_flags;
    s32 owner_action;
    s32 scan_index;

    u8 *ability_data;
    ActorAbility *matched_output;
    FamiliarItemSlotView *slot_addr;
    u8 *slot_base;
    u8 matched_ability;
    u8 ability_level;
    u8 result_kind;
    u8 level_cap;
    u8 donor_owner;
    u8 room_x;
    u8 room_y;
    u8 merge_key;
    ActorAbility *primary_output;
    ActorAbility *merged_entry;
    SpriteFrameState *donor_position;
    s32 result_index;
    ActorAbility *fallback_output;
    u8 *visited_slot;
    DungeonItemEntry *donor_runtime;
    ActorAbility *clear_entry;
    D_800E3E48_Entry *source;
    void *other;
    D_800E3E48_Entry *result;
    ActorRecord *donor;
    void *first_creature = first;
    s32 seen_mark;
    D_800E3E48_Entry *key_source;
    void *level_source;

    {
        void *second_creature;
        second_creature = second;
        ability_limit = 2;
        result = select_object_by_flags_and_keys(first_creature, second_creature, &merged_element);
        if (result == 0) {
            return 0;
        }
        {
            void *copy_target = destination;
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
        }
        ability_count = 2;
        clear_abilities = buffer.merged;
        clear_result_seen = buffer.result_seen;
        clear_donor_seen = buffer.donor_seen;
        clear_shifted = result->flags14 & ~ACTOR_ELEMENT_MASK;
        result->flags14 = clear_shifted;
        element_mask = merged_element;
        clear_shifted |= element_mask;
        result->flags14 = clear_shifted;
        do {
            {
                clear_shifted = ability_count << 0x10;
                next_clear = ability_count - 1;
                ability_count = next_clear;
                clear_slot = clear_shifted >> 0x10;
                clear_entry = &clear_abilities[clear_slot];
                clear_entry->id = 0;
                clear_entry->stored_level = 0;
                clear_donor_seen[clear_slot] = 0;
                clear_result_seen[clear_slot] = 0;
            }
        } while ((s16) next_clear >= 0);
        ability_count = 0;
        result_primary = find_matching_initial_stat_slot(result);
        if (result_primary >= 0) {
            {
                u8 *primary_seen_base =
                    (u8 *) &merged_element + result_primary - 0x28;

                seen_mark = 1;
                primary_seen_base[0x10] = (u8) seen_mark;
            }
            element_mask = (s16) find_slot_by_item_group(donor, result->abilities[result_primary].id);
            if (element_mask >= 0) {
                buffer.donor_seen[element_mask] = (u8) seen_mark;
            }
            if (element_mask >= 0 &&
                result->abilities[result_primary].stored_level < donor->abilities[element_mask].stored_level) {
                primary_output = buffer.merged + (s16)ability_count;
                primary_output->id = donor->abilities[element_mask].id;
                primary_output->stored_level = donor->abilities[element_mask].stored_level;
            } else {
                {
                    s32 copy_dst_index = (s16) ability_count;
                    s32 copy_dst_offset;
                    u8 *copy_dst;
                    s32 copy_src_index;

                    copy_dst_offset = copy_dst_index * 3;
                    copy_dst = (u8 *)buffer.merged;
                    copy_src_index = (s16) result_primary;

                    (*(copy_dst + copy_dst_offset)) = result->abilities[copy_src_index].id;
                    (*(copy_dst + copy_dst_offset + 2)) = result->abilities[copy_src_index].stored_level;
                }
            }
            ability_count += 1;
        }
merge_donor_primary:
        donor_primary = find_matching_initial_stat_slot(donor);
        if (donor_primary >= 0) {
            {
                u8 *frame_base =
                    (u8 *) &merged_element - 0x28;
                u8 *visited_base =
                    frame_base + 0x13;
                visited_slot = visited_base + donor_primary;
            }
            if (*visited_slot == 0) {
                result_match = find_slot_by_item_group((ActorRecord *)result, donor->abilities[donor_primary].id);
                if ((s16)result_match >= 0) {
                    buffer.result_seen[(s16)result_match] = 1;
                }
                *visited_slot = 1;
                if ((s16)result_match >= 0) {
                    result_index = (s16)result_match;
                }
                if ((s16)result_match >= 0 &&
                    donor->abilities[donor_primary].stored_level
                        < result->abilities[result_index].stored_level) {
                    s32 copy_dst_index = (s16) ability_count;
                    s32 copy_dst_offset;
                    u8 *copy_dst;

                    copy_dst_offset = copy_dst_index * 3;
                    copy_dst = (u8 *)buffer.merged;

                    matched_ability = result->abilities[result_index].id;
                    copy_dst[copy_dst_offset + 0] = matched_ability;
                    copy_dst[copy_dst_offset + 2] = result->abilities[result_index].stored_level;
                } else {
                    s32 copy_dst_index = (s16) ability_count;
                    s32 copy_dst_offset;
                    u8 *copy_dst;
                    s32 copy_src_index;

                    copy_dst_offset = copy_dst_index * 3;
                    copy_dst = (u8 *)buffer.merged;
                    copy_src_index = (s16) donor_primary;

                    copy_dst[copy_dst_offset + 0] = donor->abilities[copy_src_index].id;
                    copy_dst[copy_dst_offset + 2] = donor->abilities[copy_src_index].stored_level;
                }
                ability_count += 1;
            }
        }
        {
            u16 merge_limit = 3;
            if ((result->abilities[2].id != 0) || (donor->abilities[2].id != 0)) {
                ability_limit = merge_limit;
                source_side = 0;
            } else {
                source_side = 0;
            }
        }
        scan_index = 0;
        result_seen = buffer.result_seen;
        merge_out = buffer.merged;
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
                && (*((source_side * 3) + result_seen + ability_index) == 0)) {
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
                        seen = buffer.donor_seen;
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
                    fallback_output = &merge_out[(s16)ability_count];
                    fallback = (D_800E3E48_Entry *)donor;
                    if (source_side == 0) {
                        fallback = result;
                    }
                    {
                        s32 fallback_index = scan_index >> 1;
                        D_800E3E48_Entry *fallback_source;
                        D_800E3E48_Entry *second_source;

                        fallback_source = fallback;

                        fallback_output->id = fallback_source->abilities[fallback_index].id;
                        second_source = (D_800E3E48_Entry *)donor;
                        if (source_side == 0) {
                            second_source = result;
                        }

                        fallback_output->stored_level = second_source->abilities[fallback_index].stored_level;
                    }
                }
                merged_entry = &merge_out[(s16)ability_count];
                if (merged_entry->id == 0x2E) {
                    merged_entry->id = 0U;
                    merged_entry->stored_level = 0;
                }
                ability_count += 1;
                {
                    u8 *visited_row = (u8 *) ((source_side * 3) + (unsigned long)result_seen);
                    s32 visited_index = scan_index >> 1;
                    visited_row[visited_index] = 1;
                }
            }
            source_side ^= 1;
        }
        if ((ability_count << 0x10) == 0) {
            s32 default_index;
            default_index = result->species;
            buffer.merged[0].id = species_default_ability[default_index];
            buffer.merged[0].stored_level = 1;
        }
        scan_index = 2;
        definitions = item_action_definitions;
        abilities = buffer.merged;
        for (; scan_index >= 0; scan_index--) {
            {
                s32 ability_id = abilities[scan_index].id;
                if (ability_id != 0) {
                    u8 ability = ability_id;
                    allowed_elements = result->flags14;
                    if (!(definitions[ability].element_flags & 7 & allowed_elements)) {
                        if (allowed_elements & 1) {
                            abilities[scan_index].id = (u8) ((((ability - 1) / 3) * 3) + 1);
                        } else if (allowed_elements & 2) {
                            abilities[scan_index].id = (u8) ((((ability - 1) / 3) * 3) + 2);
                        } else if (allowed_elements & 4) {
                            abilities[scan_index].id = (u8) ((((ability - 1) / 3) * 3) + 3);
                        }
                    }
                }
            }
            result->abilities[scan_index].id = abilities[scan_index].id;
            ability_level = abilities[scan_index].stored_level;
            result->abilities[scan_index].stored_level = ability_level;
        }
        {
            s32 donor_kind = donor->species;
            s32 base_kind = result->species;
            s32 *donor_mask_ptr, *result_mask_ptr;
            s32 result_mask, base_traits;
            s32 *trait_table = monster_native_trait_masks;

            donor_trait_bits = donor->status_flags;
            /*
             * BUG: frogged participants still carry their original talents, but both masks use frog species
             * 0x2E, whose native talents are zero. Fusion erases those talents; use the saved original species.
             */
            donor_mask_ptr = trait_table + donor_kind;
            result_mask_ptr = trait_table + base_kind;
            donor_traits = *donor_mask_ptr & donor_trait_bits;
            base_traits = result->status_flags;
            result_mask = *result_mask_ptr;
            result->status_flags = (s32) ((base_traits & result_mask) | donor_traits);
        }
        apply_entity_effects(result);
        /*
         * BUG: the MP sum is truncated to 16 bits before halving. A sum of 256 MP or more loses 128 MP from
         * the average; the sum should be halved before narrowing.
         */
        *(u16 *)&result->mp_fraction = (u16) ((u32) ((*(u16 *)&result->mp_fraction
            + *(u16 *)&donor->mp_fraction) & 0xFFFF) >> 1);
        level_cap = result->max_mp;
        if (level_cap < result->mp) {
            result->mp = level_cap;
        }
        result->mp_fraction = 0xFF;
        if (result->mp != 0) {
            result->flags1C = (s32) (result->flags1C & ~ACTOR_MP_EMPTY);
        }
        if (destination == 0) {
            update_owner_class_bits(result);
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
                result->unk_44 = (s8) slot_index;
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
            {
                u8 *slot_page = resident_globals_page;
                slot_base = *(u8 **) (slot_page + 0x14A8);
            }
            slot_addr = (FamiliarItemSlotView *)(((s32)(slot_index << 0x10) >> 0xE) + (unsigned long)slot_base);

            slot_flags = donor->flags1C & 0x2000;
            donor_position = NODE_HEADER(donor)->sprite;
            donor_runtime = slot_addr->item;
            room_x = donor_position->tile_x;
            room_y = donor_position->tile_y;
            map_mask = 0x3000;
            if (slot_flags != 0) {
                map_mask = 0x300;
            }
            update_map_cell_flags_with_item_limit(room_x, room_y, map_mask);
            unlink_entity_node((struct EntityLinkNode *)donor);
            if (owner_action == 1) {

                GAME_STATE->town_monster_entries[donor->town_monster_slot].subtype = result->species;
                donor->town_monster_slot = 0xFF;
            } else if (owner_action == 2) {
                s32 room_index;
                room_index = donor->town_monster_slot;

                *(s32 *)&GAME_STATE->town_monster_entries[room_index] = 0;
            }
            slot_index = find_linked_object_slot_index(donor);
            {
                u8 *slot_page = resident_globals_page;
                u8 *runtime_base;
                FamiliarItemSlotView *runtime_addr;
                runtime_base = *(u8 **) (slot_page + 0x14A8);
                runtime_addr = (FamiliarItemSlotView *)(((s32)(slot_index << 0x10) >> 0xE) + (unsigned long)runtime_base);

                runtime_addr->item = 0;
            }
            zero_words(&familiar_record_storage[donor_runtime->flags & 0x1F], 0x23);
            familiar_record_slots[donor_runtime->flags & 0x1F] = 0;
            clear_item_slot(donor_runtime);
            result_traits = result->status_flags;
            if ((result_traits & 0x800000) &&
                ((result_kind = result->species) != MONSTER_KEWNE) &&
                (result_kind != 0x39)) {
                result->status_flags = (s32) (result_traits & 0xFF7FFFFF);
            }
            NODE_HEADER(donor)->flags |= 0x8000;
            global_flags = object_flag_block.flags;
            global_flags |= 0x8000;
            object_flag_block.flags = global_flags;
        }
        return result;
    }
    return result;
}

