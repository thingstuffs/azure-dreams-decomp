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
s32 card_dev_run_slot_operation(s32 slot_index) {
    char path[32];
    s32 wait_frames;
    s32 erase_status;

    wait_frames = 0;
    card_dev_build_slot_path(path, slot_index);
    card_server__card_wait(0);
    card_server__card_wait(1);
    card_dev_drain_hardware_events();
    card_server_erase(path);
    do {
        erase_status = card_server_card_boot_take_hardware_status();
        if (erase_status == CARD_EVENT_NONE) {
            wait_frames++;
            card_server_VSync(VSYNC_WAIT_NEXT);
        }
    } while (erase_status == CARD_EVENT_NONE);
    card_server_printf(card_decimal_format, card_counter_label, wait_frames);

    if (slot_index < CARD_SLOT_COUNT) {
        s32 channel = card_selected_channel;

        card_slot_header_cache[slot_index].marker = 0;
        dev_card_remaining_8k_blocks[channel != DEV_CARD_PORT_ONE] += CARD_SAVE_BLOCKS;
    }
    return erase_status == CARD_EVENT_DONE;
}
