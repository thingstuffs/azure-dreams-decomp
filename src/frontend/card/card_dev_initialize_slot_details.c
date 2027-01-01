#include "frontend/card/slot_details.h"
#include "common.h"
#include "town/scene.h"
#include "town/menu.h"

/* Stores the panel's owner, sets up its two display blocks and builds its frame and trim. */
void card_dev_initialize_slot_details(CardDevSlotDetails *panel, ObjectNodeHeader *owner) {
    write_value_through_pointer(panel, owner);
    init_menu_primitive_settings(&panel->template_node, &panel->template_block, &panel->template_vector);
    card_dev_init_slot_details_frame(panel);
}
