#include "common.h"
#include "m2c_compat.h"
#include "shared/item_menu.h"
#include "shared/dungeon_item_entries.h"
#include "engine/menu.h"
#include "town/shop/item.h"

/* Fill slots 6 through 15 from the current page of entries, then clear unused slots. */
void populate_item_menu_lower_entries(ItemMenuObject *context) {
    ItemMenuPart *empty_slot;
    ItemMenuPart **slots;
    register s32 entry_index;
    s32 page_index;
    s32 index_offset;
    void *value;
    register s32 has_entry;
    s32 slot_index;
    s32 has_slot;
    DungeonItemEntry *entry;
    ItemMenuPart *slot;
    ItemMenuState *entries;
    ItemMenuObject *ctx = context;

    page_index = ctx->menu->page;
    slot_index = 6;
    index_offset = page_index << 2;
    index_offset += page_index;
    entry_index = index_offset << 1;
    while (1) {
        entries = ctx->menu;
        has_entry = entry_index < entries->count;
        if (has_entry == 0) {
            break;
        }
        entry = entries->entries[entry_index];
        value = lookup_item_category_mapped_value(entry->kind, entry->subtype);
        entry_index += 1;
        slots = ctx->parts;
        slot = slots[slot_index];
        slot_index += 1;
        slot->handler = value;
        has_slot = slot_index < 0x10;
        if (has_slot == 0) {
            break;
        }
    }
    while (slot_index < 0x10) {
        empty_slot = ctx->parts[slot_index];
        slot_index += 1;
        empty_slot->handler = 0;
    }
}
