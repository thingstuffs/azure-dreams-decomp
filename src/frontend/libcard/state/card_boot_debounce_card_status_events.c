#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Poll the card status and keep a filtered copy per channel: bad states count only after more than ten repeats.
 * Return the raw status. */
s32 card_boot_debounce_card_status_events(void) {
    s32 slot;
    s32 state;

    state = card_boot_dispatch_event_callbacks();
    slot = card_boot_get_selected_channel_index();
    if (state != CARD_STATUS_PENDING) {
        if (card_last_status[slot] == state) {
            card_status_repeats[slot]++;
        } else {
            card_status_repeats[slot] = 0;
        }
        card_last_status[slot] = state;
        switch (state) {
        case CARD_STATUS_READY:
        case CARD_STATUS_CHANGED:
            card_filtered_status[slot] = state;
            break;
        case CARD_STATUS_UNFORMATTED:
            if (card_status_repeats[slot] > 10) {
                card_filtered_status[slot] = state;
                card_status_repeats[slot] = 0;
                card_last_status[slot] = 0;
            }
            break;
        case CARD_STATUS_NO_CARD:
        case CARD_STATUS_FAILED:
            card_slot_completion_flags[slot] = BOOT_CARD_LOAD_NEEDED;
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
