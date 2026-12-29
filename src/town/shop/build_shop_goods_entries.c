#include "town/shop.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "town/player/state.h"
#include "town/shop/item_menu_scene_state_data.h"
#include "shared/item_ids.h"

/* Copy the header, initialize 32 entries with conditional flags, append a terminator, and return the original buffer. */
DungeonItemEntry *build_shop_goods_entries(DungeonItemEntry *entries) {
    s32 index;

    entries[0] = furniture_shop_list_header;
    for (index = 1; index < 0x21; index++) {
        entries[index].kind = ITEM_KIND_FURNITURE;
        entries[index].subtype = index;
        if (get_script_flag_mask(index + GOODS_SAVE_FLG_00) != 0) {
            entries[index].flags |= SHOP_ENTRY_UNAVAILABLE;
        }
    }
    entries[index].kind = ITEM_KIND_NONE;
    entries[index].subtype = 0;
    return entries;
}

