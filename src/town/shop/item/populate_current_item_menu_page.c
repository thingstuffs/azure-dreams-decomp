#include "common.h"
#include "shared/item_menu.h"
#include "engine/item.h"
#include "engine/util.h"
#include "town/shop/item.h"

/* Clear both item-row groups, then give up to ten rows (parts 16-25) the labels of the current page's entries. */
void populate_current_item_menu_page(ItemMenuObject *menu) {
    s32 conversion_aux;
    ItemMenuPart *output_slot;
    const char *item_data;
    void *label;
    s32 entry_index;
    s32 slot_index;

    slot_index = 0x10;
    clear_item_menu_entry_groups(menu->parts);
    entry_index = menu->menu->page * 0xA;
    while (slot_index < 0x1A && entry_index < menu->menu->count) {
        item_data = get_item_label_and_text_style(menu->menu->entries[entry_index], &conversion_aux);
        entry_index += 1;
        label = create_label_glyph_entries(item_data, conversion_aux);
        output_slot = menu->parts[slot_index];
        slot_index += 1;
        output_slot->handler = label;
    }
}
