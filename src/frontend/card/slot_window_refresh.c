/* Clear the selection marker and refresh the card slot window. */

#include "frontend/card.h"
#include "common.h"
#include "frontend/libcard.h"
#include "shared/object_node.h"
#include "frontend/libcard/slot_list.h"

/* Dims the slot window's frame and removes its selection marker. */
void card_boot_clear_slot_selection_marker(struct ObjectNodeHeader *object) {
    CardSlotWindow *window;

    if (object != NULL) {
        window = NODE_BODY(object);
        window->frame_block.words[0] = 0x606868;
        window->pointers[BOOT_SLOT_MARKER]->draw_commands = NULL;
    }
}

/* Clears the texts and display commands of a slot window and fills it again. */
void card_boot_refresh_slot_window(struct ObjectNodeHeader *object) {
    struct CardSlotWindow *window;

    if (object != NULL) {
        window = NODE_BODY(object);
        card_boot_release_slot_window_texts(window);
        card_boot_clear_ten_display_slots(window);
        card_boot_populate_slot_window_display(window);
    }
}
