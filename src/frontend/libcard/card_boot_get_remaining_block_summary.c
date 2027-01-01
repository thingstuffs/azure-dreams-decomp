#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Returns the first or second remaining-block count according to the selected card channel. */
s32 card_boot_get_remaining_block_summary(void) {
    s32 *free_blocks;

    free_blocks = &card_remaining_block_counts[0];
    if (card_selected_channel_alias[0] != BOOT_CARD_PORT_ONE) {
        free_blocks = &card_remaining_block_counts[1];
    }
    return *free_blocks;
}
