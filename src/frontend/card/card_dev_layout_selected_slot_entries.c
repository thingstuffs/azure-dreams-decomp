#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

enum { DEV_SLOT_LABEL = 2 };


/* Lay out an occupied slot's sprite, title, label, tower entry count and display packets. */
void card_dev_layout_occupied_slot_entries(CardDevMenu10 *window) {
    CardDevMenuEntry *element;
    u8 formatted_value[8];

    element = window->entries[5];
    element->display.block->fields.x = 0x70;
    element->display.block->fields.y = 0x10;
    element->display.draw_commands = &card_dev_selected_slot_sprite_commands;

    element = window->entries[1];
    element->display.draw_commands = func_80051B50(window->title_text, card_slot_header_cache[window->slot_index].title, 1);
    element->display.block->fields.x = 0xF0;
    element->display.block->fields.y = 0x91;

    element = window->entries[DEV_SLOT_LABEL];
    element->display.draw_commands = func_80051B50(window->label_text, &card_selected_slot_label_source, 1);
    element->display.block->fields.x = 0x160;
    element->display.block->fields.y = 0x91;

    element = window->entries[4];
    func_80051804(card_slot_header_cache[window->slot_index].tower_entry_count, 4, formatted_value);
    convert_string_digits_to_small_glyphs_80051900(formatted_value);
    element->display.draw_commands = build_positioned_text_glyphs_80051520(window->value_text, formatted_value, 1);
    element->display.block->fields.x = 0x13F;
    element->display.block->fields.y = 0x91;

    element = window->entries[7];
    element->display.draw_commands = window->slot_packets;
    element->display.block->fields.x = 0xAE;
    element->display.block->fields.y = 0x18;
}
