#include "common.h"
#include "frontend/card.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"

/* Store the owner, set up the panel display and lay out the three command rows. */
void card_boot_init_command_panel(CardCommandPanelBody *panel, ObjectNodeHeader *owner) {
    card_dev_store_word(&panel->owner, owner);
    func_80023730(&panel->display, &panel->display_block, &panel->display_vector);
    card_boot_layout_command_panel(panel);
}
