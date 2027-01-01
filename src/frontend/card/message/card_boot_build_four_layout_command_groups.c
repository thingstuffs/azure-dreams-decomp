#include "frontend/card/message_display.h"
#include "sdk/libc.h"
#include "common.h"
#include "frontend/card/message.h"
#include "main/data.h"

/* Builds four groups of drawing commands sized from the selected layout. */
CommandSlot *card_boot_build_four_layout_command_groups(CommandSlot *buffer, CardDevDialogDisplay *layout) {
    u8 corner_flags[4];
    s32 i;
    u32 width;
    u32 height;
    s32 outer_width;
    u32 outer_height;
    CommandSlot *slot;

    slot = buffer;
    memcpy(corner_flags, card_dialog_frame_flags, sizeof(corner_flags));
    i = layout->layout_index;
    width = card_dev_dialog_layouts[i].columns * 12;
    height = card_dev_dialog_layouts[i].line_count * 17;
    outer_width = width + 10;
    layout->width = width + 8;
    layout->height = height + 8;
    for (i = 0; i < 4; i++) {
        slot->color.width = (u16)(width + 8) / 2;
        slot->color.height = (height + 8) / 2;
        slot->color.code = GPU_LINE_F3;
        slot->color.color = 0x101010;
        slot->color.flags = corner_flags[i];
        slot++;
        slot->color.width = outer_width / 2;
        outer_height = height + 10;
        outer_height &= 0xFFFF;
        slot->color.height = outer_height >> 1;
        slot->color.code = GPU_LINE_F3;
        slot->color.color = 0x101010;
        slot->color.flags = corner_flags[i];
        slot++;
        memcpy(slot, &card_dev_dialog_quad_template, sizeof(card_dev_dialog_quad_template));
        slot->color.color = 0x30BFC0;
        slot[1].colors.vertex1_color = 0x30BFC0;
        slot[1].colors.vertex2_color = 0x30BFC0;
        slot[1].colors.vertex3_color = 0x30BFC0;
        slot->color.width = (u16)(width + 8) / 2;
        slot->color.height = (height + 8) / 2;
        slot->color.flags = corner_flags[i];
        slot += DISPLAY_SHADED_SLOTS;
    }
    slot[-2].color.flags |= DISPLAY_LAST;
    return slot;
}
