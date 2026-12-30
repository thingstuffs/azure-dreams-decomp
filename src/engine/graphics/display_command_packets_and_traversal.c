#include "common.h"
#include "shared/gpu_packets.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus/display_commands.h"
#include "slus.h"

#define DISPLAY_EXTENSION_TYPE_MASK 0x7C
#define DISPLAY_CLASS_MASK 0xF0

/* Apply tints or draw settings to the GPU packet. Return the last command record used, including any extra color
 * record. */
CommandSlot *build_tinted_command_packet(SpriteColor *tint0, SpriteColor *tint1, void *packet_arg,
                                         CommandSlot *command_cursor, CommandSlot *slot, s32 *packet_count) {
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
    primitive_type = opcode & GPU_PRIMITIVE_MASK;

    if (primitive_type == GPU_POLY_F4) {
        packet_color = &packet->color0.c.r;
        packet->color0.word = command->color;
        multiply_rgb_tint_saturated(packet_color, tint0);
        multiply_rgb_tint_saturated(packet_color, tint1);
        packet->word_count = GPU_POLY_F4_LENGTH;
        flat->xy1.word = packet->xy1;
        flat->xy2.word = packet->xy2;
        flat->xy3.word = packet->xy3;
        packet->color0.c.cd = command->code;
    } else if (primitive_type == GPU_LINE_F3) {
        packet_color = &packet->color0.c.r;
        packet->color0.word = command->color;
        multiply_rgb_tint_saturated(packet_color, tint0);
        multiply_rgb_tint_saturated(packet_color, tint1);
        packet->word_count = GPU_LINE_F3_LENGTH;
        flat->xy3.word = GPU_LINE_END;
        packet->color0.c.cd = command->code;
        flat->xy0.word = packet->xy1;
        flat->xy1.word = packet->xy3;
        flat->xy2.word = packet->xy2;
    } else if (primitive_type == GPU_POLY_G4) {
        packet_color = &packet->color0.c.r;
        packet->color0.word = command->color;
        multiply_rgb_tint_saturated(packet_color, tint0);
        multiply_rgb_tint_saturated(packet_color, tint1);
        command_cursor++;
        vertex_colors = &command_cursor->colors;
        length_or_code = GPU_POLY_G4_LENGTH;
        packet_color = &packet->color1.c.r;
        packet->word_count = length_or_code;
        packet->color0.c.cd = primitive_type;
        packet->color0.c.cd = command->code;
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
        return command_cursor;
    } else if (primitive_type == GPU_POLY_GT4) {
        command_cursor = build_gouraud_quad_packet(tint0, tint1, packet_arg, command_cursor, &slot->part);
    } else if (!(opcode & 0x80)) {
        return command_cursor;
    } else {
        length_or_code = opcode & DISPLAY_OPCODE_MASK;
        if (length_or_code == 0) {
            TextureWindowCommand *window = &slot->window;
            tex_window.x = window->x;
            tex_window.y = window->y;
            tex_window.w = window->width_minus_one + 1;
            tex_window.h = window->height_minus_one + 1;
            SetTexWindow(packet_arg, &tex_window);
        } else {
            extended_type = length_or_code & DISPLAY_EXTENSION_TYPE_MASK;
            if (length_or_code == 1) {
                DrawModeCommand *mode = &slot->mode;
                SetDrawMode(packet_arg, 1, mode->dither, (s16)mode->tpage, NULL);
            } else if (extended_type == GPU_POLY_G3) {
                command_cursor = build_elliptical_triangle_fan(tint0, tint1, packet_arg, command_cursor, &slot->fan,
                                                               packet_count, FAN_SHADED);
            } else if (extended_type == GPU_POLY_F3) {
                command_cursor = build_elliptical_triangle_fan(tint0, tint1, packet_arg, command_cursor, &slot->fan,
                                                               packet_count, FAN_FLAT);
            }
        }
    }
    return command_cursor;
}

/* The high nibble of DisplayCommand.code determines the slot stride. */
enum DisplayCommandClass {
    DISPLAY_FLAT_CLASS = 0x20, /* Advance by one slot for a flat polygon */
    DISPLAY_SHADED_CLASS = 0x30, /* Skip the extra color slot after a shaded polygon */
};

/* Step over one display command: a shaded command (0x30) is followed by its colour slot. */
DisplayCommand *advance_packed_record_by_type(DisplayCommand *command) {
    u8 type = command->code & DISPLAY_CLASS_MASK;

    switch (type) {
    case DISPLAY_SHADED_CLASS:
        command += DISPLAY_SHADED_SLOTS;
        break;
    case DISPLAY_FLAT_CLASS:
    default:
        command += 1;
        break;
    }
    return command;
}
