#include "common.h"
#include "shared/object_flags.h"
#include "engine/menu.h"
#include "frontend/libcard.h"

extern int D_800814A0;

extern void func_80024EEC(void *object);
extern void func_80024184(void *object);

/* Processes the object's linked resources and five handles, then sets its and the global 0x8000 flags. */
void card_boot_destroy_slot_selection_menu(ObjectNodeHeader *object)
{
    ObjectNodeHeader *handle;
    s32 handle_count;
    CardSlotMenuState *state;

    state = NODE_BODY(object);
    if (object != 0) {
        handle_count = 0;
        set_object_cleanup_flag(state->backdrop);
        card_boot_destroy_command_panel(state->command_panel);
        func_80024EEC(state->slot_details);
        do {
            handle = state->slots[handle_count];
            handle_count += 1;
            func_80024184(handle);
        } while (handle_count < 5);
        object->flags |= 0x8000;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}
