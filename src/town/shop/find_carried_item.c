#include "common.h"
#include "town/shop/item_lookup.h"
#include "shared/game_state.h"
#include "town.h"


/* Returns the first carried item with this id and kind, or NULL when there is none. The id comes first. */
DungeonItemEntry *find_carried_item(s32 item_id, s32 item_kind) {
    GameState *table;
    DungeonItemEntry *item;
    s32 i;

    table = GAME_STATE;
    for (i = 0; table->item_list[i] != NULL; i++) {
        item = table->item_list[i];
        if ((item->subtype == item_id) && (item->kind == item_kind)) {
            return item;
        }
    }
    return NULL;
}
