#include "common.h"
#include "frontend/libcard/menu_callbacks.h"
#include "frontend/libcard.h"
#include "frontend/libcard/resource.h"

// Copy the callback table locally and invoke the callback selected by the object.
void card_boot_dispatch_selected_menu_action(CardSlotMenuState *menu)
{
    card_boot_menu_action_fn callbacks[4] = {
        card_boot_begin_selected_slot_load, card_boot_select_copy_source_slot,
        card_boot_confirm_selected_slot_deletion, card_boot_begin_selected_slot_load
    };

    callbacks[menu->selected_command](menu);
}
