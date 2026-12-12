#include "common.h"
#include "frontend/card.h"
#include "main/data.h"

typedef struct { u8 bytes[4]; } Bytes4;

/* Initializes four pairs of records from card_frame_pair_record_values and marks the final pair. */
ColorCommand *init_frame_primitive_pairs(ColorCommand *buffer, struct CardDevDialogDisplay *dialog)
{
    Bytes4 values;
    s32 i;
    u32 width;
    u32 height;
    s32 outer_width;
    u32 outer_height;
    ColorCommand *record;

    record = buffer;
    values = *(Bytes4 *)card_frame_pair_record_values;
    width = 2;
    height = 2;
    outer_width = width + 10;
    i = 0;
    do {
        record->width = (width + 8) >> 1;
        record->height = (height + 8) >> 1;
        record->code = 0x48;
        record->color = 0x101010;
        record->flags = values.bytes[i];
        record++;
        record->width = outer_width / 2;
        outer_height = height + 10;
        outer_height &= 0xFFFF;
        record->height = outer_height >> 1;
        record->code = 0x48;
        record->color = 0x101010;
        record->flags = values.bytes[i];
        record++;
        i++;
    } while (i < 4);
    record[-2].flags |= 0x80;
    return record;
}
