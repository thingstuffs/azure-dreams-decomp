#include "shared/game_state.h"
#include "common.h"
#include "dungeon/effect/sprite.h"

/* Whether one of the 20 carried items has this kind and id. */
s16 has_inventory_item(s32 kind_or_key, s32 item_id) {
    s32 entry_index;

    /* kind_or_key comes in as the kind */
    kind_or_key = (kind_or_key << ITEM_KIND_SHIFT) | (item_id & 0xFF);
    entry_index = CARRIED_ITEM_LAST_INDEX;
    kind_or_key &= 0xFFFF;
    for (; entry_index >= 0; entry_index--) {
        /* BYTES: kind and subtype are compared as one halfword; joined from the two members they are loaded as bytes. */
        if (*(u16 *)GAME_STATE->item_list[entry_index] == kind_or_key) {
            return 1;
        }
    }
    return 0;
}
