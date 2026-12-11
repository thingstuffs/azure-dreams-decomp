#include "frontend/libcard/message_dialog.h"
#include "frontend/libcard/display_node.h"
/* Card boot measure dialog choice word g01029.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:main/func_8000F25C, CL:main/func_8000F300, CL:main/func_8000F33C, CL:main/func_8000F3B4.
 */
#include "frontend/libcard/message/card_boot_measure_dialog_choice_word_g01029.h"
#include "frontend/libcard/message.h"
#include "shared/sprite_part_command.h"

/* Finds a word's byte offset and character count, and counts preceding characters. */
void card_boot_measure_dialog_choice_word(
    u8 *text, s32 word_index, s32 *offset_out, s32 *length_out, s32 *prior_chars_out
    )
{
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
                    text += 2;
                    lead_byte = *text;
                    word_length++;
                    if (lead_byte == scan_space) {
                        break;
                    }
                } while (1);
            }
            byte_offset += word_length * 2;
            word_count++;
            *length_out = word_length;
        } while (word_count <= word_index);
    }
}

/* Initializes a packet for the selected slot and returns the next packet. */
void *card_boot_build_slot_marker_packet(s32 unused, Struct_8000F300 *packet, s32 slot_index) {
    s32 command = 0xA04010;
    u8 flags = packet->unk0;
    void *next_packet;

    packet->unk1 = 0x28;
    packet->unkA = (s8)(slot_index * 8 + 4);
    packet->unkB = 0x13;
    next_packet = packet + 1;
    packet->unk4 = command;
    flags |= 0x80;
    packet->unk0 = flags;
    return next_packet;
}

/* Sets every glyph entry of a dialog line to style 1, then entry_count entries from start_index (the chosen word)
 * to style 0. */
void card_boot_highlight_dialog_text_range(SpritePartTexture *entries, s32 start_index, s32 entry_count) {
    s32 entry_index;
    SpritePartTexture *entry;

    set_style_for_tagged_glyph_entries(entries, 1);
    entry = entries + start_index;
    entry_index = 0;
    if (entry_count > 0) {
        do {
            set_glyph_style_index(entry, 0);
            entry_index += 1;
            entry++;
        } while (entry_index < entry_count);
    }
}

/* Returns four times the column minus half the context width plus the 0xA2 screen offset. */
static __inline__ u32 calculate_x(
    CardMessageDialogBody *context,
    s32 column
    )
{
    u32 x;

    x = (u32)column * 4U;
    x -= (u32)(context->width / 2);
    return x + 0xA2;
}

/* Positions the current record and updates the specified row. */
void card_boot_position_dialog_selection_marker(CardMessageDialogBody *context, s32 column, s32 mode, s32 row, s32 row_value)
{
    CardMessageDialogBody *state = context;
    CardMenuDisplayNode *record;
    void *position;
    u32 x;
    s32 saved_row_value;

    x = calculate_x(state, column);
    position = state->marker_packet;
    record = state->entries[6];
    record->block->fields.x = (s16)x;
    record->block->fields.y =
        (s16)((row * 0x11) - (state->height / 2) + 0x7A);
    saved_row_value = *&row_value;
    card_boot_build_slot_marker_packet((s32)state, position, mode);
    record->payload.word = (s32)(unsigned long)position;
    card_boot_highlight_dialog_text_range(
        (SpritePartTexture *)state->entries[row]->payload.data,
        saved_row_value,
        mode);
}

/* Processes the last word of an enabled table entry for the supplied object. */
void card_boot_update_message_choice_highlight(CardMessageDialogBody *object) {
    CardMessageDialogBody *dialog = object;
    s32 result_first;
    s32 result_second;
    s32 result_third;
    CardMenuEntry *entry;
    s32 last_index;
    s32 table_index;
    CardMenuEntry *table_base;

    table_base = card_menu_entry_values;
    table_index = dialog->entry_index;
    entry = table_base + table_index;
    last_index = entry->line_count - 1;
    if (entry->choice_count != 0) {
        card_boot_measure_dialog_choice_word(entry->words[last_index], dialog->selected_choice, &result_first, &result_second, &result_third);
        card_boot_position_dialog_selection_marker(object, result_first, result_second, last_index, result_third);
    }
}
