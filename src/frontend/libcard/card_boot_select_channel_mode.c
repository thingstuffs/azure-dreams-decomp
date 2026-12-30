#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"



/* Wait for both card slots, select channel 0 or 16 by selected_channel and start an information request. */
void card_boot_select_channel_mode(s32 selected_channel)
{
    s32 *state_base;

    card_boot_drain_software_events();
    _card_wait(0);
    _card_wait(1);
    /* BYTES: Naming the selected channel changes the store sequence. */
    state_base = (s32 *)0x80030000;
    if (selected_channel != 0) {
        state_base[-0x1E0D] = 16;
    } else {
        state_base[-0x1E0D] = 0;
    }

    card_boot_request_info(card_selected_channel_alias[0]);
}
