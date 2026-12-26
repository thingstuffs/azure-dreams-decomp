#include "shared/monster_ids.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/effect/sprite.h"
#include "shared/item_ids.h"

/* Return whether the 64-entry table lacks the byte pair 1, 0x12. */
s16 ground_items_lack_special_pair(void) {
    s32 entry_index;
    s32 subtype;
    s32 kind;
    s32 result;
    DungeonItemEntry *table;
    DungeonItemEntry *entry;

    entry_index = 0x3F;
    kind = ITEM_KIND_EGG;
    subtype = MONSTER_HIKEWNE;
    table = dungeon_ground_items;
    entry = table + entry_index;
    for (;;) {
        if ((entry->kind != kind) || (entry->subtype != subtype)) {
            entry_index -= 1;
            if (entry_index < 0) {
                result = 1;
            } else {
                entry--;
                continue;
            }
        } else {
            result = 0;
        }
        break;
    }
    return result;
}
