#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"


/* Places the extra sprite, text line and packet list the slot window shows when the slot's saved mode is not zero. */
void card_dev_layout_option_entries(CardDevMenu10 *window) {
    CardDevMenuEntry *entry;

    entry = window->entries[6];
    entry->display.block->fields.x = 0x100;
    entry->display.block->fields.y = 0x10;
    entry->display.draw_commands = &card_dev_slot_option_sprite_commands;

    entry = window->entries[3];
    entry->display.draw_commands = func_80051B50(window->option_text, &card_dev_slot_option_text, 1);
    entry->display.block->fields.x = 0x181;
    entry->display.block->fields.y = 0x91;

    entry = window->entries[8];
    entry->display.draw_commands = window->option_packets;
    entry->display.block->fields.x = 0x112;
    entry->display.block->fields.y = 0x18;
}
