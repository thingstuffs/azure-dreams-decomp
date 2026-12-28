/* Clear the selection marker and refresh the card slot window. */

#include "frontend/card.h"
#include "common.h"
#include "frontend/libcard.h"
#include "shared/object_node.h"
#include "frontend/libcard/slot_list.h"

/* Dims the slot window's frame and removes its selection marker. */
void card_boot_clear_slot_selection_marker(struct ObjectNodeHeader *object) {
    CardSlotWindow *window;

    if (object != 0) {
        window = NODE_BODY(object);
        window->frame_block.fields.tint = 0x606868;
        window->pointers[9]->draw_commands = 0;
    }
}

/* Clears the texts and display commands of a slot window and fills it again. */
void card_boot_refresh_slot_window(struct ObjectNodeHeader *object) {
    struct CardSlotWindow *object_data;

    if (object != 0) {
        object_data = NODE_BODY(object);
        card_boot_release_slot_window_texts(object_data);
        card_boot_clear_ten_display_slots(object_data);
        card_boot_populate_slot_window_display(object_data);
    }
}
