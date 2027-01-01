#include "common.h"
#include "frontend/card.h"
#include "main/data.h"

/* Tint the slot window's frame and show or hide the copy source marker at (102, 24). */
void card_devkit_set_copy_source_marker(CardDevSlotWindow *panel, s32 flag) {
    CardMenuDisplayNode *marker;

    if (panel != NULL) {
        panel->body.frame_block.words[0] = COLOR_NEUTRAL;
        marker = &panel->body.entries[DEV_SLOT_MARKER]->display;
        if (flag != 0) {
            marker->draw_commands = card_dev_saved_slot_marker_commands;
        } else {
            marker->draw_commands = NULL;
        }
        marker->block->fields.x = 102;
        marker->block->fields.y = 24;
    }
}
