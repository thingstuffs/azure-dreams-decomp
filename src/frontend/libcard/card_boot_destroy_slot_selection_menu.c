#include "common.h"
#include "shared/object_flags.h"
#include "engine/menu.h"
#include "frontend/libcard.h"

/* Releases the backdrop, the panels and the five slots of the menu and asks for its removal, if there is one. */
void card_boot_destroy_slot_selection_menu(ObjectNodeHeader *object) {
    s32 window_index;
    CardSlotMenuState *menu;

    menu = NODE_BODY(object);
    if (object != NULL) {
        set_object_cleanup_flag(menu->backdrop);
        card_boot_destroy_command_panel(menu->command_panel);
        card_boot_destroy_slot_details(menu->slot_details);
        for (window_index = 0; window_index < CARD_SLOT_COUNT; window_index++) {
            card_boot_destroy_slot_window(menu->slots[window_index]);
        }
        object->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}
