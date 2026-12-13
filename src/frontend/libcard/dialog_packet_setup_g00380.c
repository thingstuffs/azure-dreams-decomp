/* Dialog packet setup; G00380; inferred-strong; CL/PD joins as listed below, no proven or weak cut crossed */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:main/func_8000F90C, CL:main/func_8000F934, CL:main/func_8000FA30. */
#include "frontend/libcard/dialog_packet_setup_g00380.h"
#include "frontend/libcard.h"

/* Initializes four pairs of records from the value table and returns the buffer end. */
void *card_boot_build_paired_dialog_packets(ColorCommand *buffer, CardMessageDialogBody *unused)
{
    u8 values[4];
    s32 value_index;
    s32 first_width;
    s32 first_height;
    s32 kind;
    s32 line_color;
    s32 second_width;
    s32 second_height;
    ColorCommand *record;
    u8 *value;

    record = buffer;
    __builtin_memcpy(values, card_dialog_window_packet_tags, sizeof(values));
    value_index = 0;
    first_width = 5;
    first_height = first_width;
    kind = 0x48;
    line_color = 0x104058;
    second_width = 6;
    second_height = second_width;
    do {
        record->width = first_width;
        record->height = first_height;
        record->code = kind;
        record->color = line_color;
        value = &values[value_index];
        record->flags = *value;
        record++;
        record->width = second_width;
        record->height = second_height;
        record->code = kind;
        record->color = line_color;
        record->flags = *value;
        record++;
        value_index++;
    } while (value_index < 4);
    record[-2].flags |= 0x80;
    return record;
}

/* Processes the embedded data and then updates the record. */
void card_boot_init_dialog_packets(CardMessageDialogBody *record) {
    card_boot_build_paired_dialog_packets(record->window_packets, record);
    card_boot_center_message_dialog_display(record);
}
