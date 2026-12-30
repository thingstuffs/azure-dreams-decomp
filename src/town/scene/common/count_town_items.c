#include "shared/town_root.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/shop.h"

/* Count entries in the zero-terminated table. */
s32 count_town_items(void) {
    DungeonItemEntry **entry;
    s32 count;
    GameState *game;

    game = town_scene_root->town_state;
    entry = game->item_list;
    count = 0;
    if (*game->item_list != NULL) {
        do {
            entry++;
            count++;
        } while (*entry != NULL);
    }
    return count;
}
