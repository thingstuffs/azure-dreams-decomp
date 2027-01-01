#include "common.h"
#include "frontend/card/decimal_format.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card.h"
#include "sdk/libetc.h"

/* Formats the card in the given slot and waits. Returns CARD_EVENT_DONE, CARD_STATUS_NO_CARD on a timeout, else
 * CARD_STATUS_FAILED. */
s32 card_dev_format_card_and_wait(s32 card_index) {
    const char **card_path;
    s32 wait_frames;
    s32 status;

    wait_frames = 0;
    card_server__card_wait(0);
    card_server__card_wait(1);
    card_dev_drain_hardware_events();
    card_path = dev_card_paths;
    if (card_index != 0) {
        card_path++;
    }
    card_server_format(*card_path);
    while (1) {
        status = card_server_card_boot_take_hardware_status();
        if (status != CARD_EVENT_NONE) {
            break;
        }
        wait_frames++;
        card_server_VSync(VSYNC_WAIT_NEXT);
    }
    card_server_printf(card_decimal_format, card_counter_label, wait_frames);
    if (status != CARD_EVENT_DONE) {
        if (status == CARD_EVENT_TIMEOUT) {
            status = CARD_STATUS_NO_CARD;
        } else {
            status = CARD_STATUS_FAILED;
        }
    }
    return status;
}
