/* Item query checks g01145.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800AC118, CL:town/func_800AC164, CL:town/func_800AC198, CL:town/func_800AC210, CL:town/func_800AC278, CL:town/func_800AC2D8, CL:town/func_800AC37C, CL:town/func_800AC3CC (+1 more).
 */
#include "slus/map_state.h"
#include "town/player/record.h"
#include "town/event/item_query_checks_g01145.h"
#include "shared/object_node.h"
#include "town/scene/collision.h"
#include "shared/game_state.h"
#include "town/event.h"
#include "town/person/object.h"
#include "town/person/person_object_lifecycle_g00659.h"

/* Returns the matching index in the sentinel-terminated table, or -1. */
s32 find_sentinel_table_value_index(s32 target_value) {
    s32 i = 0;

    while (town_query_group_ids[i] != -1) {
        if (town_query_group_ids[i] == target_value) {
            return i;
        }
        i++;
    }
    return -1;
}

/* Passes the selected table entry to test_resident_bitmap_bit. */
s32 test_selected_resident_flag(s32 table_index) {
    return test_resident_bitmap_bit(item_query_group_resident_flags[table_index]);
}

/* Returns the selected query result, testing for zero for check type 3. */
s32 get_query_result_for_check_type(s32 check_type)
{
    switch (check_type) {
    case 0:
        return test_resident_bitmap_bit(Fp_niko_kenkatyu);
    case 2:
        return test_resident_bitmap_bit(Fp_far_kenkatyu);
    case 3:
        return test_resident_bitmap_bit(F_sbs07_pad03) == 0;
    default:
        return 0;
    }
}

/* Checks whether a slot's indexed value is at least three or slot three passes the helper check. */
s32 check_slot_threshold_or_fallback(s32 slot) {
    s16 *entry_indices;
    s32 entry_index;

    entry_indices = town_query_group_ids;
    entry_index = entry_indices[slot];
    if (GAME_STATE->speaker_sounds[entry_index].query_count >= 3U) {
        return 1;
    }
    if (slot == 3) {
        return test_resident_bitmap_bit(F_sbs07_pad04) == 0;
    }
    return 0;
}

/* Returns 3 for the selected flag, 0 for the query check, otherwise 2 or 1 from the slot check. */
s32 classify_item_check_result(s32 input) {
    s32 result;

    if (test_selected_resident_flag(input) != 0) {
        return 3;
    }
    if (get_query_result_for_check_type(input) != 0) {
        return 0;
    }
    result = check_slot_threshold_or_fallback(input);
    if (result != 0) {
        return 2;
    }
    return 1;
}

/* Classifies listed entry types by two value thresholds, returning 3 for unlisted types. */
s32 classify_listed_entry_type(DungeonItemEntry *entry) {
    s32 type_index;
    s32 entry_value;

    if (town_query_item_types[0] != -1) {
        type_index = 0;
        do {
            if (town_query_item_types[type_index] == entry->kind) {
                entry_value = get_item_sell_money(entry);
                if (entry_value < town_query_sell_price_limits[0]) {
                    return 0;
                }
                if (entry_value < town_query_sell_price_limits[1]) {
                    return 1;
                }
                return 2;
            }
            type_index++;
        } while (town_query_item_types[type_index] != -1);
    }

    return 3;
}

/* Check whether the entry passes its kind-specific value filter. */
s32 filter_entry_by_kind(s32 unused, DungeonItemEntry *entry) {
    s32 k = entry->kind;

    if (k == 13) {
        if (entry->subtype == 4) {
            return 1;
        }
        if (entry->subtype == 3) {
            return 1;
        }
        return 0;
    }
    if (k == 1) {
        return entry->subtype != 8;
    }
    return 1;
}

/* Returns the table entry for a group and record, with a special-case override. */
u8 *get_group_record_table_entry(s32 group_id, void *record) {
    DungeonItemEntry *item = record;
    s32 table_index;
    u8 ***table_slot;
    u8 ***tables;
    s32 row_index;
    s32 column;
    u8 *result;

    table_index = find_sentinel_table_value_index(group_id);
    if ((table_index != -1) && (filter_entry_by_kind(group_id, record) != 0)) {
        if ((item->kind == 13) && (group_id == 9)) {
            if (item->subtype == 3) {
                if (test_resident_bitmap_bit(F_takoyaki_morau) != 0) {
                    u8 *special_result;

                    special_result = &takoyaki_item_response;
                    return special_result;
                }
                return 0;
            } else {
                column = 3;
            }
        } else {
            column = classify_listed_entry_type(record);
        }
        row_index = classify_item_check_result(table_index);
        tables = item_query_group_response_tables;
        table_slot = table_index + tables;
        result = (table_slot[0] + (row_index * 4))[column];
        return result;
    }
    return 0;
}

/* Increments the query group's count byte (0x800135C4 + group * 4) and caps it at three. */
void increment_query_group_count_capped_at_three(s32 entry_index) {
    u8 count;
    GameState *state = GAME_STATE;

    count = state->speaker_sounds[entry_index].query_count + 1;
    state->speaker_sounds[entry_index].query_count = count;
    if ((u32) (count & 0xFF) >= 4U) {
        state->speaker_sounds[entry_index].query_count = 3U;
    }
}

/* Returns whether the current location is scene 12, map 13. */
s32 is_expected_movie_state(void) {
    return map_runtime_state.scene_selector == 12 && map_runtime_state.map_index == 13;
}

/* Passes 0x11FA to test_resident_bitmap_bit. */
s32 test_nico_kenkatyu(void) {
    return test_resident_bitmap_bit(Fp_niko_kenkatyu);
}

/* Calls test_resident_bitmap_bit with 0x11FB. */
s32 test_fur_kenkatyu(void) {
    return test_resident_bitmap_bit(Fp_far_kenkatyu);
}

/* Returns the node matching a negative key with flag 0x400 clear, or NULL. */
void *find_unflagged_node_by_key(s32 target_key)
{
    S_80081498 *node;
    S_80081498 *next;
    s32 key;
    void *result;

    node = active_node_list_head.head;
    result = 0;
    while (node != 0) {
        key = node->field_10;
        next = node->next;
        if (key < 0 && !(node->field_1E & 0x400) && key == target_key) {
            return node;
        }
        node = next;
        result = 0;
    }
    return result;
}

/* Invokes retry_sound_sequence_when_ready for an eligible linked object with code 0xD04, then calls plt_carry_item_del_ext. */
void delete_carry_item_and_retry_sound(void) {
    TownPlayerRecord *state_base;
    ObjectNodeHeader *node;
    TownObjectRecord *carried;

    state_base = &scene_object_payload_alias;
    node = NODE_HEADER(state_base);
    if ((get_linked_carry_item_data(state_base, node->position,
                       node->sprite) != 0) &&
        ((carried = state_base->carried_object) != NULL) &&
        (*(u16 *)&carried->item_subtype == 0xD04)) {
        retry_sound_sequence_when_ready();
    }
    plt_carry_item_del_ext();
}

/* Selects a response for the source and target, storing any associated text. */
void *select_response_text(struct SceneCollider *source, TownObjectRecord *target) {
    TownObjectRecord *person = (TownObjectRecord *)source;
    s32 response_kind;
    void *update;

    if ((source != 0) && (target != 0)) {
        if ((((u8)target->scene_mode == 4) ||
             (target->item_kind != 0)) &&
            ((update = NODE_HEADER(source)->update_callback,
              (update == update_object_position_or_cleanup)) ||
             (update == update_object_motion_and_flags) ||
             ((update == finalize_transform_object_or_callback) &&
              (person->slot != 0)))) {
            response_kind = person->slot;
            if (response_kind == 4) {
                return person_slot_4_response_script;
            }
            if (response_kind == 5) {
                u8 *text5;
                void *data_base;
                if (*(u16 *)&target->item_subtype == 0xB05) {
                    /* BYTES: Copying the pointer to the named script changes the shared store (bytes-20261220-625-248, bytes-20261220-636-248). */
                    data_base = (void *)0x80100000;
                    text5 = person_slot_5_special_item_response_text;
                } else {
                    /* BYTES: Copying the pointer to the named script changes the shared store (bytes-20261220-625-251, bytes-20261220-636-251). */
                    data_base = (void *)0x80100000;
                    text5 = person_slot_5_default_item_response_text;
                }
                *(void **)((u8 *)data_base + 0xE38) = text5;
            } else {
                u8 *text_call;
                text_call = get_group_record_table_entry(response_kind, &target->item_subtype);
                D_80100E38[0] = text_call;
                if (text_call == 0) {
                    return 0;
                }
            }
            return carried_object_response_script;
        }
    }
    return 0;
}
