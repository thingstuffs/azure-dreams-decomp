#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Store the matching file count and the remaining 8K block count of the selected card channel. */
void card_boot_refresh_directory_summary(void) {
    s32 channel;
    s32 entry_count;

    channel = card_selected_channel_alias[0] != BOOT_CARD_PORT_ONE;
    entry_count = count_entries_matching_search_path();
    card_directory_counts[channel] = entry_count;
    card_remaining_block_counts[channel] = card_boot_calc_remaining_8k_blocks(entry_count);
}
