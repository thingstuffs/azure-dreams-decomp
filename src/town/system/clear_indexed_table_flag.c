#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "town.h"

/* Clears the table byte selected by the record's five-bit index. */
void clear_indexed_table_flag(DungeonItemEntry *item) {
    GameState *page = GAME_STATE;
    page->item_monsters[item->flags & 0x1F].species = 0;
}
