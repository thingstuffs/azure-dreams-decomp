/* Recovered retail twin. */
#include "common.h"
#include "town/shop/item_lookup.h"
#include "shared/game_state.h"
#include "town.h"


/* Returns the first carried item matching both kind and type, or NULL when no item matches. */
DungeonItemEntry *find_item_by_kind_and_type(s32 item_kind, s32 item_type) {
    GameState *table;
    DungeonItemEntry *item;
    s32 i;

    table = GAME_STATE;
    for (i = 0; table->item_list[i] != NULL; i++) {
        item = table->item_list[i];
        if ((item->subtype == item_kind) && (item->kind == item_type)) {
            return item;
        }
    }
    return NULL;
}
