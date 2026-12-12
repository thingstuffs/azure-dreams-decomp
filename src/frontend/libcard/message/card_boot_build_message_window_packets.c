#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "main/data.h"
#include "frontend/libcard/message_dialog.h"

typedef struct Bytes4 { u8 bytes[4]; } Bytes4;
typedef struct Bytes24 { u8 bytes[24]; } Bytes24;
extern u8 card_dialog_window_packet_tags[];

/* Builds four groups of display records and stores the padded layout dimensions. */
void *card_boot_build_message_window_packets(ColorCommand *buffer, CardMessageDialogBody *layout_arg)
{
    CardMessageDialogBody *layout = layout_arg;
    Bytes4 record_flags;
    s32 group_index;
    u32 row_count;
    u32 height;
    u32 width;
    s32 outer_width;
    u32 outer_height;
    u32 fill_color;
    s32 entry_index;
    u8 record_tag;
    s32 line_color;
    CardMenuEntry *table_base;
    CardMenuEntry *entry;
    ColorCommand *record;
    u8 *cursor;
    ColorCommand *dimensions;
    ShadedQuadCommand *fill;
    u8 *flags;

    record = buffer;
    record_flags = *(Bytes4 *)card_dialog_window_packet_tags;
    group_index = 0;
    record_tag = 0x48;
    line_color = 0x104058;
    table_base = card_menu_entry_values;
    entry_index = layout->entry_index;
    entry = table_base + entry_index;
    row_count = entry->line_count;
    width = entry->max_chars * 4;
    height = row_count * 0x11 + row_count - row_count;
    outer_width = width + 10;
    layout->width = width + 8;
    layout->height = height + 8;
    cursor = &buffer->flags;
    cursor += height;
    cursor -= height;
    cursor += height;
    cursor -= height;
    dimensions = (ColorCommand *)cursor;
    do {
        dimensions->width = (width + 8) >> 1;
        dimensions->height = (height + 8) >> 1;
        dimensions->code = record_tag;
        dimensions->color = line_color;
        dimensions++;
        fill_color = 0x90D0E0;
        flags = &record_flags.bytes[group_index];
        group_index++;
        record->flags = *flags;
        record++;
        dimensions->width = outer_width / 2;
        outer_height = height + 10;
        outer_height &= 0xFFFF;
        dimensions->height = outer_height >> 1;
        dimensions->code = record_tag;
        dimensions->color = line_color;
        dimensions++;
        record->flags = *flags;
        record++;
        *(Bytes24 *)record = *(Bytes24 *)card_message_window_fill_template;
        fill = (ShadedQuadCommand *)dimensions;
        fill->command.color = fill_color;
        fill->colors.vertex1_color = fill_color;
        fill->colors.vertex2_color = fill_color;
        fill->colors.vertex3_color = fill_color;
        dimensions->width = (width + 8) >> 1;
        dimensions->height = (height + 8) >> 1;
        record->flags = *flags;
        dimensions += 2;
        record += 2;
        fill_color = 0;
    } while (group_index < 4);
    record[-2].flags |= 0x80;
    return record;
}
