#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/service.h"
#include "engine/text.h"

/* Lays out three entries of the card window: a line of text chosen by whether at least 3 blocks are free, the fixed
 * title parts and the slot packets. */
void card_dev_layout_title_entries(CardDevMenu10 *window) {
    CardDevMenuEntry *child;
    s32 resource_index;

    child = window->entries[DEV_SLOT_TITLE];
    resource_index = card_dev_get_remaining_block_summary() >= CARD_SAVE_BLOCKS;
    child->display.draw_commands = func_80051B50(window->title_text, card_dev_title_text_table[resource_index],
                                                 CARD_TEXT_NORMAL);
    child->display.block->fields.x = 0xF0;
    child->display.block->fields.y = 0x91;

    child = window->entries[DEV_SLOT_GRAPHIC];
    child->display.block->fields.x = 0x70;
    child->display.block->fields.y = 0x10;
    child->display.draw_commands = &card_dev_title_layout_sprite_commands;

    child = window->entries[DEV_SLOT_WIDE_PANEL];
    child->display.draw_commands = window->slot_packets;
    child->display.block->fields.x = 0xAE;
    child->display.block->fields.y = 0x18;
}
