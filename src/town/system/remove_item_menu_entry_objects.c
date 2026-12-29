#include "common.h"
#include "shared/item_menu.h"
#include "slus.h"
#include "town.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"

/*
 * Flags referenced objects for removal across the requested number of entry-table slots, starting
 * at slot 20.
 */
void remove_item_menu_entry_objects(struct ItemMenuPart **entries, s32 entryCount) {
    ItemMenuPart **entryCursor;
    ItemMenuPart *entry;
    s32 endIndex;
    s32 entryIndex;

    entryIndex = ITEM_ROW_TEXT;
    entryCount += ITEM_ROW_TEXT;
    if (entryIndex < entryCount) {
        endIndex = entryCount;
        entryCursor = entries + ITEM_ROW_TEXT;
        do {
            entry = *entryCursor;
            entryCursor += 1;
            entryIndex += 1;
            flag_optional_object_for_removal(entry->handler);
        } while (entryIndex < endIndex);
    }
}
