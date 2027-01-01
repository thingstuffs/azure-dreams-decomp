#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/service.h"
#include "main/data.h"

/* Cache the selected card channel's directory file count and its remaining 8 KiB blocks. */
void card_dev_cache_slot_summary(void) {
    s32 channel;
    s32 entry_count;

    channel = card_selected_channel != DEV_CARD_PORT_ONE;
    entry_count = count_dev_card_entries_matching_search_path();
    dev_card_directory_counts[channel] = entry_count;
    dev_card_remaining_8k_blocks[channel] = card_dev_calc_remaining_8k_blocks(entry_count);
}
