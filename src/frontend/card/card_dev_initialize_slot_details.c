#include "frontend/card/slot_details.h"
#include "common.h"
#include "town/scene.h"
#include "town/menu.h"

/* Stores the panel's owner, sets up its frame from the two display blocks and places its menu items. */
void card_dev_initialize_slot_details(CardDevSlotDetails *panel, ObjectNodeHeader *owner) {
    write_value_through_pointer(panel, owner);
    initialize_menu_primitive_settings(&panel->template_node, &panel->template_block, &panel->template_vector);
    initialize_menu_item_positions(panel);
}
