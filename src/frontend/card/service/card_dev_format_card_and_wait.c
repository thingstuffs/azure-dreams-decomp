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
    s32 count;
    s32 result;

    count = 0;
    _card_wait_80408654(0);
    _card_wait_80408654(1);
    card_dev_drain_hardware_events();
    card_path = dev_card_paths;
    if (card_index != 0) {
        card_path++;
    }
    format_8007CAA8(*card_path);
    while (1) {
        result = card_devkit_poll_hardware_status_8040153C();
        if (result != 0) {
            break;
        }
        count++;
        VSync_800702F0(VSYNC_WAIT_NEXT);
    }
    printf_8007C040(card_decimal_format, card_counter_label, count);
    if (result != CARD_EVENT_DONE) {
        if (result == CARD_EVENT_TIMEOUT) {
            result = CARD_STATUS_NO_CARD;
        } else {
            result = CARD_STATUS_FAILED;
        }
    }
    return result;
}
