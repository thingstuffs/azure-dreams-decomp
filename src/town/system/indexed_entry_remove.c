/* Indexed entry remove and its file-private helper. */
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/game_state.h"
#include "shared/item_ids.h"


/* Frees the familiar record that the item refers to by clearing its species. */
static void clear_item_familiar_species(DungeonItemEntry *item) {
    GameState *page = GAME_STATE;
    page->item_monsters[item->flags & FAMILIAR_RECORD_MASK].species = 0;
}

/* Include the public prototypes after the file-private definition to keep its internal linkage. */
#include "town.h"

/* Removes the indexed item from the list: frees a familiar's snapshot slot, clears the item's first word and closes
 * the gap. */
void remove_selected_entry_from_list(DungeonItemEntry **list, s32 index) {
    DungeonItemEntry **slot;
    DungeonItemEntry *entry;

    slot = &list[index];
    entry = *slot;
    if (entry->kind == ITEM_KIND_FAMILIAR) {
        clear_item_familiar_species(entry);
    }
    *(s32 *)*slot = 0;
    if (*slot != NULL) {
        do {
            slot[0] = slot[1];
            slot++;
        } while (*slot != NULL);
    }
}
