#include "shared/game_state.h"
#include "common.h"
#include "dungeon/effect/sprite.h"

/* Return whether any of 20 referenced entries matches the combined byte key. */
s32 has_saved_entry_key(s32 key, s32 key_low) {
    s32 entry_index;
    s32 result;

    key = (key << 8) | (key_low & 0xFF);
    entry_index = 0x13;
    key &= 0xFFFF;
    for (;;) {
        result = *(u16 *)GAME_STATE->item_list[entry_index];
        if (result == key) {
            result = 1;
        } else {
            entry_index--;
            if (entry_index < 0) {
                result = 0;
            } else {
                continue;
            }
        }
        break;
    }
    return result;
}
