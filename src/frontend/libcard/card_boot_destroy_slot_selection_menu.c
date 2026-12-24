#include "common.h"
#include "shared/object_flags.h"
#include "engine/menu.h"
#include "frontend/libcard.h"

extern int D_800814A0;

/* Releases the backdrop, the panels and the five slots of the menu and asks for its removal, if there is one. */
void card_boot_destroy_slot_selection_menu(ObjectNodeHeader *object)
{
    s32 handle_count;
    CardSlotMenuState *state;

    state = NODE_BODY(object);
    if (object != 0) {
        set_object_cleanup_flag(state->backdrop);
        card_boot_destroy_command_panel(state->command_panel);
        func_80024EEC(state->slot_details);
        for (handle_count = 0; handle_count < 5; handle_count++) {
            func_80024184(state->slots[handle_count]);
        }
        object->flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}
