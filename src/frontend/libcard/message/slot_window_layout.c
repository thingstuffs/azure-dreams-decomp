/* Lay out a save slot and add the dungeon label and panel for a dungeon save. */
#include "frontend/libcard/message/slot_window_layout.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "engine/audio/sequence.h"
#include "engine/text.h"
#include "engine/util.h"
#include "main/data.h"

#define CARD_WINDOW_DUNGEON_LABEL 3

/* Lay out an occupied slot window: its graphic, the save's title, the tower entry count and the wide panel. */
void card_boot_format_occupied_slot_window(CardSlotWindow *window) {
    char count_text[8];
    CardChoiceDisplayNode *entry;

    entry = window->pointers[BOOT_SLOT_GRAPHIC];
    entry->block->fields.x = 112;
    entry->block->fields.y = 16;
    entry->draw_commands = &card_boot_occupied_slot_display_payload;

    entry = window->pointers[BOOT_SLOT_TITLE];
    entry->draw_commands = decode_fullwidth_text(
        window->title_glyphs, card_save_slot_metadata[window->slot_index].player_name, GLYPH_LABEL_STYLE);
    entry->block->fields.x = 240;
    entry->block->fields.y = 145;

    entry = window->pointers[BOOT_SLOT_TOWER_COUNT];
    format_int_space_padded(card_save_slot_metadata[window->slot_index].tower_entry_count, 4, count_text);
    convert_string_digits_to_small_glyphs(count_text);
    entry->draw_commands = build_positioned_text_glyphs(window->tower_count_glyphs, count_text, GLYPH_LABEL_STYLE);
    entry->block->fields.x = 327;
    entry->block->fields.y = 145;

    entry = window->pointers[BOOT_SLOT_WIDE_PANEL];
    entry->draw_commands = window->wide_panel;
    entry->block->fields.x = 174;
    entry->block->fields.y = 24;
}

/* Add the dungeon save parts to an occupied slot window: its graphic, label and small panel. */
void card_boot_layout_alternate_slot_window(CardSlotWindow *window) {
    CardChoiceDisplayNode *target;

    target = window->pointers[BOOT_SLOT_DUNGEON_GRAPHIC];
    target->block->fields.x = 250;
    target->block->fields.y = 16;
    target->draw_commands = &card_boot_alternate_slot_display_payload;

    target = window->pointers[CARD_WINDOW_DUNGEON_LABEL];
    target->draw_commands = decode_fullwidth_text(window->dungeon_label_glyphs, card_alternate_slot_label_message,
                                                  GLYPH_LABEL_STYLE);
    target->block->fields.x = 376;
    target->block->fields.y = 144;

    target = window->pointers[BOOT_SLOT_SMALL_PANEL];
    target->draw_commands = window->small_panel;
    target->block->fields.x = 268;
    target->block->fields.y = 24;
}

/* Fills a slot window: prepares its two panels, then lays out an empty or occupied slot, adding the alternate layout
 * for a dungeon save. */
void card_boot_populate_slot_window_display(CardSlotWindow *window) {
    card_boot_set_centered_rectangle_b(window->wide_panel, 128, 24);
    card_boot_set_centered_rectangle_b(window->small_panel, 42, 20);
    if (card_save_slot_metadata[window->slot_index].marker != 0) {
        card_boot_format_occupied_slot_window(window);
        if (card_save_slot_metadata[window->slot_index].saved_mode.parts.dungeon_save_marker != 0) {
            card_boot_layout_alternate_slot_window(window);
            return;
        }
    } else {
        card_boot_layout_empty_slot_window(window);
    }
}
