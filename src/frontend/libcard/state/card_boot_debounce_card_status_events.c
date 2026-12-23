#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"






/* Track consecutive state samples for a slot and apply state updates. */
s32 card_boot_debounce_card_status_events(void) {
    s32 slot;
    s32 state;

    state = card_boot_dispatch_event_callbacks();
    slot = card_boot_has_selected_channel();
    if (state != 0) {
        if (card_last_status[slot] == state) {
            card_status_repeats[slot]++;
        } else {
            card_status_repeats[slot] = 0;
        }
        card_last_status[slot] = state;
        switch (state) {
        case 1:
        case 2:
            card_filtered_status[slot] = state;
            break;
        case 3:
            if (card_status_repeats[slot] > 10) {
                card_filtered_status[slot] = state;
                card_status_repeats[slot] = 0;
                card_last_status[slot] = 0;
            }
            break;
        case 4:
        case 5:
            card_slot_completion_flags[slot] = 0;
            if (card_status_repeats[slot] > 10) {
                card_filtered_status[slot] = state;
                card_status_repeats[slot] = 0;
                card_last_status[slot] = 0;
            }
            break;
        }
        card_boot_select_channel_mode(slot);
    }
    return state;
}
