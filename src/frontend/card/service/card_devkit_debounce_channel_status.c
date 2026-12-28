#include "common.h"
#include "frontend/card.h"
#include "frontend/card/service.h"
#include "main/data.h"

/* Updates a slot's flag after four repeats of a nonzero state and returns the flag array. */
s32 *card_devkit_debounce_channel_status(void)
{
    s32 current_state;
    s32 slot_index;

    current_state = card_devkit_poll_first_software_event();
    if (current_state != CARD_EVENT_NONE) {
        slot_index = card_dev_get_selected_channel_index();
        if (card_last_polled_channel_event[slot_index] == current_state) {
            card_channel_state_repeat_count[slot_index]++;
        } else {
            card_channel_state_repeat_count[slot_index] = 0;
        }
        card_last_polled_channel_event[slot_index] = current_state;
        if ((current_state == CARD_EVENT_DONE) || (current_state == CARD_EVENT_NEW)) {
            if (card_channel_state_repeat_count[slot_index] >= 4) {
                card_debounced_channel_flags[slot_index] = 1;
            }
        } else if (card_channel_state_repeat_count[slot_index] >= 4) {
            card_debounced_channel_flags[slot_index] = 0;
        }
        toggle_card_selection_state();
    }
    return card_debounced_channel_flags;
}
