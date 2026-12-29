#include "frontend/libcard/occupied_slot_window_g00386.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "engine/audio/sequence.h"
#include "engine/text.h"
#include "engine/util.h"
#include "main/data.h"

enum { CARD_WINDOW_TOWER_COUNT = 4 };
enum { CARD_WINDOW_DUNGEON_LABEL = 3 };

/* Lay out an occupied slot window: its graphic, the save's title, the tower entry count and the wide panel. */
void card_boot_format_occupied_slot_window(CardSlotWindow *slot_owner) {
    char count_text[8];
    CardChoiceDisplayNode *entry;

    entry = slot_owner->pointers[BOOT_SLOT_GRAPHIC];
    entry->block->fields.x = 0x70;
    entry->block->fields.y = 0x10;
    entry->draw_commands = &card_boot_occupied_slot_display_payload;

    entry = slot_owner->pointers[BOOT_SLOT_TITLE];
    entry->draw_commands = decode_fullwidth_text(slot_owner->title_glyphs, card_save_slot_metadata[slot_owner->slot_index].title, GLYPH_LABEL_STYLE);
    entry->block->fields.x = 0xF0;
    entry->block->fields.y = 0x91;

    entry = slot_owner->pointers[CARD_WINDOW_TOWER_COUNT];
    format_int_space_padded(card_save_slot_metadata[slot_owner->slot_index].tower_entry_count, 4, count_text);
    convert_string_digits_to_small_glyphs(count_text);
    entry->draw_commands = build_positioned_text_glyphs(slot_owner->value_glyphs, count_text, GLYPH_LABEL_STYLE);
    entry->block->fields.x = 0x147;
    entry->block->fields.y = 0x91;

    entry = slot_owner->pointers[BOOT_SLOT_WIDE_PANEL];
    entry->draw_commands = slot_owner->wide_panel;
    entry->block->fields.x = 0xAE;
    entry->block->fields.y = 0x18;
}

/* Add the dungeon save parts to an occupied slot window: its graphic, label and small panel. */
void card_boot_layout_alternate_slot_window(CardSlotWindow *window) {
    CardChoiceDisplayNode *target;

    target = window->pointers[BOOT_SLOT_DUNGEON_GRAPHIC];
    target->block->fields.x = 0xFA;
    target->block->fields.y = 0x10;
    target->draw_commands = &card_boot_alternate_slot_display_payload;

    target = window->pointers[CARD_WINDOW_DUNGEON_LABEL];
    target->draw_commands = decode_fullwidth_text(window->alternate_glyphs, card_alternate_slot_label_message,
                                                  GLYPH_LABEL_STYLE);
    target->block->fields.x = 0x178;
    target->block->fields.y = 0x90;

    target = window->pointers[BOOT_SLOT_SMALL_PANEL];
    target->draw_commands = window->small_panel;
    target->block->fields.x = 0x10C;
    target->block->fields.y = 0x18;
}

/* Fills a slot window: prepares its two panels, then lays out an empty or occupied slot, adding the alternate layout
 * for a dungeon save. */
void card_boot_populate_slot_window_display(CardSlotWindow *window) {
    func_80023BE4(window->wide_panel, 0x80, 0x18);
    func_80023BE4(window->small_panel, 0x2A, 0x14);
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
