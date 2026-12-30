#include "common.h"
#include "frontend/card.h"
#include "frontend/card/slot_marker.h"

/* If the window exists, restore the frame tint to 0x606868 and hide the slot marker. */
void card_dev_reset_object_tint(CardDevSlotWindow *window) {
    if (window != NULL) {
        window->body.frame_block.words[0] = 0x606868;
        window->body.entries[DEV_SLOT_MARKER]->display.draw_commands = NULL;
    }
}
