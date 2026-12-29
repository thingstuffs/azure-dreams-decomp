#include "common.h"
#include "frontend/card.h"
#include "frontend/card/load.h"
#include "frontend/card/server_aliases.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/*
 * Releases the parts and the five slot windows of the devkit screen where the slot to save to is chosen, and marks the
 * screen for removal.
 */
void card_dev_release_save_destination_parts(ObjectNodeHeader *screen)
{
    CardDevSaveDestinationScreen *body;
    s32 i;

    body = NODE_BODY(screen);
    if (screen != 0) {
        card_dev_mark_node_for_removal(body->background);
        card_dev_refresh_info_object(body->information);
        card_dev_refresh_sme_object(body->slot_display);
        for (i = 0; i < CARD_SLOT_COUNT; i++) {
            card_dev_refresh_slot_window(body->windows[i]);
        }
        screen->flags |= NODE_REMOVE;
        card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
    }
}
