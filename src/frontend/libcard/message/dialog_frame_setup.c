/* Dialog packet setup. */
#include "frontend/libcard/message/dialog_frame_setup.h"
#include "frontend/libcard.h"

/* Initializes four pairs of records from the value table and returns the buffer end. */
void *card_boot_build_paired_dialog_packets(CommandSlot *buffer, CardMessageDialogBody *unused) {
    u8 corner_flags[4];
    s32 value_index;
    s32 first_width;
    s32 first_height;
    s32 kind;
    s32 line_color;
    s32 second_width;
    s32 second_height;
    CommandSlot *record;
    u8 *line_flags;

    record = buffer;
    __builtin_memcpy(corner_flags, card_dialog_window_packet_tags, sizeof(corner_flags));
    value_index = 0;
    first_width = 5;
    first_height = first_width;
    kind = GPU_LINE_F3;
    line_color = BOOT_DIALOG_LINE_RGB;
    second_width = 6;
    second_height = second_width;
    for (; value_index < 4; value_index++) {
        record->color.width = first_width;
        record->color.height = first_height;
        record->color.code = kind;
        record->color.color = line_color;
        line_flags = &corner_flags[value_index];
        record->color.flags = *line_flags;
        record++;

        record->color.width = second_width;
        record->color.height = second_height;
        record->color.code = kind;
        record->color.color = line_color;
        record->color.flags = *line_flags;
        record++;
    }
    record[-2].color.flags |= DISPLAY_LAST;
    return record;
}

/* Build the dialog's window packets and centre the window on the display. */
void card_boot_init_dialog_packets(CardMessageDialogBody *dialog) {
    card_boot_build_paired_dialog_packets(dialog->window_packets, dialog);
    card_boot_center_message_dialog_display(dialog);
}
