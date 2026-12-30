#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"

/* Drain the card events, wait for both card ports and ask again for information on the selected card. */
void card_dev_recheck_selected_channel(void) {
    card_dev_drain_software_events();
    card_server__card_wait(0);
    card_server__card_wait(1);
    card_dev_start_info_request(card_selected_channel);
}
