#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service.h"

/* Lays out three entries of the card window: a line of text chosen by whether at least 3 blocks are free, the fixed
 * title parts and the slot packets. */
void card_dev_layout_title_entries(CardDevMenu10 *window) {
    CardDevMenuEntry *child;
    s32 resource_index;

    child = window->entries[1];
    resource_index = card_dev_get_remaining_block_summary() >= 3;
    child->display.draw_commands = func_80051B50(window->title_text, card_dev_title_text_table[resource_index], 1);
    child->display.block->fields.x = 0xF0;
    child->display.block->fields.y = 0x91;

    child = window->entries[5];
    child->display.block->fields.x = 0x70;
    child->display.block->fields.y = 0x10;
    child->display.draw_commands = &card_dev_title_layout_sprite_commands;

    child = window->entries[7];
    child->display.draw_commands = window->slot_packets;
    child->display.block->fields.x = 0xAE;
    child->display.block->fields.y = 0x18;
}
