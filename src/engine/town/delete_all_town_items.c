#include "common.h"
#include "shared/dungeon_item_entries.h"

#include "engine/town.h"
#include "shared/game_state.h"
#include "town/menu/window.h"
#include "town/shop.h"


/* Process the global value repeatedly until it becomes zero. */
void delete_all_town_items(void) {
    if (GAME_STATE->item_list[0] != 0) {
        do {
            /* BYTES: keep the literal address; naming the first list entry through GAME_STATE changes the compiled code of the loop (the unit differs). */
            del_t_item_w_ptr(*(DungeonItemEntry **)0x8001029C);
        } while (*(DungeonItemEntry **)0x8001029C != 0);
    }
}
