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
    s32 narrowed;
    s32 address;
    u32 flags;
    DungeonItemPosition *entry;
    DungeonItemPosition *positions;
    u8 *entry_base;
    ActorRecord *global_object;
    u32 *slot;

    if (item_record == &held_item_record ||
        item_record == &temporary_item_record ||
        item_record == ((PlayerRecord *)primary_actor_record)->selected_floor_entry) {
    first = find_last_zero_entry_run_start();
    second = find_and_clear_empty_item_slot();
    index = (s16)first;

    if (index < 0 || (s16)second < 0) {
        object = get_unused_text_buffer();
        clear_byte_and_advance(expand_text_control_codes(ptr2,
            append_item_name_with_affixes(item_record,
                expand_text_control_codes(ptr1, write_text_byte_and_advance(8, object)))));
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
        slot = &((u32 *)GAME_STATE->items)[index];
        *slot = *(u32 *)&held_item_record;
        global_object = primary_actor_record;
        flags = global_object->flags1C;
        *(u32 *)&held_item_record = 0;
        ((PlayerRecord *)global_object)->unk_124 = 0;
        global_object->flags1C = flags & ACTOR_CARRYING_CLEAR_MASK;
    } else {

        found = get_bounded_stride_index((unsigned long)((PlayerRecord *)dungeon_actor_ring_anchor)->selected_floor_entry,
                                         (unsigned long)dungeon_ground_items, 4, 0x40);
        if (found >= 0) {
            positions = dungeon_ground_item_positions;
            entry = positions + found;
            update_map_cell_flags_with_item_limit(entry->x, entry->y, TILE_HAS_ITEM);
            ((u32 *)GAME_STATE->items)[index] = *(u32 *)&temporary_item_record;
        } else {
            ((u32 *)GAME_STATE->items)[index] = *(u32 *)&temporary_item_record;
        }
        *(s32 *)((PlayerRecord *)primary_actor_record)->selected_floor_entry = 0;
    }
    entry_base = (u8 *)GAME_STATE->items;
    narrowed = first << 16;
    narrowed >>= 14;
    address = narrowed + (s32)entry_base;
    narrowed = (u16)second;
    *(s32 *)item_record = 0;
    item_record = (DungeonItemEntry *)address;
    /* BYTES: The game state block is reached through a local page base; naming its member through GAME_STATE changes the compiled unit. */
    entry_base = (u8 *)0x80010000;
    address = narrowed << 16;
    address >>= 14;
    address += (s32)entry_base;
    *(void **)(address + 0x29c) = item_record;
    }
    return item_record;
}
