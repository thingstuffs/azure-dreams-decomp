#include "common.h"
#include "frontend/card.h"

#include "frontend/libcard/message.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"

/* Store the owner, set up the panel display and lay out the three command rows. */
void card_boot_init_command_panel(CardCommandPanelBody *panel, ObjectNodeHeader *owner) {
    card_boot_set_command_panel_owner(&panel->owner, owner);
    init_card_continue_templates(&panel->display, &panel->display_block, &panel->display_vector);
    card_boot_layout_command_panel(panel);
}
