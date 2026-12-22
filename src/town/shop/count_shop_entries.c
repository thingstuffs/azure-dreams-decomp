#include "shared/town_root.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/shop.h"

/* Count entries in the zero-terminated table. */
s32 count_town_items(void) {
    DungeonItemEntry **entry;
    s32 count;
    GameState *table;

    table = town_scene_root->town_state;
    entry = table->item_list;
    count = 0;
    if (*table->item_list != 0) {
        do {
            entry++;
            count++;
        } while (*entry != 0);
    }
    return count;
}
