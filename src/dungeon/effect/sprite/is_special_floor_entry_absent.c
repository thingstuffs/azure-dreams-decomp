#include "shared/monster_ids.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/effect/sprite.h"
#include "shared/item_ids.h"

/* Return 1 if none of the 64 ground items is a Hikewne egg, else 0. */
s16 ground_lacks_hikewne_egg(void) {
    s32 entry_index;
    s32 subtype;
    s32 kind;
    s32 result;
    DungeonItemEntry *table;
    DungeonItemEntry *entry;

    entry_index = GROUND_ITEM_LAST_INDEX;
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
