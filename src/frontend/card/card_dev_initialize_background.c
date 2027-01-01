#include "frontend/card.h"
#include "common.h"
#include "frontend/card/server_imports.h"

/*
 * Devkit card screen background setup: stores the owner, sets up the templates from the display blocks, then builds
 * its packets and entries.
 */
void card_dev_initialize_background(CardBackgroundBody *background, ObjectNodeHeader *owner) {
    card_background_set_owner(background, owner);
    init_menu_primitive_settings_b(&background->template_node, &background->template_block,
                                   &background->template_vector);
    card_background_init_components(background);
}
