#include "sdk/libc.h"
#include "shared/game_state.h"
#include "common.h"
#include "town/shop.h"
#include "town/shop/item.h"


/* Finds the first item with both key bytes within the player's home rank limit, or returns NULL. */
DungeonItemEntry *find_item_by_key_pair(s32 first_key, s32 second_key) {
    u8 last_indices[4];
    s32 index;
    s32 last_index;

    memcpy(last_indices, home_rank_item_last_indices, 4);
    last_index = last_indices[get_player_homerank()];
    for (index = 0; index <= last_index; index++) {
        if (GAME_STATE->storage_items[index].subtype == first_key && GAME_STATE->storage_items[index].kind == second_key) {
            return &GAME_STATE->storage_items[index];
        }
    }
    return 0;
}
