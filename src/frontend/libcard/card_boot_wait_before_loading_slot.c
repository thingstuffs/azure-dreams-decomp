#include "shared/object_node.h"
#include "common.h"
#include "shared/widget_views.h"
#include "frontend/libcard.h"
#include "frontend/libcard/resource.h"

/* Decrement the record's countdown and set its pointer when the countdown becomes negative. */
void card_boot_wait_before_loading_slot(CardSlotMenuState *menu) {
    menu->countdown--;
    if (menu->countdown < 0) {
        (NODE_HEADER(menu))->update_callback = &card_boot_load_selected_slot;
    }
}
