#include "frontend/libcard/display_node.h"
#include "frontend/libcard/slot_list.h"
#include "common.h"

#include "modules/main_server_ship_interfaces.h"
#include "engine/audio/sequence.h"
#include "frontend/libcard/message.h"
#include "main/data.h"
#include "main.h"


/* Initializes resources and screen positions for three display entries. */
void card_boot_layout_empty_slot_window(CardSlotWindow *window) {
    CardChoiceDisplayNode *display_entry;
    s32 resource_index;

    display_entry = window->pointers[1];
    resource_index = (card_boot_get_remaining_block_summary() >= 3);
    display_entry->draw_commands = decode_fullwidth_text(window->title_glyphs, card_boot_empty_slot_messages[resource_index], 1);
    display_entry->block->fields.x = 0xF0;
    display_entry->block->fields.y = 0x91;

    display_entry = window->pointers[5];
    display_entry->block->fields.x = 0x70;
    display_entry->block->fields.y = 0x10;
    display_entry->draw_commands = &card_boot_empty_slot_display_payload;

    display_entry = window->pointers[7];
    display_entry->draw_commands = window->wide_panel;
    display_entry->block->fields.x = 0xAE;
    display_entry->block->fields.y = 0x18;
}
