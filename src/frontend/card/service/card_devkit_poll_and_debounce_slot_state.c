#include "common.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card.h"

/* Returns the card's current poll result; separately settles the channel's stable state, after repeats for
 * unformatted, failed or no card. */
s32 card_devkit_poll_and_debounce_slot_state(void) {
    s32 state;
    s32 slot_index;

    state = card_devkit_dispatch_polled_event();
    slot_index = card_dev_get_selected_channel_index();
    if (state != CARD_STATUS_PENDING) {
        if (card_last_polled_slot_state[slot_index] == state) {
            card_slot_state_repeat_count[slot_index]++;
        } else {
            card_slot_state_repeat_count[slot_index] = 0;
        }
        card_last_polled_slot_state[slot_index] = state;
        switch (state) {
        case CARD_STATUS_READY:
        case CARD_STATUS_CHANGED:
            card_stable_slot_state[slot_index] = state;
            break;
        case CARD_STATUS_UNFORMATTED:
            if (card_slot_state_repeat_count[slot_index] >= 4) {
                card_stable_slot_state[slot_index] = state;
            }
            break;
        case CARD_STATUS_FAILED:
        case CARD_STATUS_NO_CARD:
            if (card_slot_state_repeat_count[slot_index] >= 11) {
                card_stable_slot_state[slot_index] = state;
            }
            break;
        default:
            break;
        }
        set_card_selection_state(slot_index);
    }
    return state;
}
