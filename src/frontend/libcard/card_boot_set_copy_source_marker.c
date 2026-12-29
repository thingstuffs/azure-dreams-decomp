#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/slot_list.h"
#include "slus/item_menu_primary_page_data.h"

/* Set the slot window colour, its optional marker table and the marker position (0x66, 0x18): the copy-source marker
 * of card_boot_refresh_copy_slot_markers. */
void card_boot_set_copy_source_marker(ObjectNodeHeader *object_addr, s32 show_marker) {
    CardSlotWindow *window;
    CardChoiceDisplayNode *marker;

    if (object_addr != 0) {
        window = NODE_BODY(object_addr);
        marker = window->pointers[BOOT_SLOT_MARKER];
        window->frame_block.words[0] = 0x808080;
        if (show_marker != 0) {
            marker->draw_commands = menu_left_marker_commands;
        } else {
            marker->draw_commands = 0;
        }
        marker->block->fields.x = 0x66;
        marker->block->fields.y = 0x18;
    }
}
