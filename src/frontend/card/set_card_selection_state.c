#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/server_aliases.h"

/* The devkit card server waits on both ports, selects the second channel (16) or first (0) and retries the info
 * request until accepted, leaving it pending. card_dev_recheck_selected_channel reuses the selection.
 * toggle_card_selection_state switches it. */
void set_card_selection_state(s32 select_second) {
    card_dev_drain_software_events();
    card_server__card_wait(0);
    card_server__card_wait(1);
    if (select_second) {
        card_selected_channel = DEV_CARD_PORT_TWO;
    } else {
        card_selected_channel = DEV_CARD_PORT_ONE;
    }
    card_dev_start_info_request(card_selected_channel);
}
