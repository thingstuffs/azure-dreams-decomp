#include "common.h"
#include "engine/item.h"
#include "shared/item_menu.h"
#include "town/shop/item.h"

/* Gives up to ten rows (parts 26-35) item labels for the entries of the menu's current page. */
void populate_item_menu_page_entries(ItemMenuPart **parts, ItemMenuObject *object) {
    DungeonItemEntry *entry_value;
    s32 entry_index;
    s32 slot_index;
    ItemMenuState *menu;

    entry_index = object->menu->page * 0xA;
    for (slot_index = 26; slot_index < 36; slot_index++, entry_index++) {
        menu = object->menu;
        if (entry_index >= menu->count) {
            break;
        }
        entry_value = menu->entries[entry_index];
        parts[slot_index]->handler = create_item_label(entry_value);
    }
}
