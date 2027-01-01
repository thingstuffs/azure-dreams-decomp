#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "main/data.h"
#include "frontend/libcard/message_dialog.h"

/* Builds four groups of display records and stores the padded layout dimensions. */
void *card_boot_build_message_window_packets(CommandSlot *buffer, CardMessageDialogBody *layout) {
    u8 corner_flags[4];
    s32 i;
    u32 width;
    s32 height;
    s32 outer_width;
    u32 outer_height;
    CardMenuEntry *entries;
    u32 color;
    CardMenuEntry *entry;
    CommandSlot *command;

    command = buffer;
    __builtin_memcpy(corner_flags, card_dialog_window_packet_tags, sizeof(corner_flags));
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
        color = command->color.color = BOOT_DIALOG_LINE_RGB;
        command->color.flags = corner_flags[i];
        command++;
        command->color.width = outer_width / 2;
        outer_height = height + 10;
        outer_height &= 0xFFFF;
        command->color.height = outer_height >> 1;
        command->color.code = GPU_LINE_F3;
        command->color.color = color;
        command->color.flags = corner_flags[i];
        command++;
        __builtin_memcpy(command, &card_message_window_fill_template, sizeof(card_message_window_fill_template));
        color = 0x90D0E0;
        command->color.color = color;
        command[1].colors.vertex1_color = color;
        command[1].colors.vertex2_color = color;
        command[1].colors.vertex3_color = color;
        command->color.width = (width + 8) / 2;
        command->color.height = (height + 8) / 2;
        command->color.flags = corner_flags[i];
        command += DISPLAY_SHADED_SLOTS;
    }
    command[-DISPLAY_SHADED_SLOTS].color.flags |= DISPLAY_LAST;
    return command;
}
