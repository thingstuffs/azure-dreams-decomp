#include "frontend/card/server_menu.h"
#include "common.h"
#include "frontend/card.h"

/* Store the save destination screen that created this panel. */
void card_dev_set_save_heading_owner(CardDevMenu4 *panel, struct CardDevSaveDestinationNode *owner) {
    panel->prefix.owner = owner;
}
