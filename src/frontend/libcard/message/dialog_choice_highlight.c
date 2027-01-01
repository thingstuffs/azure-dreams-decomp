/* Find the selected word on the last line of a card dialog, set its glyph style and place its highlight. */
#include "frontend/libcard/message_dialog.h"
#include "frontend/libcard/display_node.h"
#include "frontend/libcard/message/dialog_choice_highlight.h"
#include "frontend/libcard/message.h"
#include "shared/sprite_part_command.h"

/* Finds word word_index in two-byte text: gives its byte offset, its length and the characters in earlier words,
 * spaces not counted. */
void card_boot_measure_dialog_choice_word(
    u8 *text, s32 word_index, s32 *offset_out, s32 *length_out, s32 *prior_chars_out) {
    s32 byte_offset;
    s32 word_length;
    s32 word_count;
    s32 space;
    u8 lead_byte;

    byte_offset = 0;
    word_length = byte_offset;
    word_count = word_length;
    *prior_chars_out = 0;
    if (word_index >= 0) {
        space = 0x20;
        do {
            *prior_chars_out += word_length;
            if (*text == space) {
                s32 skip_space = 0x20;
                do {
                    text++;
                    byte_offset++;
                } while (*text == skip_space);
            }
            *offset_out = byte_offset;
            lead_byte = *text;
            word_length = 0;
            if (lead_byte != space) {
                do {
                    s32 scan_space = 0x20;
                    if (lead_byte == 0) {
                        break;
                    }
                    text += TEXT_CELL_BYTES;
                    lead_byte = *text;
                    word_length++;
                    if (lead_byte == scan_space) {
                        break;
                    }
                } while (1);
            }
            byte_offset += word_length * TEXT_CELL_BYTES;
            word_count++;
            *length_out = word_length;
        } while (word_count <= word_index);
    }
}

/* Sets up the highlight box of the chosen word, eight pixels per character plus four wide, and returns the next
 * packet. */
ColorCommand *card_boot_build_choice_highlight_packet(CardMessageDialogBody *dialog, ColorCommand *packet,
                                                      s32 glyph_count) {
    s32 color = 0xA04010;
    u8 flags = packet->flags;
    ColorCommand *next_packet;

    packet->code = GPU_POLY_F4;
    packet->width = glyph_count * 8 + 4;
    packet->height = 19;
    next_packet = packet + 1;
    packet->color = color;
    flags |= DISPLAY_LAST;
    packet->flags = flags;
    return next_packet;
}

/* Sets every glyph entry of a dialog line to style 1, then entry_count entries from start_index (the chosen word)
 * to style 0. */
void card_boot_highlight_dialog_text_range(SpritePartTexture *entries, s32 start_index, s32 entry_count) {
    s32 entry_index;
    SpritePartTexture *entry;

    set_style_for_tagged_glyph_entries(entries, GLYPH_LABEL_STYLE);
    entry = entries + start_index;
    entry_index = 0;
    if (entry_count > 0) {
        do {
            set_glyph_style_index(entry, CARD_TEXT_SELECTED);
            entry_index += 1;
            entry++;
        } while (entry_index < entry_count);
    }
}

/* Returns the screen X of a byte offset in a dialog line: four pixels per byte, less half the dialog width, plus
 * 0xA2. */
static __inline__ u32 compute_dialog_text_x(
    CardMessageDialogBody *dialog,
    s32 byte_offset) {
    u32 x;

    x = byte_offset * 4U;
    x -= dialog->width / 2;
    return x + 0xA2;
}

/* Position and size the selected word's highlight and change the style of its glyphs. */
void card_boot_position_dialog_selection_marker(CardMessageDialogBody *dialog, s32 byte_offset, s32 word_length,
                                                s32 row, s32 prior_chars) {
    CardChoiceDisplayNode *record;
    ColorCommand *highlight_command;
    u32 x;

    x = compute_dialog_text_x(dialog, byte_offset);
    highlight_command = &dialog->marker_packet;
    record = dialog->entries[6];
    record->block->fields.x = x;
    record->block->fields.y =
        ((row * 17) - (dialog->height / 2) + 122);
    card_boot_build_choice_highlight_packet(dialog, highlight_command, word_length);
    record->draw_commands = highlight_command;
    card_boot_highlight_dialog_text_range(
        dialog->entries[row]->draw_commands,
        prior_chars,
        word_length);
}

/* If the message has choices, highlights the selected word on its last line. */
void card_boot_update_message_choice_highlight(CardMessageDialogBody *dialog) {
    s32 word_start;
    s32 word_length;
    s32 chars_before;
    CardMenuEntry *entry;
    s32 last_index;
    s32 table_index;
    CardMenuEntry *table_base;

    table_base = card_menu_entry_values;
    table_index = dialog->entry_index;
    entry = table_base + table_index;
    last_index = entry->line_count - 1;
    if (entry->choice_count != 0) {
        card_boot_measure_dialog_choice_word(entry->lines[last_index], dialog->selected_choice, &word_start,
                                             &word_length, &chars_before);
        card_boot_position_dialog_selection_marker(dialog, word_start, word_length, last_index, chars_before);
    }
}
