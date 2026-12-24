/* Indexed entry remove and its file-private helper. */
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "shared/item_ids.h"


/* Clears the byte at 0x80010303 plus 0x54 times the low five bits of record byte 3. */
static void clear_indexed_table_flag(DungeonItemEntry *item) {
    GameState *page = GAME_STATE;
    page->item_monsters[item->flags & FAMILIAR_RECORD_MASK].species = 0;
}

/* Include the public prototypes after the file-private definition to keep its internal linkage. */
#include "town.h"

/* Clears the selected item, releases its ITEM_KIND_FAMILIAR table flag, and compacts the pointer list. */
void remove_selected_entry_from_list(DungeonItemEntry **list, s32 index) {
    DungeonItemEntry **slot;
    DungeonItemEntry *entry;

    slot = &list[index];
    entry = *slot;
    if (entry->kind == ITEM_KIND_FAMILIAR) {
        clear_indexed_table_flag(entry);
    }
    *(s32 *)*slot = 0;
    if (*slot != NULL) {
        do {
            slot[0] = slot[1];
            slot++;
        } while (*slot != NULL);
    }
}
