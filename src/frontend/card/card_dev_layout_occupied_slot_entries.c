#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "engine/text.h"

#define DEV_SLOT_LABEL 2

/* Lay out an occupied slot's sprite, title, label, tower entry count and display packets. */
void card_dev_layout_occupied_slot_entries(CardDevMenu10 *window) {
    CardDevMenuEntry *element;
    u8 formatted_value[8];

    element = window->entries[DEV_SLOT_GRAPHIC];
    element->display.block->fields.x = 112;
    element->display.block->fields.y = 16;
    element->display.draw_commands = &card_dev_selected_slot_sprite_commands;

    element = window->entries[DEV_SLOT_TITLE];
    element->display.draw_commands = card_server_decode_fullwidth_text(
        window->title_text, card_slot_header_cache[window->slot_index].title, CARD_TEXT_NORMAL);
    element->display.block->fields.x = 240;
    element->display.block->fields.y = 145;

    element = window->entries[DEV_SLOT_LABEL];
    element->display.draw_commands =
        card_server_decode_fullwidth_text(window->label_text, &card_selected_slot_label_source, CARD_TEXT_NORMAL);
    element->display.block->fields.x = 352;
    element->display.block->fields.y = 145;

    element = window->entries[DEV_SLOT_TOWER_COUNT];
    card_server_format_int_space_padded(card_slot_header_cache[window->slot_index].tower_entry_count, 4,
                                        formatted_value);
    card_server_convert_string_digits_to_small_glyphs(formatted_value);
    element->display.draw_commands = card_server_build_positioned_text_glyphs(window->value_text, formatted_value,
                                                                              CARD_TEXT_NORMAL);
    element->display.block->fields.x = 319;
    element->display.block->fields.y = 145;

    element = window->entries[DEV_SLOT_WIDE_PANEL];
    element->display.draw_commands = window->slot_packets;
    element->display.block->fields.x = 174;
    element->display.block->fields.y = 24;
}
