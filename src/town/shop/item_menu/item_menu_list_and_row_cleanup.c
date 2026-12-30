/* Closing an item menu list and marking its row objects for removal. */
#include "common.h"
#include "shared/item_menu.h"
#include "shared/object_links.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"
#include "engine/item.h"
#include "slus.h"
#include "shared/object_flags.h"
#include "town/shop/item_menu/item_menu_display_lifecycle.h"
/* Marks the objects referenced by the requested entries, starting at index 20, for removal. */
static void remove_item_menu_entry_objects(struct ItemMenuPart **entries, s32 entryCount) {
    ItemMenuPart *entry;
    s32 endIndex;
    s32 entryIndex;

    entryIndex = ITEM_ROW_TEXT;
    entryCount += ITEM_ROW_TEXT;
    if (entryIndex < entryCount) {
        endIndex = entryCount;
        do {
            entry = entries[entryIndex];
            entryIndex += 1;
            flag_optional_object_for_removal(entry->handler);
        } while (entryIndex < endIndex);
    }
}

void release_item_menu_list_object(ObjectNodeHeader *object) {
    ItemMenuTransition *display;

    if (object != NULL) {
        display = NODE_BODY(object);
        remove_item_menu_entry_objects(display->parts, display->motion.entry_count);
        release_null_terminated_entries(display->allocations);
        NODE_MARK_REMOVE(display);
    }
}
