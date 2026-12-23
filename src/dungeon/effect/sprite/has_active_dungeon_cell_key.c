#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "dungeon/effect/sprite.h"
/* Returns whether any of the 64 ground-item entries starts with the supplied packed 16-bit key. */
s16 has_active_dungeon_cell_key(s32 key_high, s32 key_low) {
    s32 index;
    s32 key;

    key = (key_high << 8) | (key_low & 0xFF);
    index = 0;
    key &= 0xFFFF;
    for (; index < 0x40; index++) {
        /* BYTES: kind and subtype are compared as one halfword; joined from the two members they are loaded as bytes. */
        if (*(u16 *)&dungeon_ground_items[index] == key) {
            return 1;
        }
    }
    return 0;
}
