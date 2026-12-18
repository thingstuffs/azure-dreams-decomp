#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"




/* Returns the first or second remaining-block count according to the selected card channel. */
s32 card_boot_get_remaining_block_summary(void) {
    s32 *selected_word;

    selected_word = &card_remaining_block_counts[0];
    if (card_selected_channel_alias[0] != 0) {
        selected_word = &card_remaining_block_counts[1];
    }
    return *selected_word;
}
