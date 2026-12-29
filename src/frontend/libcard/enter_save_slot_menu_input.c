#include "shared/object_node.h"
#include "main.h"
#include "frontend/libcard/message.h"
#include "common.h"
#include "shared/widget_views.h"
#include "frontend/libcard.h"
#include "frontend/libcard/resource.h"


/* Highlight the selected save slot, recheck the card channel and install the save menu input. */
void enter_save_slot_menu_input(CardSaveMenuBody *menu) {
    card_boot_highlight_selected_save_slot(menu);
    card_boot_recheck_selected_channel();
    NODE_HEADER(menu)->update_callback = card_boot_update_save_slot_menu_input;
}
