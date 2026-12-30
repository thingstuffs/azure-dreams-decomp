#include "common.h"
#include "frontend/card.h"
#include "main/data.h"

/* Initializes four pairs of records from card_dialog_frame_flags and marks the final pair. */
ColorCommand *init_frame_primitive_pairs(ColorCommand *buffer, struct CardDevDialogDisplay *dialog) {
    u8 corner_flags[4];
    s32 i;
    u32 width;
    u32 height;
    s32 outer_width;
    u32 outer_height;
    ColorCommand *record;

    record = buffer;
    __builtin_memcpy(corner_flags, card_dialog_frame_flags, sizeof(corner_flags));
    width = 2;
    height = 2;
    outer_width = width + 10;
    for (i = 0; i < 4; i++) {
        record->width = (width + 8) >> 1;
        record->height = (height + 8) >> 1;
        record->code = GPU_LINE_F3;
        record->color = 0x101010;
        record->flags = corner_flags[i];
        record++;

        record->width = outer_width / 2;
        outer_height = height + 10;
        outer_height &= 0xFFFF;
        record->height = outer_height >> 1;
        record->code = GPU_LINE_F3;
        record->color = 0x101010;
        record->flags = corner_flags[i];
        record++;
    }
    record[-2].flags |= DISPLAY_LAST;
    return record;
}
