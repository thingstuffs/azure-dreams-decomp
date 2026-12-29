#include "common.h"
#include "frontend/card.h"

/* Initialize seven entries with layout values and pointers into the background. */
void card_background_layout_entries(CardBackgroundBody *background) {
    CardDevMenuEntry *entry;
    CommandSlot *shared_packets;

    entry = background->entry_table[0];
    entry->display.block->fields.x = 6;
    entry->display.block->fields.y = 0x10;
    entry->display.draw_commands = background->base_fan_packets;

    entry = background->entry_table[5];
    entry->display.block->fields.x = 0;
    entry->display.block->fields.y = 0;
    entry->display.draw_commands = background->alternate_packets;

    entry = background->entry_table[6];
    entry->display.block->fields.x = 0x68;
    entry->display.block->fields.y = 0;
    entry->display.draw_commands = background->selected_packets;

    entry = background->entry_table[1];
    entry->display.block->fields.x = 0xA0;
    shared_packets = background->shared_packets;
    entry->display.block->fields.y = 0x70;
    entry->display.draw_commands = shared_packets;

    entry = background->entry_table[2];
    entry->display.block->fields.x = 0;
    entry->display.block->fields.y = 0x70;
    entry->display.draw_commands = shared_packets;

    entry = background->entry_table[3];
    entry->display.block->fields.x = 0xA0;
    entry->display.block->fields.y = 0;
    entry->display.draw_commands = shared_packets;

    entry = background->entry_table[4];
    entry->display.block->fields.x = 0;
    entry->display.block->fields.y = 0;
    entry->display.draw_commands = shared_packets;
}
