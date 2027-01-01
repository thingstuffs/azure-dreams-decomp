/* Choose a town resident's response to a carried item from the resident flags, previous queries and the item itself. */
#include "shared/town_person_ids.h"
#include "town/data.h"
#include "slus/map_state.h"
#include "town/player/record.h"
#include "town/event/carried_item_responses.h"
#include "shared/object_node.h"
#include "town/scene/collision.h"
#include "shared/game_state.h"
#include "town/event.h"
#include "town/person/object.h"
#include "shared/item_ids.h"
#include "town/person/person_object_lifecycle.h"
#include "engine/node.h"

/* Returns the matching index in the sentinel-terminated table, or -1. */
s32 find_sentinel_table_value_index(s32 person_id) {
    s32 i = 0;

    while (town_query_group_ids[i] != -1) {
        if (town_query_group_ids[i] == person_id) {
            return i;
        }
        i++;
    }
    return -1;
}

/* Tests the resident flag for the selected item query group. A set flag selects response row 3 before any other
 * checks. */
s32 test_selected_resident_flag(s32 table_index) {
    return test_resident_bitmap_bit(item_query_group_resident_flags[table_index]);
}

/* Tests Fp_niko_kenkatyu for type 0, Fp_far_kenkatyu for type 2 and the absence of F_sbs07_pad03 for type 3. Returns
 * zero for all other types. */
s32 test_person_item_response_flag(s32 check_type) {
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

/* The speaker's query_count saturates at the response threshold. */
enum ItemQueryLimit {
    ITEM_QUERY_CAP = 3, /* Switch responses at this count and clamp further increments here */
    ITEM_QUERY_OVERFLOW = 4, /* Clamp the incremented byte when it first exceeds the response threshold */
};

/* Returns 1 if the slot's person has a query count of three or more, or for slot 3 if flag F_sbs07_pad04 is clear. */
s32 check_person_query_count_or_flag(s32 slot) {
    s16 *entry_indices;

    entry_indices = town_query_group_ids;
    if (GAME_STATE->speaker_resource_states[entry_indices[slot]].query_count >= ITEM_QUERY_CAP) {
        return 1;
    }
    if (slot == 3) {
        return test_resident_bitmap_bit(F_sbs07_pad04) == 0;
    }
    return 0;
}

/* The speaker's flags and query count select a row of item responses. */
enum ItemResponseRow {
    ITEM_ROW_PERSON_FLAG = 0, /* Use the person-specific flag response when the group flag is clear */
    ITEM_ROW_DEFAULT = 1, /* Use the ordinary response when all three checks fail */
    /* Use the capped-count response also for slot three with its override flag clear */
    ITEM_ROW_THRESHOLD_OR_FLAG = 2,
    ITEM_ROW_GROUP_FLAG = 3, /* Give the selected resident flag priority over the other checks */
};

/* Choose item response row 3 for the selected resident flag, then row 0 if the person's response test passes.
 * Otherwise use row 2 if the count or flag test passes and row 1 if it fails. */
s32 select_item_response_row_by_resident_state(s32 table_index) {
    if (test_selected_resident_flag(table_index) != 0) {
        return ITEM_ROW_GROUP_FLAG;
    }
    if (test_person_item_response_flag(table_index) != 0) {
        return ITEM_ROW_PERSON_FLAG;
    }
    if (check_person_query_count_or_flag(table_index) != 0) {
        return ITEM_ROW_THRESHOLD_OR_FLAG;
    }
    return ITEM_ROW_DEFAULT;
}

/* The item kind and sell price select a column in the response table. */
enum ItemResponseColumn {
    ITEM_COLUMN_LOW = 0, /* Use the first price band below the lower sell price limit */
    ITEM_COLUMN_MIDDLE = 1, /* Use the middle band from the lower limit up to the higher limit */
    ITEM_COLUMN_HIGH = 2, /* Use the highest band at or above the upper sell price limit */
    ITEM_COLUMN_OTHER = 3, /* Use the response without a price band for unlisted kinds and Fur's music box */
};

/* Returns the sell price band (0, 1 or 2) of an item of a listed kind, or 3 if the kind is not listed. */
s32 get_listed_item_price_band(DungeonItemEntry *item) {
    s32 type_index;
    s32 sell_price;

    if (town_query_item_types[0] != -1) {
        for (type_index = 0; town_query_item_types[type_index] != -1; type_index++) {
            if (town_query_item_types[type_index] == item->kind) {
                sell_price = get_item_sell_money(item);
                if (sell_price < town_query_sell_price_limits[0]) {
                    return ITEM_COLUMN_LOW;
                }
                if (sell_price < town_query_sell_price_limits[1]) {
                    return ITEM_COLUMN_MIDDLE;
                }
                return ITEM_COLUMN_HIGH;
            }
        }
    }

    return ITEM_COLUMN_OTHER;
}

/* Return 0 for a Healing Herb and for town items other than the Music Box and Octopus Dumplings, and 1 for anything
 * else. */
s32 filter_entry_by_kind(s32 unused, DungeonItemEntry *item) {
    s32 k = item->kind;

    if (k == ITEM_KIND_TOWN_ITEM) {
        if (item->subtype == ITEM_MUSIC_BOX) {
            return 1;
        }
        if (item->subtype == ITEM_OCTOPUS_DUMPLINGS) {
            return 1;
        }
        return 0;
    }
    if (k == ITEM_KIND_HERB) {
        return item->subtype != ITEM_HEALING_HERB;
    }
    return 1;
}

/* Returns the person's response to the item, or 0 if none. For Fur and octopus dumplings there is one only if
 * F_takoyaki_morau is set. */
u8 *get_person_item_response_text(s32 person_id, DungeonItemEntry *item) {
    s32 table_index;
    u8 ***table_slot;
    u8 ***tables;
    s32 row_index;
    s32 column;

    table_index = find_sentinel_table_value_index(person_id);
    if ((table_index != -1) && (filter_entry_by_kind(person_id, item) != 0)) {
        if ((item->kind == ITEM_KIND_TOWN_ITEM) && (person_id == TOWN_PERSON_FUR)) {
            if (item->subtype == ITEM_OCTOPUS_DUMPLINGS) {
                if (test_resident_bitmap_bit(F_takoyaki_morau) != 0) {
                    u8 *special_result;

                    special_result = takoyaki_item_response;
                    return special_result;
                }
                return NULL;
            } else {
                column = ITEM_COLUMN_OTHER;
            }
        } else {
            column = get_listed_item_price_band(item);
        }
        row_index = select_item_response_row_by_resident_state(table_index);
        tables = item_query_group_response_tables;
        table_slot = table_index + tables;
        return (table_slot[0] + (row_index * 4))[column];
    }
    return NULL;
}

/* Adds one to the speaker's query count, which stops at three. */
void increment_query_group_count_capped_at_three(s32 entry_index) {
    GameState *game = GAME_STATE;

    game->speaker_resource_states[entry_index].query_count++;
    if ((u32)(game->speaker_resource_states[entry_index].query_count & 0xFF) >= ITEM_QUERY_OVERFLOW) {
        game->speaker_resource_states[entry_index].query_count = ITEM_QUERY_CAP;
    }
}

s32 is_expected_movie_state(void) {
    return map_runtime_state.scene_selector == SCENE_PLACE && map_runtime_state.map_index == 13;
}

/* Returns nonzero when flag Fp_niko_kenkatyu is set. */
s32 test_nico_kenkatyu(void) {
    return test_resident_bitmap_bit(Fp_niko_kenkatyu);
}

/* Returns nonzero when flag Fp_far_kenkatyu is set. */
s32 test_fur_kenkatyu(void) {
    return test_resident_bitmap_bit(Fp_far_kenkatyu);
}

/* Returns the first active-list node that runs the given update routine, or NULL. Nodes flagged NODE_SKIP_CALLBACK
 * are passed over. */
struct ObjectNodeHeader *find_active_node_by_update_callback(
    void (*update_callback)(struct TownObjectRecord *, struct ObjectPosition *)) {
    ObjectNodeHeader *node;
    ObjectNodeHeader *next;
    ObjectNodeHeader *result;

    node = active_node_list_head;
    result = NULL;
    while (node != NULL) {
        next = node->next;
        if ((s32)node->update_callback < 0 && !(node->flags & NODE_SKIP_CALLBACK) &&
            node->update_callback == update_callback) {
            return node;
        }
        node = next;
        result = NULL;
    }
    return result;
}

/* Detach a carried mode 4 object or town item and schedule its removal. For the Music Box, call
 * retry_sound_sequence_when_ready first. */
void remove_carry_item_and_retry_sound(void) {
    TownPlayerRecord *player;
    ObjectNodeHeader *node;
    TownObjectRecord *carried;

    player = &town_player_record;
    node = NODE_HEADER(player);
    if ((get_linked_carry_item_data(player, node->position,
                                    node->sprite) != NULL) &&
        ((carried = player->carried_object) != NULL) &&
        (carried->item.kind == ITEM_KIND_TOWN_ITEM) && (carried->item.subtype == ITEM_MUSIC_BOX)) {
        retry_sound_sequence_when_ready();
    }
    plt_carry_item_del_ext();
}

/* Choose a person's response script for a carried object. Wreath has a separate script and Weedy has special text
 * for the toy duck. Return zero if there is no response. */
u8 *select_response_text(struct SceneCollider *person_collider, TownObjectRecord *object) {
    TownObjectRecord *person = (TownObjectRecord *)person_collider;
    s32 person_id;
    void (*update)();

    if ((person_collider != NULL) && (object != NULL)) {
        if (((object->collider.head.mode == COLLIDER_ITEM) ||
             (object->item.kind != ITEM_KIND_NONE)) &&
            ((update = NODE_HEADER(person_collider)->update_callback,
              (update == update_object_position_or_cleanup)) ||
             (update == update_person_state_and_facing_sprite) ||
             ((update == retire_person_or_run_state_callback) &&
              (person->slot != 0)))) {
            person_id = person->slot;
            if (person_id == TOWN_PERSON_WREATH) {
                return person_slot_4_response_script;
            }
            if (person_id == TOWN_PERSON_WEEDY) {
                if (object->item.kind == ITEM_KIND_GIFT && object->item.subtype == ITEM_TOY_DUCK) {
                    group_response_text_slot[0] = person_slot_5_special_item_response_text;
                } else {
                    group_response_text_slot[0] = person_slot_5_default_item_response_text;
                }
                return carried_object_response_script;
            }
            group_response_text_slot[0] = get_person_item_response_text(person_id, &object->item);
            if (group_response_text_slot[0] == NULL) {
                return NULL;
            }
            return carried_object_response_script;
        }
    }
    return NULL;
}
