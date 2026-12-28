#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "main/data.h"
#include "frontend/libcard/message_dialog.h"

/* Builds four groups of display records and stores the padded layout dimensions. */
void *card_boot_build_message_window_packets(CommandSlot *buffer, CardMessageDialogBody *layout)
{
    u8 ids[4];
    s32 i;
    u32 width;
    s32 height;
    s32 outer_width;
    u32 outer_height;
    CardMenuEntry *entries;
    u32 fill_color;
    CardMenuEntry *entry;
    CommandSlot *command;

    command = buffer;
    __builtin_memcpy(ids, card_dialog_window_packet_tags, sizeof(ids));
    entries = card_menu_entry_values;
    entry = entries + layout->entry_index;
    width = entry->max_line_bytes * 4;
    height = entry->line_count * 17;
    outer_width = width + 10;
    layout->width = width + 8;
    layout->height = height + 8;
    for (i = 0; i < 4; i++) {
        command->color.width = (width + 8) / 2;
        command->color.height = (height + 8) / 2;
        command->color.code = GPU_LINE_F3;
        command->color.color = 0x104058;
        command->color.flags = ids[i];
        command++;
        fill_color = 0x90D0E0;
        command->color.width = outer_width / 2;
        outer_height = height + 10;
        outer_height &= 0xFFFF;
        command->color.height = outer_height >> 1;
        command->color.code = GPU_LINE_F3;
        command->color.color = 0x104058;
        command->color.flags = ids[i];
        command++;
        __builtin_memcpy(command, &card_message_window_fill_template, sizeof(card_message_window_fill_template));
        command->color.color = fill_color;
        command[1].colors.vertex1_color = fill_color;
        command[1].colors.vertex2_color = fill_color;
        command[1].colors.vertex3_color = fill_color;
        command->color.width = (width + 8) / 2;
        command->color.height = (height + 8) / 2;
        command->color.flags = ids[i];
        command += 2;
        /* BYTES: with one store of the colour it is loaded before the loop. */
        fill_color = 0;
    }
    command[-2].color.flags |= DISPLAY_LAST;
    return command;
}
