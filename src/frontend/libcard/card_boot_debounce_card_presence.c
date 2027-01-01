#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Updates the indexed flag after four consecutive repeats of a nonzero state. */
struct CardChooserPresence *card_boot_debounce_card_presence(void) {
    s32 event;
    s32 channel;

    event = card_boot_poll_software_events();
    if (event != CARD_EVENT_NONE) {
        channel = card_boot_get_selected_channel_index();
        if (card_last_presence_event[channel] == event) {
            card_presence_repeats[channel]++;
        } else {
            card_presence_repeats[channel] = 0;
        }
        card_last_presence_event[channel] = event;
        if (event == CARD_EVENT_DONE || event == CARD_EVENT_NEW) {
            s32 *repeat_count;

            repeat_count = &card_presence_repeats[channel];
            if (*repeat_count >= 4) {
                card_presence_flags.present[channel] = CARD_PORT_PRESENT;
                *repeat_count = 0;
                card_last_presence_event[channel] = CARD_EVENT_NONE;
            }
        } else {
            s32 *repeat_count;

            card_slot_completion_flags[channel] = BOOT_CARD_LOAD_NEEDED;
            repeat_count = &card_presence_repeats[channel];
            if (*repeat_count >= 4) {
                card_presence_flags.present[channel] = CARD_PORT_ABSENT;
                *repeat_count = 0;
                card_last_presence_event[channel] = CARD_EVENT_NONE;
            }
        }
        card_boot_toggle_channel();
    }
    return &card_presence_flags;
}
