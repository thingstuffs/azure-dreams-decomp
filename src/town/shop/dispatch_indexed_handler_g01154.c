#include "town/shop/dispatch_indexed_handler_g01154.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town/shop.h"

void dispatch_page_change_handler(struct ObjectNodeHeader *node, s32 handler_index) {
    DispatchFunc *dispatch_table;
    DispatchFunc *handler_entry;

    dispatch_table = item_menu_page_change_handlers;
    handler_entry = dispatch_table + handler_index;
    (*handler_entry)(node);
}

/* Call the item menu's entry change handler number handler_index with the node. */
void dispatch_entry_change_handler(struct ObjectNodeHeader *node, s32 handler_index) {
    DispatchFunc *dispatch_table;
    DispatchFunc *handler_entry;

    dispatch_table = item_menu_entry_change_handlers;
    handler_entry = dispatch_table + handler_index;
    (*handler_entry)(node);
}

/* Update the active entry index and notify handlers when its index or ten-entry group changes. */
void update_active_entry_and_notify_handlers(ItemMenuInputObject *menu, s32 cursor_step) {
    ObjectNodeHeader **nodes = menu->menus;
    s32 active_slot;
    s32 group_slot;
    s32 index_result;
    s32 next_page;
    StoragePage *entry;

    entry = &menu->groups[menu->preset];
    index_result = advance_index_with_directional_clamp(entry->position, cursor_step, entry->count);
    if (index_result >= entry->count) {
        entry->position = 0;
        return;
    }
    if (index_result != entry->position) {
        entry->position = index_result;
        active_slot = menu->preset;
        next_page = index_result / ITEM_MENU_PAGE_SIZE;
        dispatch_entry_change_handler(nodes[active_slot], active_slot);
        if (next_page != entry->current) {
            entry->current = next_page;
            group_slot = menu->preset;
            dispatch_page_change_handler(nodes[group_slot], group_slot);
        }
    }
}

/* Keep the current group's selection within its item count, update its page and refresh the current and destination
 * menus. */
void clamp_selection_and_refresh_menus(ItemMenuInputObject *menu) {
    ObjectNodeHeader **nodes = menu->menus;
    s32 selected_index;
    s32 refresh_index;
    s32 related_index;
    s32 selection;
    StoragePage *entry;

    entry = &menu->groups[menu->preset];
    selection = advance_index_with_directional_clamp(entry->position - 1, 1, entry->count);
    entry->position = selection;
    entry->current = selection / ITEM_MENU_PAGE_SIZE;
    selected_index = menu->preset;
    dispatch_entry_change_handler(nodes[selected_index], selected_index);
    refresh_index = menu->preset;
    dispatch_page_change_handler(nodes[refresh_index], refresh_index);
    related_index = menu->destination_index;
    dispatch_page_change_handler(nodes[related_index], related_index);
}
