#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "dungeon/effect/sprite.h"
/* Returns whether any of the 64 ground-item entries starts with the supplied packed 16-bit key. */
s32 has_active_dungeon_cell_key(s32 key_high, s32 key_low) {
    s32 index;
    s32 key;
    DungeonItemEntry *entry;

    key = (key_high << 8) | (key_low & 0xFF);
    index = 0;
    key &= 0xFFFF;
    entry = dungeon_ground_items;
    while (index < 0x40) {
        if (*(u16 *)entry == key) {
            return 1;
        }
        index++;
        entry++;
    }
    return 0;
}
