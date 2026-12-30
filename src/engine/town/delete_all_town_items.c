#include "common.h"
#include "shared/dungeon_item_entries.h"

#include "engine/town.h"
#include "shared/game_state.h"
#include "town/menu/window.h"
#include "town/shop.h"

/* Delete the first town item repeatedly until the list is empty. */
void remove_all_town_items(void) {
    if (GAME_STATE->item_list[0] != NULL) {
        DungeonItemEntry **entry_slot = &GAME_STATE->item_list[0];

        do {
            del_t_item_w_ptr(*entry_slot);
        } while (*entry_slot != NULL);
    }
}
