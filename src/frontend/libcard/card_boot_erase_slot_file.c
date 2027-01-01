#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"
#include "sdk/libetc.h"

/* Erase a card file and wait; for indices below 5 also clear the marker and refresh the directory, even on failure.
 * Return 1 on success. */
s32 card_boot_erase_slot_file(s32 file_index) {
    char file_path[32];
    s32 erase_status;

    card_boot_build_slot_path(file_path, file_index);
    _card_wait(0);
    _card_wait(1);
    card_boot_drain_hardware_events();
    erase(file_path);
    do {
        erase_status = card_boot_take_hardware_status();
        if (erase_status == CARD_EVENT_NONE) {
            VSync(VSYNC_WAIT_NEXT);
        }
    } while (erase_status == CARD_EVENT_NONE);
    if (file_index < CARD_SLOT_COUNT) {
        card_save_slot_metadata[file_index].marker = 0;
        card_boot_refresh_directory_summary();
    }
    return erase_status == CARD_EVENT_DONE;
}
