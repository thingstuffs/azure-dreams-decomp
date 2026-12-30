#include "shared/dungeon_item_entries.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"
#include "engine/item.h"
#include "shared/record_ptrs.h"
#include "town/scene/active_object_records_g00710.h"

/* Copy the sell list header and inventory items, flag items with zero base sell price as unavailable and append a
 * zero terminator. */
DungeonItemEntry *copy_item_list_and_mark_unavailable(DungeonItemEntry *buffer) {
    ItemCategory *categories;
    DungeonItemEntry **entry_ptr;
    DungeonItemEntry *write_ptr;
    GameState *game;
    TownResourceContext *root;

    root = town_scene_root;
    categories = root->links->item_categories;
    *buffer = sell_list_header;

    root = town_scene_root;
    game = root->town_state;
    entry_ptr = game->item_list;
    write_ptr = buffer + 1;
    if (*entry_ptr != NULL) {
        do {
            DungeonItemEntry *item = *entry_ptr;

            *write_ptr = *item;
            if ((s16)categories[write_ptr->kind].records.full[write_ptr->subtype].base_sell_price == 0) {
                write_ptr->flags |= SHOP_ENTRY_UNAVAILABLE;
            }
            entry_ptr++;
            write_ptr++;
        } while (*entry_ptr != NULL);
    }
    *(s32 *)write_ptr = 0;
    return buffer;
}
