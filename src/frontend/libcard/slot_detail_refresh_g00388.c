/* Slot detail refresh; G00388; inferred-strong; CL/PD joins as listed below, no proven or weak cut crossed */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:main/func_800112D8, CL:main/func_80011390, CL:main/func_80011818, CL:main/func_800119B4, PD:main/image_25c800:800283EC. */
#include "frontend/libcard/slot_detail_refresh_g00388.h"
#include "engine/audio/sequence.h"
#include "engine/town.h"
#include "frontend/libcard.h"
#include "main.h"


/* Builds status text and assigns it to two or three display nodes. */
void card_boot_format_empty_slot_guidance(CardSlotDetails *context)
{
    u8 text_buf[0x40];
    u8 number_buf[0x10];
    s32 mode_one;
    s32 state;
    s32 below_three;
    s32 selection;
    s32 node_count;
    void *first_buffer;
    void *text_buffer;
    s32 text;

    selection = context->mode;
    mode_one = selection == 1;
    state = card_boot_get_remaining_block_summary();
    if (mode_one != 0 && card_boot_count_cached_slots() == 0) {
        decode_fullwidth_text(context->text_buffers[0], card_empty_slot_guidance_lines[0], 1);
        text_buffer = context->text_buffers[1];
        text = (s32)card_empty_slot_guidance_lines[1];
        decode_fullwidth_text(text_buffer, (void *)text, 1);
        node_count = 2;
    } else {
        below_three = state < 3;
        first_buffer = context->text_buffers[0];
        if (below_three != 0) {
            void **table;
            void *message_buffer;
            s32 selected_entry;

            decode_fullwidth_text(first_buffer, card_low_space_heading_message, 1);
            message_buffer = context->text_buffers[1];
            table = card_low_space_guidance_lines;
            selected_entry = mode_one << 2;
            decode_fullwidth_text(message_buffer, *(void **)((u8 *)table + selected_entry), 1);
            decode_fullwidth_text(context->text_buffers[2], table[2], 1);
            node_count = 3;
        } else {
            {
                void **table;
                s32 selected_entry;

                table = card_available_space_guidance_lines;
                selected_entry = mode_one << 2;
                decode_fullwidth_text(first_buffer, *(void **)((u8 *)table + selected_entry), 1);
            }
            format_fullwidth_decimal(state / 3, number_buf);
            strcpy(text_buf, number_buf);
            strcat(text_buf, card_available_slots_suffix_text);
            text_buffer = context->text_buffers[1];
            text = (s32)text_buf;
            decode_fullwidth_text(text_buffer, (void *)text, 1);
            node_count = 2;
        }
    }
    {
        register s32 buffer_offset;
        register s16 node_value;
        s32 node_kind;

        text = 0;
        if (node_count != 0) {
            node_kind = 0xA9;
            node_value = 0x110;
            buffer_offset = 0x84;
            do {
                CardDetailDisplayNode *node;

                node = context->text_nodes[text];
                node->payload.data = (u8 *)context + buffer_offset;
                node->block->fields.x = node_kind;
                node->block->fields.y = node_value;
                buffer_offset += 0x180;
                text += 1;
                node_value += 0x10;
            } while (text < node_count);
        }
    }
}

/* Initialize two resource buffers and assign them to vertically spaced entries. */
void card_boot_format_default_empty_slot_guidance(CardSlotDetails *context) {
    s32 entry_index;
    s16 x;
    s16 y;
    s32 buffer_offset;
    void *buffer;
    CardDetailDisplayNode *entry;
    MenuDisplayBlock *position;
    void *entry_cursor;

    decode_fullwidth_text(context->text_buffers[0], card_empty_slot_guidance_lines[0], 1);
    decode_fullwidth_text(context->text_buffers[1], card_empty_slot_guidance_lines[1], 1);
    entry_index = 0;
    x = 0xA9;
    y = 0x110;
    buffer_offset = 0x84;
    entry_cursor = context;
    do {
        buffer = (u8 *)context + buffer_offset;
        entry = ((CardSlotDetails *)entry_cursor)->text_nodes[0];
        buffer_offset += 0x180;
        position = entry->block;
        entry_cursor = (u8 *)entry_cursor + 4;
        entry->payload.data = buffer;
        position->fields.x = x;
        entry_index += 1;
        entry->block->fields.y = y;
        y += 0x10;
    } while (entry_index < 2);
}

/* Dispatch to a handler based on the object's table entry and state. */
void card_boot_refresh_slot_details(CardSlotDetails *object)
{
    CardSaveSlot *entry_table;
    register s32 state;

    entry_table = card_save_slot_metadata;
    if (entry_table[object->selected_slot].words[0] != 0) {
        card_boot_format_saved_slot_details(object);
        return;
    }
    state = object->mode;
    if ((state != 0) && (state != 2)) {
        card_boot_format_empty_slot_guidance(object);
        return;
    }
    card_boot_format_default_empty_slot_guidance(object);
}
