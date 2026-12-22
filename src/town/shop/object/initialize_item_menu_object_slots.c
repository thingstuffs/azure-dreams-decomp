#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/item.h"
#include "town/shop/object.h"
#include "town/shop/position.h"
#include "town/data.h"

/* Initialize four object slots with shared or embedded data and paired offsets. */
void initialize_item_menu_object_slots(ItemMenuObject *object) {
    s32 slot_index;

    for (slot_index = 0; slot_index < 2; slot_index++) {
        object->parts[slot_index]->handler = item_menu_slot_handler_address;
        object->parts[slot_index]->position->x = slot_index << 7;
    }

    initialize_item_menu_panel_rectangle(&object->panel);

    for (slot_index = 2; slot_index < 4; slot_index++) {
        object->parts[slot_index]->handler = &object->panel;
        object->parts[slot_index]->position->x = (slot_index - 2) << 7;
    }

    set_item_menu_entry_coordinates(object);
    layout_item_menu_upper_pair_columns(object->parts);
    layout_item_menu_lower_item_columns(object->parts);
    position_item_menu_side_indicators(object->parts);
    layout_item_menu_lower_pair_columns(object->parts);
    process_item_menu_selected_entry(object);
}
