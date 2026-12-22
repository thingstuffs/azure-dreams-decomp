#include "town/shop.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/shop/item_menu_scene_state_data.h"

/* Copy the header, initialize 32 entries with conditional flags, append a terminator, and return the original buffer. */
DungeonItemEntry *build_shop_goods_entries(DungeonItemEntry *entries) {
    s32 index;

    entries[0] = monster_shop_goods_list_header;
    for (index = 1; index < 0x21; index++) {
        entries[index].kind = 0x18;
        entries[index].subtype = index;
        if (get_script_flag_mask(index + GOODS_SAVE_FLG_00) != 0) {
            entries[index].flags |= 0x80;
        }
    }
    entries[index].kind = 0;
    entries[index].subtype = 0;
    return entries;
}

