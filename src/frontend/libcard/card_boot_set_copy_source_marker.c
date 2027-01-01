#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/slot_list.h"
#include "slus/item_menu_primary_page_data.h"

/* Set the slot window colour, its optional marker table and the marker position (102, 24): the copy-source marker
 * of card_boot_refresh_copy_slot_markers. */
void card_boot_set_copy_source_marker(ObjectNodeHeader *object_addr, s32 show_marker) {
    CardSlotWindow *window;
    CardChoiceDisplayNode *marker;

    if (object_addr != NULL) {
        window = NODE_BODY(object_addr);
        marker = window->pointers[BOOT_SLOT_MARKER];
        window->frame_block.words[0] = COLOR_NEUTRAL;
        if (show_marker != 0) {
            marker->draw_commands = menu_left_marker_commands;
        } else {
            marker->draw_commands = NULL;
        }
        marker->block->fields.x = 102;
        marker->block->fields.y = 24;
    }
}
