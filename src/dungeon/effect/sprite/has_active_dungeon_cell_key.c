#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "dungeon/effect/sprite.h"
/* Whether one of the 64 items on the floor has this kind and id. */
s16 has_ground_item(s32 item_kind, s32 item_id) {
    s32 index;
    s32 key;

    key = (item_kind << ITEM_KIND_SHIFT) | (item_id & 0xFF);
    index = 0;
    key &= 0xFFFF;
    for (; index < GROUND_ITEM_COUNT; index++) {
        /* BYTES: kind and subtype are compared as one halfword; joined from the two members they are loaded as bytes. */
        if (*(u16 *)&dungeon_ground_items[index] == key) {
            return 1;
        }
    }
    return 0;
}
