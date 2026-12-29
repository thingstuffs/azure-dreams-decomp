#include "common.h"
#include "shared/item_menu.h"
#include "shared/dungeon_item_entries.h"
#include "engine/menu.h"
#include "town/shop/item.h"

/* Fill slots 6 through 15 from the current page of entries, then clear unused slots. */
void populate_item_menu_icons(ItemMenuObject *menu) {
    ItemMenuPart *empty_slot;
    ItemMenuPart **slots;
    s32 entry_index;
    void *icon;
    s32 has_entry;
    s32 slot_index;
    s32 has_slot;
    DungeonItemEntry *entry;
    ItemMenuPart *slot;
    ItemMenuState *menu_state;

    slot_index = 6;
    entry_index = menu->menu->page * 10;
    while (1) {
        menu_state = menu->menu;
        has_entry = entry_index < menu_state->count;
        if (has_entry == 0) {
            break;
        }
        entry = menu_state->entries[entry_index];
        icon = lookup_item_category_mapped_value(entry->kind, entry->subtype);
        entry_index += 1;
        slots = menu->parts;
        slot = slots[slot_index];
        slot_index += 1;
        slot->handler = icon;
        has_slot = slot_index < 0x10;
        if (has_slot == 0) {
            break;
        }
    }
    while (slot_index < 0x10) {
        empty_slot = menu->parts[slot_index];
        slot_index += 1;
        empty_slot->handler = 0;
    }
}
