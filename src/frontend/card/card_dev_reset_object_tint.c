#include "common.h"
#include "frontend/card.h"
#include "frontend/card/slot_marker.h"

/* Set the object's default value and clear its linked state if present. */
void card_dev_reset_object_tint(CardDevSlotWindow *window) {
    if (window != NULL) {
        window->body.frame_block.words[0] = 0x606868;
        window->body.entries[9]->display.draw_commands = 0;
    }
}
