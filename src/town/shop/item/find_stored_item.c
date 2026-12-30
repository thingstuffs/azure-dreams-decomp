#include "sdk/libc.h"
#include "shared/game_state.h"
#include "common.h"
#include "town/shop.h"
#include "town/shop/item.h"

/* Returns the first item with this id and kind that is stored at home, or NULL. The rank of the home sets how many places count. */
DungeonItemEntry *find_stored_item(s32 item_id, s32 item_kind) {
    u8 last_indices[4] = { 10, 30, 60 };
    s32 index;
    s32 last_index;

    last_index = last_indices[get_player_homerank()];
    for (index = 0; index <= last_index; index++) {
        if (GAME_STATE->storage_items[index].subtype == item_id && GAME_STATE->storage_items[index].kind == item_kind) {
            return &GAME_STATE->storage_items[index];
        }
    }
    return NULL;
}
