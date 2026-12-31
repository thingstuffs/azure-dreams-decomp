#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* init_card_choice_templates_b is a second copy of init_card_choice_templates. */

/* Store the owner, link the panel's heading templates, and lay out its display. */
void card_boot_init_slot_details(CardBootSlotDetails *panel, ObjectNodeHeader *parent) {
    card_boot_set_slot_details_owner(&panel->parent, parent);
    init_card_choice_templates_b(&panel->heading, &panel->heading_block, &panel->heading_vector);
    card_boot_configure_slot_details_pieces(panel);
}
