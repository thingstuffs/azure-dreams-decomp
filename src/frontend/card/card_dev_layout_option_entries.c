#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "engine/text.h"

/* Places the extra sprite, text line and packet list the slot window shows when the slot's saved mode is not zero. */
void card_dev_layout_dungeon_save_badge(CardDevMenu10 *window) {
    CardDevMenuEntry *entry;

    entry = window->entries[DEV_SLOT_DUNGEON_GRAPHIC];
    entry->display.block->fields.x = 256;
    entry->display.block->fields.y = 16;
    entry->display.draw_commands = &card_dev_slot_option_sprite_commands;

    entry = window->entries[DEV_SLOT_DUNGEON_LABEL];
    entry->display.draw_commands = card_server_decode_fullwidth_text(window->saved_mode_label_glyphs,
                                                                     &card_dev_slot_option_text, CARD_TEXT_NORMAL);
    entry->display.block->fields.x = 385;
    entry->display.block->fields.y = 145;

    entry = window->entries[DEV_SLOT_SMALL_PANEL];
    entry->display.draw_commands = window->saved_mode_panel_packets;
    entry->display.block->fields.x = 274;
    entry->display.block->fields.y = 24;
}
