#include "frontend/libcard/boot_card_server_state.h"
#include "frontend/libcard.h"
#include "common.h"
#include "main.h"



/* Waits for both card channels and requests information for the selected channel. */
void card_boot_recheck_selected_channel(void) {
    card_boot_drain_software_events();
    _card_wait(0);
    _card_wait(1);
    card_boot_request_info(card_selected_channel_alias[0]);
}
