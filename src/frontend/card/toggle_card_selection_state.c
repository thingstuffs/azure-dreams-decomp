#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"


/* Run setup for both indices and replace the stored value with 16 minus itself. */
void toggle_card_selection_state(void) {
    card_dev_drain_hw_events();
    _card_wait_80408654(0);
    _card_wait_80408654(1);
    card_selected_channel = 0x10 - card_selected_channel;
    card_dev_wait_poll_ready(card_selected_channel);
}
