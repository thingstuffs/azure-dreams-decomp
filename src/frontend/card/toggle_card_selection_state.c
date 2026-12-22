#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"

/* The store goes through card_selected_channel_store_alias, a second name for card_selected_channel, because
 * one name for both accesses does not match. */

/* Run setup for both indices and replace the stored value with 16 minus itself. */
void toggle_card_selection_state(void) {
    s32 next_value;

    card_dev_drain_hw_events();
    _card_wait_80408654(0);
    _card_wait_80408654(1);
    next_value = 0x10 - card_selected_channel;
    card_selected_channel_store_alias[0] = next_value;
    card_dev_wait_poll_ready(next_value);
}
