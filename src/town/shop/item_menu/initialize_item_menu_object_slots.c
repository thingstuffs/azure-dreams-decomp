#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/item.h"
#include "town/shop/object.h"
#include "town/shop/position.h"
#include "town/data.h"

/* Initialize four object slots with shared or embedded data and paired offsets. */
void initialize_item_menu_object_slots(ItemMenuObject *object) {
    s32 slot_index;

    for (slot_index = 0; slot_index < ITEM_PART_LEFT_PANEL; slot_index++) {
        object->parts[slot_index]->handler = item_menu_slot_draw_commands;
        object->parts[slot_index]->position->x = slot_index << 7;
    }

    initialize_item_menu_panel_rectangle(&object->panel);

    for (slot_index = ITEM_PART_LEFT_PANEL; slot_index < ITEM_PART_PANELS_END; slot_index++) {
        object->parts[slot_index]->handler = &object->panel;
        object->parts[slot_index]->position->x = (slot_index - ITEM_PART_LEFT_PANEL) << 7;
    }

    position_item_menu_cursors(object);
    layout_item_menu_upper_pair_columns(object->parts);
    layout_item_menu_lower_item_columns(object->parts);
    position_item_menu_side_indicators(object->parts);
    layout_item_menu_lower_pair_columns(object->parts);
    initialize_item_menu_page(object);
}
