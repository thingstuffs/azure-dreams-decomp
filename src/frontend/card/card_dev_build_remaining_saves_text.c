#include "frontend/card/slot_details.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "sdk/memory.h"
#include "engine/text.h"

/* Show a two-line warning below three free blocks. Otherwise show how many three-block saves fit on the card. */
void card_dev_build_remaining_saves_text(CardDevSlotDetails *panel) {
    s32 free_blocks;
    u8 count_text[64];
    u8 number_text[16];
    u8 *count_text_ptr;
    u8 *number_text_ptr;
    s32 line_index;
    CardDevMenuEntry *text_entry;
    void *join_dst;
    void *join_src;

    free_blocks = card_dev_get_remaining_block_summary();
    if (free_blocks < CARD_SAVE_BLOCKS) {
        card_server_decode_fullwidth_text(panel->text_buffers[CARD_TEXT_TITLE], card_dev_low_blocks_top_message,
                                          CARD_TEXT_NORMAL);
        join_dst = panel->text_buffers[CARD_TEXT_FIXED];
        join_src = card_dev_low_blocks_bottom_message;
    } else {
        memcpy(count_text, &card_dev_remaining_saves_lead_message, 5);
        number_text_ptr = number_text;
        card_server_format_fullwidth_decimal(free_blocks / CARD_SAVE_BLOCKS, number_text_ptr);
        count_text_ptr = count_text;
        card_server_strcat(count_text_ptr, number_text_ptr);
        card_server_strcat(count_text_ptr, card_dev_remaining_saves_suffix_text);
        join_dst = panel->text_buffers[CARD_TEXT_TITLE];
        join_src = count_text_ptr;
    }
    card_server_decode_fullwidth_text(join_dst, join_src, CARD_TEXT_NORMAL);
    line_index = 0;
    while (free_blocks < CARD_SAVE_BLOCKS ? line_index < 2 : line_index < 1) {
        text_entry = panel->entries[CARD_DETAIL_TITLE + line_index];
        text_entry->display.draw_commands = panel->text_buffers[line_index];
        text_entry->display.block->fields.x = 169;
        text_entry->display.block->fields.y = (line_index * 16) + 272;
        line_index += 1;
    }
}
