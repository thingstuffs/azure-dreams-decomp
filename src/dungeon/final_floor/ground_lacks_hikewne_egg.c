#include "shared/monster_ids.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/effect/sprite.h"
#include "shared/item_ids.h"

/* Return 1 if none of the 64 ground items is a Hikewne egg, else 0. */
s16 ground_lacks_hikewne_egg(void) {
    s32 i;

    for (i = GROUND_ITEM_LAST_INDEX; i >= 0; i--) {
        DungeonItemEntry *entry = &dungeon_ground_items[i];

        if (entry->kind == ITEM_KIND_EGG && entry->subtype == MONSTER_HIKEWNE) {
            return 0;
        }
    }
    return 1;
}
