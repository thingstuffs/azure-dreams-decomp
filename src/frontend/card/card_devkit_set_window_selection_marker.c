#include "frontend/card/slot_marker.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"

/* Restore the neutral frame tint even when the selection marker is hidden. Place the marker at (96, 24). */
void card_devkit_set_window_selection_marker(CardDevSlotWindow *panel, s32 flag) {
    CardMenuDisplayNode *marker;

    if (panel != NULL) {
        panel->body.frame_block.words[0] = COLOR_NEUTRAL;
        marker = &panel->body.entries[DEV_SLOT_MARKER]->display;
        if (flag != 0) {
            marker->draw_commands = &card_dev_selected_slot_marker_commands;
        } else {
            marker->draw_commands = NULL;
        }
        marker->block->fields.x = 96;
        marker->block->fields.y = 24;
    }
}
