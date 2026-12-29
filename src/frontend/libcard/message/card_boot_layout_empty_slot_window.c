#include "frontend/libcard/display_node.h"
#include "frontend/libcard/slot_list.h"
#include "common.h"

#include "modules/main_server_ship_interfaces.h"
#include "engine/audio/sequence.h"
#include "frontend/libcard/message.h"
#include "main/data.h"
#include "main.h"
#include "engine/text.h"


/* Choose the empty-slot message according to whether at least three blocks are free, then position it, the graphic
 * and the wide panel. */
void card_boot_layout_empty_slot_window(CardSlotWindow *window) {
    CardChoiceDisplayNode *display_entry;
    s32 resource_index;

    display_entry = window->pointers[BOOT_SLOT_TITLE];
    resource_index = (card_boot_get_remaining_block_summary() >= CARD_SAVE_BLOCKS);
    display_entry->draw_commands = decode_fullwidth_text(window->title_glyphs, card_boot_empty_slot_messages[resource_index], GLYPH_LABEL_STYLE);
    display_entry->block->fields.x = 0xF0;
    display_entry->block->fields.y = 0x91;

    display_entry = window->pointers[BOOT_SLOT_GRAPHIC];
    display_entry->block->fields.x = 0x70;
    display_entry->block->fields.y = 0x10;
    display_entry->draw_commands = &card_boot_empty_slot_display_payload;

    display_entry = window->pointers[BOOT_SLOT_WIDE_PANEL];
    display_entry->draw_commands = window->wide_panel;
    display_entry->block->fields.x = 0xAE;
    display_entry->block->fields.y = 0x18;
}
