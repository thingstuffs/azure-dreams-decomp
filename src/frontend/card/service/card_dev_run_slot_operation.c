#include "frontend/card/save_slot.h"
#include "common.h"
#include "frontend/card/decimal_format.h"
#include "frontend/card/service.h"
#include "frontend/card/server_aliases.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "sdk/libetc.h"

/* Delete a slot's save file and wait for the card; for slots below 5 it also clears the cached marker and adds 3 free
 * blocks. Return 1 on success. */
s32 card_dev_run_slot_operation(s32 slot_index)
{
    char path[32];
    s32 count;
    s32 result;

    count = 0;
    card_dev_build_slot_path(path, slot_index);
    _card_wait_80408654(0);
    _card_wait_80408654(1);
    card_dev_drain_hardware_events();
    erase_8007CAE8(path);
    do {
        result = card_devkit_poll_hardware_status_8040153C();
        if (result == 0) {
            count++;
            VSync_800702F0(VSYNC_WAIT_NEXT);
        }
    } while (result == 0);
    printf_8007C040(card_decimal_format, card_counter_label, count);

    if (slot_index < CARD_SLOT_COUNT) {
        s32 channel = card_selected_channel;

        card_slot_header_cache[slot_index].marker = 0;
        dev_card_remaining_8k_blocks[channel != 0] += CARD_SAVE_BLOCKS;
    }
    return result == CARD_EVENT_DONE;
}
