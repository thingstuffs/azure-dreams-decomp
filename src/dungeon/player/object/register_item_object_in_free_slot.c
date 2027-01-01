#include "dungeon/level/tile_flags.h"
#include "shared/game_state.h"
#include "dungeon/player/held_item_kind_data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/player/object.h"
#include "dungeon/item/message.h"
#include "engine/scene.h"
#include "slus.h"
#include "dungeon/system.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"

/* Moves a held or selected ground item into free inventory slots, or displays a failure message when full. */
DungeonItemEntry *register_item_object_in_free_slot(DungeonItemEntry *item_record, const u8 *lead_text,
                                                    const u8 *tail_text, s16 show_message) {
    s32 free_slot;
    s32 free_entry;
    s32 item_index;
    void *message_start;
    s32 ground_index;
    DungeonItemPosition *entry;
    DungeonItemPosition *positions;
    DungeonItemEntry *slot;

    if (item_record == &held_item_record ||
        item_record == &temporary_item_record ||
        item_record == ((PlayerRecord *)primary_actor_record)->selected_floor_entry) {
        free_slot = find_last_zero_entry_run_start();
        free_entry = find_free_item_slot_and_end_list();
        item_index = (s16)free_slot;

        if (item_index < 0 || (s16)free_entry < 0) {
            message_start = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(
                tail_text, append_item_name_with_affixes(
                               item_record,
                               expand_text_control_codes(lead_text, write_text_byte_and_advance(
                                                                        SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start)))));
            display_text_with_fullwidth_adjustment(message_start);
            return NULL;
        }

        message_start = get_unused_text_buffer();
        clear_byte_and_advance(expand_text_control_codes(dungeon_item_registered_into_bag_tail_message,
                                                         append_item_name_with_value(item_record, message_start)));
        if (show_message != BAG_SUPPRESS_SUCCESS_MESSAGE) {
            display_text_with_fullwidth_adjustment(message_start);
        }
        play_sound_if_enabled(AUDIO_LANDING);

        if (item_record == &held_item_record) {
            slot = &GAME_STATE->items[item_index];
            *(u32 *)slot = *(u32 *)&held_item_record;
            CLEAR_ITEM_ENTRY(&held_item_record);
            ((PlayerRecord *)primary_actor_record)->carried_or_pushed_object = NULL;
            primary_actor_record->creature.state_flags &= ~ACTOR_CARRYING;
        } else {

            ground_index =
                get_bounded_stride_index((unsigned long)dungeon_player_actor->selected_floor_entry,
                                         (unsigned long)dungeon_ground_items, DUNGEON_ITEM_BYTES, GROUND_ITEM_COUNT);
            if (ground_index >= 0) {
                positions = dungeon_ground_item_positions;
                entry = positions + ground_index;
                update_map_cell_flags_with_item_limit(entry->x, entry->y, TILE_HAS_ITEM);
            }
            *(u32 *)&GAME_STATE->items[item_index] = *(u32 *)&temporary_item_record;
            CLEAR_ITEM_ENTRY(((PlayerRecord *)primary_actor_record)->selected_floor_entry);
        }
        slot = &GAME_STATE->items[(s16)free_slot];
        CLEAR_ITEM_ENTRY(item_record);
        GAME_STATE->item_list[(s16)free_entry] = slot;
        item_record = slot;
    }
    return item_record;
}
