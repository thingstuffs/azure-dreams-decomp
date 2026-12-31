#include "frontend/libcard.h"
#include "shared/object_flags.h"
#include "engine/menu.h"

void card_boot_remove_save_menu(ObjectNodeHeader *object) {
    CardSaveMenuBody *menu;
    s32 index;
    menu = NODE_BODY(object);
    if (object != NULL) {
        set_object_cleanup_flag(menu->backdrop);
        card_boot_destroy_slot_details(menu->slot_details);
        card_boot_destroy_save_heading(menu->heading);
        for (index = 0; index < CARD_SLOT_COUNT; index++) {
            ObjectNodeHeader *handle = menu->slots[index];
            card_boot_destroy_slot_window(handle);
        }
        object->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}
