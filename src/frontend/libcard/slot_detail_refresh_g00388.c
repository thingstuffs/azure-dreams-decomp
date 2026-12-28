/* Slot detail refresh. */
#include "frontend/libcard/slot_detail_refresh_g00388.h"
#include "engine/audio/sequence.h"
#include "engine/town.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "main.h"


/* Builds status text and assigns it to two or three display nodes. */
void card_boot_format_empty_slot_guidance(CardBootSlotDetails *panel)
{
    char text_buf[0x40];
    char number_buf[0x10];
    s32 mode_one;
    s32 state;
    s32 below_three;
    s32 selection;
    s32 entry_index;
    s32 node_count;
    SpritePartTexture *first_buffer;
    SpritePartTexture *text_buffer;

    selection = panel->mode;
    mode_one = selection == 1;
    state = card_boot_get_remaining_block_summary();
    if (mode_one != 0 && card_boot_count_cached_slots() == 0) {
        decode_fullwidth_text(panel->text_buffers[0], card_empty_slot_guidance_lines[0], 1);
        text_buffer = panel->text_buffers[1];
        decode_fullwidth_text(text_buffer, card_empty_slot_guidance_lines[1], 1);
        node_count = 2;
    } else {
        below_three = state < 3;
        first_buffer = panel->text_buffers[0];
        if (below_three != 0) {
            u8 **table;
            SpritePartTexture *message_buffer;

            decode_fullwidth_text(first_buffer, card_low_space_heading_message, 1);
            message_buffer = panel->text_buffers[1];
            table = card_low_space_guidance_lines;
            decode_fullwidth_text(message_buffer, table[mode_one], 1);
            decode_fullwidth_text(panel->text_buffers[2], table[2], 1);
            node_count = 3;
        } else {
            u8 **table;
            table = card_available_space_guidance_lines;
            entry_index = mode_one;
            decode_fullwidth_text(first_buffer, table[entry_index], 1);
            format_fullwidth_decimal(state / 3, number_buf);
            strcpy(text_buf, number_buf);
            strcat(text_buf, card_available_slots_suffix_text);
            text_buffer = panel->text_buffers[1];
            decode_fullwidth_text(text_buffer, text_buf, 1);
            node_count = 2;
        }
    }
    {
        s16 node_value;
        s32 node_kind;

        entry_index = 0;
        if (node_count != 0) {
            node_kind = 0xA9;
            node_value = 0x110;
            do {
                CardBootSlotDetailsEntry *node;

                node = panel->pointers[4 + entry_index];
                node->display.draw_commands = panel->text_buffers[entry_index];
                node->display.block->fields.x = node_kind;
                node->display.block->fields.y = node_value;
                entry_index += 1;
                node_value += 0x10;
            } while (entry_index < node_count);
        }
    }
}

/* Initialize two resource buffers and assign them to vertically spaced entries. */
void card_boot_format_default_empty_slot_guidance(CardBootSlotDetails *panel) {
    s32 entry_index;
    s16 x;
    s16 y;
    CardBootSlotDetailsEntry *entry;
    MenuDisplayBlock *position;

    decode_fullwidth_text(panel->text_buffers[0], card_empty_slot_guidance_lines[0], 1);
    decode_fullwidth_text(panel->text_buffers[1], card_empty_slot_guidance_lines[1], 1);
    entry_index = 0;
    x = 0xA9;
    y = 0x110;
    while (entry_index < 2) {
        entry = panel->pointers[4 + entry_index];
        position = entry->display.block;
        entry->display.draw_commands = panel->text_buffers[entry_index];
        position->fields.x = x;
        entry_index += 1;
        entry->display.block->fields.y = y;
        y += 0x10;
    }
}

/* Show the selected slot's details if it holds a save, else the empty slot guidance, using the default version in
 * modes 0 and 2. */
void card_boot_refresh_slot_details(CardBootSlotDetails *panel)
{
    CardSaveSlot *entry_table;
    s32 state;

    entry_table = card_save_slot_metadata;
    if (entry_table[panel->selected_slot].marker != 0) {
        card_boot_format_saved_slot_details(panel);
        return;
    }
    state = panel->mode;
    if ((state != 0) && (state != 2)) {
        card_boot_format_empty_slot_guidance(panel);
        return;
    }
    card_boot_format_default_empty_slot_guidance(panel);
}
