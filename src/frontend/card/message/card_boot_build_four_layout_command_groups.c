#include "frontend/card/message_display.h"
#include "sdk/libc.h"
#include "common.h"
#include "m2c_compat.h"
#include "frontend/card/message.h"
#include "main/data.h"

/* Builds four groups of drawing commands sized from the selected layout. */
ColorCommand *card_boot_build_four_layout_command_groups(ColorCommand *buffer, CardDevDialogDisplay *layout) {
    u32 command_ids;
    u32 ids_limit;
    s32 width_extent;
    s32 layout_offset;
    s32 layout_index;
    s32 height_extent;
    s32 outer_height;
    u32 height;
    u32 width;
    u32 half_height;
    u32 half_width;
    s32 outer_half_width;
    u32 opcode;
    u32 shade;
    u8 *id_ptr;
    u8 command_id;
    u8 *size_ptr;
    ColorCommand *sized;
    ShadedQuadCommand *quad;
    ColorCommand *command;
    u8 * stack_end;

    command = buffer;
    memcpy(&command_ids, D_80400000 + 0x544, 4);
    do {
        opcode = 0x48;
        shade = 0x101010;
        id_ptr = (u8 *)&command_ids;
        layout_index = layout->layout_index;
        stack_end = (u8 *)&ids_limit;
    } while (0);
    layout_offset = layout_index * 4;
    /* The size cursor advances from the height byte at +0x0B in each command. */
    size_ptr = &command->height;
    width_extent = card_dev_dialog_layouts[layout_offset] * 0xC;
    width = width_extent + 8;
    height_extent = card_dev_dialog_layouts[layout_offset + 1] * 0x11;
    half_width = width >> 1;
    layout->width = width;
    height = height_extent + 8;
    half_height = height >> 1;
    width_extent += 0xA;
    outer_half_width = (s32)width_extent >> 1;
    do {
        do {
            outer_height = height_extent + 0xA;
        } while (0);
    } while (0);
    layout->height = height;
loop:
    do {
        sized = (ColorCommand *)(size_ptr - 0xB);
        sized->width = (u8)half_width;
        sized->height = (u8)half_height;
        sized->code = (u8)opcode;
        sized->color = shade;
        size_ptr += sizeof(ColorCommand);
        command->flags = *id_ptr;
        command++;
        sized = (ColorCommand *)(size_ptr - 0xB);
        sized->width = (u8)outer_half_width;
        sized->height = (u8)((u32)outer_height >> 1);
        sized->code = (u8)opcode;
        sized->color = shade;
        command_id = *id_ptr;
        size_ptr += sizeof(ColorCommand);
        command->flags = command_id;
        command++;
        memcpy(command, D_80410000 - 0x7394, 0x18);
        quad = (ShadedQuadCommand *)(size_ptr - 0xB);
        quad->command.color = 0x30BFC0;
        quad->colors.vertex1_color = 0x30BFC0;
        quad->colors.vertex2_color = 0x30BFC0;
        quad->colors.vertex3_color = 0x30BFC0;
        quad->command.width = (u8)half_width;
        quad->command.height = (u8)half_height;
        size_ptr += sizeof(ShadedQuadCommand);
        command_id = *id_ptr;
        id_ptr += 1;
        command->flags = command_id;
        command += 2;
    } while (0);
    if ((s32)id_ptr < (s32)stack_end)
        goto loop;
    command[-2].flags |= 0x80;
    return command;
}
