#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"



/* Count the occupied slots by testing the five cached markers. */
s32 card_boot_count_cached_slots(void) {
    s32 i;
    s32 active_count;

    active_count = 0;
    for (i = 0; i < CARD_SLOT_COUNT; i++) {
        if (card_save_slot_metadata[i].marker != 0) {
            active_count += 1;
        }
    }
    return active_count;
}
