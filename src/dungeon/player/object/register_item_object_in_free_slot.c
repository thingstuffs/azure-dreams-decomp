#include "dungeon/level/tile_flags.h"
#include "shared/game_state.h"
#include "dungeon/player/held_item_kind_data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/item.h"
#include "dungeon/player/object.h"
#include "dungeon/item/message.h"
#include "slus.h"
#include "dungeon/system.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"

/* Moves a held or selected ground item into free inventory slots, or displays a failure message when full. */
DungeonItemEntry *register_item_object_in_free_slot(DungeonItemEntry *item_record, const u8 *ptr1, const u8 *ptr2, s16 flag)
{
    s32 first;
    s32 second;
    s32 index;
    void *object;
    s32 found;
    DungeonItemPosition *entry;
    DungeonItemPosition *positions;
    DungeonItemEntry *slot;

    if (item_record == &held_item_record ||
        item_record == &temporary_item_record ||
        item_record == ((PlayerRecord *)primary_actor_record)->selected_floor_entry) {
        first = find_last_zero_entry_run_start();
        second = find_free_item_slot_and_end_list();
        index = (s16)first;

        if (index < 0 || (s16)second < 0) {
            object = get_unused_text_buffer();
            clear_byte_and_advance(expand_text_control_codes(ptr2,
                append_item_name_with_affixes(item_record,
                    expand_text_control_codes(ptr1, write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, object)))));
            display_text_with_fullwidth_adjustment(object);
            return 0;
        }

        object = get_unused_text_buffer();
        clear_byte_and_advance(expand_text_control_codes(dungeon_item_registered_into_bag_tail_message,
            append_item_name_with_value(item_record, object)));
        if (flag != 0) {
            display_text_with_fullwidth_adjustment(object);
        }
        play_sound_if_enabled(0x508);

        if (item_record == &held_item_record) {
            slot = &GAME_STATE->items[index];
            *(u32 *)slot = *(u32 *)&held_item_record;
            CLEAR_ITEM_ENTRY(&held_item_record);
            ((PlayerRecord *)primary_actor_record)->carried_or_pushed_object = 0;
            primary_actor_record->creature.state_flags &= ~ACTOR_CARRYING;
        } else {

            found = get_bounded_stride_index((unsigned long)((PlayerRecord *)dungeon_player_actor)->selected_floor_entry,
                                             (unsigned long)dungeon_ground_items, 4, 0x40);
            if (found >= 0) {
                positions = dungeon_ground_item_positions;
                entry = positions + found;
                update_map_cell_flags_with_item_limit(entry->x, entry->y, TILE_HAS_ITEM);
            }
            *(u32 *)&GAME_STATE->items[index] = *(u32 *)&temporary_item_record;
            CLEAR_ITEM_ENTRY(((PlayerRecord *)primary_actor_record)->selected_floor_entry);
        }
        slot = &GAME_STATE->items[(s16)first];
        CLEAR_ITEM_ENTRY(item_record);
        GAME_STATE->item_list[(s16)second] = slot;
        item_record = slot;
    }
    return item_record;
}
