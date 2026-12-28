#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"


/* Switches the selected card channel to the other memory card slot, waiting on both cards first and on the new one
 * after. */
void toggle_card_selection_state(void) {
    card_dev_drain_software_events();
    _card_wait_80408654(0);
    _card_wait_80408654(1);
    card_selected_channel = 0x10 - card_selected_channel;
    card_dev_start_info_request(card_selected_channel);
}
