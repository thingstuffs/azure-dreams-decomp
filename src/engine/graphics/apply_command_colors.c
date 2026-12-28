#include "common.h"
#include "shared/gpu_packets.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/display_commands.h"
#include "slus.h"

/* Apply command colors or draw settings to a GPU packet and return the next record. */
CommandSlot *build_tinted_command_packet(SpriteColor *tint0, SpriteColor *tint1,
                    void *packet_arg, CommandSlot *record, CommandSlot *slot, s32 *count)
{
    ColorCommand *command = &slot->color;
    DisplayQuadPacket *packet = packet_arg;
    DisplayFlatPacket *flat = packet_arg;
    u8 opcode;
    s32 primitive_type;
    s32 length_or_code;
    s32 extended_type;
    u8 *packet_color;
    PacketColorWords *vertex_colors;
    RECT tex_window;

    opcode = command->code;
    primitive_type = opcode & 0xFC;

    if (primitive_type == GPU_POLY_F4) {
        packet_color = &packet->color0.c.r;
        packet->color0.word = command->color;
        multiply_rgb_tint_saturated(packet_color, tint0);
        multiply_rgb_tint_saturated(packet_color, tint1);
        packet->word_count = 5;
        flat->xy1.word = packet->xy1;
        flat->xy2.word = packet->xy2;
        flat->xy3.word = packet->xy3;
        packet->color0.c.code = command->code;
    } else if (primitive_type == GPU_LINE_F3) {
        packet_color = &packet->color0.c.r;
        packet->color0.word = command->color;
        multiply_rgb_tint_saturated(packet_color, tint0);
        multiply_rgb_tint_saturated(packet_color, tint1);
        packet->word_count = 5;
        flat->xy3.word = GPU_LINE_END;
        packet->color0.c.code = command->code;
        flat->xy0.word = packet->xy1;
        flat->xy1.word = packet->xy3;
        flat->xy2.word = packet->xy2;
    } else if (primitive_type == GPU_POLY_G4) {
        packet_color = &packet->color0.c.r;
        packet->color0.word = command->color;
        multiply_rgb_tint_saturated(packet_color, tint0);
        multiply_rgb_tint_saturated(packet_color, tint1);
        record++;
        vertex_colors = &record->colors;
        length_or_code = 8;
        packet_color = &packet->color1.c.r;
        packet->word_count = length_or_code;
        packet->color0.c.code = primitive_type;
        packet->color0.c.code = command->code;
        packet->color1.word = vertex_colors->vertex1_color;
        multiply_rgb_tint_saturated(packet_color, tint0);
        multiply_rgb_tint_saturated(packet_color, tint1);
        packet_color = &packet->color2.c.r;
        packet->color2.word = vertex_colors->vertex2_color;
        multiply_rgb_tint_saturated(packet_color, tint0);
        multiply_rgb_tint_saturated(packet_color, tint1);
        packet_color = &packet->color3.c.r;
        packet->color3.word = vertex_colors->vertex3_color;
        multiply_rgb_tint_saturated(packet_color, tint0);
        multiply_rgb_tint_saturated(packet_color, tint1);
        return record;
    } else if (primitive_type == GPU_POLY_GT4) {
        record = build_gouraud_quad_packet(tint0, tint1, packet_arg, record, &slot->part);
    } else if (!(opcode & 0x80)) {
        return record;
    } else {
        length_or_code = opcode & 0x7F;
        if (length_or_code == 0) {
            TextureWindowCommand *window = &slot->window;
            tex_window.x = window->x;
            tex_window.y = window->y;
            tex_window.w = window->width_minus_one + 1;
            tex_window.h = window->height_minus_one + 1;
            SetTexWindow(packet_arg, &tex_window);
        } else {
            extended_type = length_or_code & 0x7C;
            if (length_or_code == 1) {
                DrawModeCommand *mode = &slot->mode;
                SetDrawMode(packet_arg, 1, mode->dither, (s16)mode->tpage, 0);
            } else if (extended_type == 0x30) {
                record = build_elliptical_triangle_fan(tint0, tint1, packet_arg, record, &slot->fan, count, 1);
            } else if (extended_type == 0x20) {
                record = build_elliptical_triangle_fan(tint0, tint1, packet_arg, record, &slot->fan, count, 0);
            }
        }
    }
    return record;
}

/* Step over one display command: a shaded command (0x30) is followed by its colour slot. */
DisplayCommand *advance_packed_record_by_type(DisplayCommand *command) {
    u8 type = command->code & 0xF0;

    switch (type) {
    case 0x30:
        command += 2;
        break;
    case 0x20:
    default:
        command += 1;
        break;
    }
    return command;
}
