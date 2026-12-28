#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/slot_list.h"
#include "slus/card_selection_display_data.h"


/* Give a slot window the normal tint and place its selection marker, shown when enable_table is nonzero and hidden
 * otherwise. */
void card_boot_set_slot_selection_marker(ObjectNodeHeader *object_addr, s32 enable_table) {
    CardSlotWindow *window;
    CardChoiceDisplayNode *marker;

    if (object_addr != 0) {
        window = NODE_BODY(object_addr);
        marker = window->pointers[9];
        window->frame_block.fields.tint = 0x808080;
        if (enable_table != 0) {
            marker->draw_commands = menu_right_marker_commands;
        } else {
            marker->draw_commands = 0;
        }
        marker->block->fields.x = 0x60;
        marker->block->fields.y = 0x18;
    }
}
