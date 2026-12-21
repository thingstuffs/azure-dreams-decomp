#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "main/data.h"

/* The target recomputes the address separately for the load (into v0) and the
 * store (into at) rather than caching one base register across both accesses.
 * A single C reference to D_804094EC lets gcc's RTL CSE merge those into one
 * cached-register access, which does not match. Declaring a second alias bound
 * to the SAME real address (via the narrow absolute-symbol form) for the store
 * gives gcc two textually distinct expressions, so it emits the two separate
 * lui/lw + lui/sw pairs the target uses. Both names resolve to the identical
 * linked address 0x804094EC; nothing is locally defined/faked. */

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
