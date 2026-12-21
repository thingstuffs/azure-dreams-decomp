#include "town/shop.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/shop/item_menu_scene_state_data.h"

/* Copy the header, initialize 32 entries with conditional flags, append a terminator, and return the original buffer. */
DungeonItemEntry *build_shop_goods_entries(DungeonItemEntry *entries) {
    s32 index;
    s32 marker;
    s32 tail_offset;
    DungeonItemEntry *items;
    DungeonItemEntry *entry;
    DungeonItemEntry *tail_base;
    DungeonItemEntry *tail;

    items = entries;
    *items = monster_shop_goods_list_header;
    index = 1;
    marker = 0x18;
    do {
        entry = items + index;
        entry->kind = marker;
        entry->subtype = index;
        if (get_script_flag_mask(index + GOODS_SAVE_FLG_00) != 0) {
            entry->flags |= 0x80;
        }
        index++;
    } while (index < 0x21);
    tail_base = entries;
    tail_offset = index * 4;
    tail = (DungeonItemEntry *)((u32)tail_offset + (unsigned long)tail_base);
    tail->kind = 0;
    tail->subtype = 0;
    return entries;
}

