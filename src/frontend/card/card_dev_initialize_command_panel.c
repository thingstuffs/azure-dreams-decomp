#include "common.h"
#include "frontend/card.h"
#include "frontend/card/command_panel.h"
#include "frontend/card/server_imports.h"

/* Devkit version of card_boot_init_command_panel: stores the owner, builds the panel's frame and lays out its rows. */
void card_dev_initialize_command_panel(CardDevCommandPanel *panel, struct ObjectNodeHeader *owner) {
    card_dev_set_command_panel_owner(panel, owner);
    card_dev_init_command_panel_frame(&panel->template_node, &panel->template_block, &panel->template_vector);
    card_dev_init_row_panel(panel);
}
