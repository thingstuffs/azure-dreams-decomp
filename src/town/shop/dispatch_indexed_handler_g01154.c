/* Dispatch indexed handler g01154. */
#include "town/shop/dispatch_indexed_handler_g01154.h"
#include "town/shop/resource_entry_initialization_g01156.h"
#include "town/shop.h"

/* Call the item menu's page change handler number handler_index with the node. */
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
    s32 next_group;
    TownGroupIndex *entry;

    entry = &menu->groups[menu->preset];
    index_result = advance_index_with_directional_clamp(entry->selection, cursor_step, entry->entry_count);
    if (index_result >= entry->entry_count) {
        entry->selection = 0;
        return;
    }
    if (index_result != entry->selection) {
        entry->selection = index_result;
        active_slot = menu->preset;
        next_group = index_result / 10;
        dispatch_entry_change_handler(nodes[active_slot], active_slot);
        if (next_group != entry->page) {
            entry->page = next_group;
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
    s32 updated_value;
    TownGroupIndex *entry;

    entry = &menu->groups[menu->preset];
    updated_value = advance_index_with_directional_clamp(entry->selection - 1, 1, entry->entry_count);
    entry->selection = updated_value;
    entry->page = updated_value / 10;
    selected_index = menu->preset;
    dispatch_entry_change_handler(nodes[selected_index], selected_index);
    refresh_index = menu->preset;
    dispatch_page_change_handler(nodes[refresh_index], refresh_index);
    related_index = menu->destination_index;
    dispatch_page_change_handler(nodes[related_index], related_index);
}
