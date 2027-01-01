#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/slot_list.h"
#include "slus/card_selection_display_data.h"

/* Give a slot window the normal tint and place its selection marker, shown when show_marker is nonzero and hidden
 * otherwise. */
void card_boot_set_slot_selection_marker(ObjectNodeHeader *object_addr, s32 show_marker) {
    CardSlotWindow *window;
    CardChoiceDisplayNode *marker;

    if (object_addr != NULL) {
        window = NODE_BODY(object_addr);
        marker = window->pointers[BOOT_SLOT_MARKER];
        window->frame_block.words[0] = COLOR_NEUTRAL;
        if (show_marker != 0) {
            marker->draw_commands = menu_right_marker_commands;
        } else {
            marker->draw_commands = NULL;
        }
        marker->block->fields.x = 96;
        marker->block->fields.y = 24;
    }
}
