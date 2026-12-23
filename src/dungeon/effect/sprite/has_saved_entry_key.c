#include "shared/game_state.h"
#include "common.h"
#include "dungeon/effect/sprite.h"

/* Return whether any of 20 referenced entries matches the combined byte key. */
s16 has_saved_entry_key(s32 key, s32 key_low) {
    s32 entry_index;

    key = (key << 8) | (key_low & 0xFF);
    entry_index = 0x13;
    key &= 0xFFFF;
    for (; entry_index >= 0; entry_index--) {
        /* BYTES: kind and subtype are compared as one halfword; joined from the two members they are loaded as bytes. */
        if (*(u16 *)GAME_STATE->item_list[entry_index] == key) {
            return 1;
        }
    }
    return 0;
}
