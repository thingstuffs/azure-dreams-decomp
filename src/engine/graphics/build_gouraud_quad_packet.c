#include "shared/sprite_part_command.h"
#include "common.h"
#include "sdk/libgpu.h"
#include "sdk/libc.h"
#include "sdk/libgpu_packets.h"

#include "shared/gpu_packets.h"
#include "engine/graphics.h"
#include "slus/display_commands.h"
#include "engine/graphics/sprite_scratch.h"

/* Build a textured Gouraud quad packet with tinted vertex colors and adjusted UV bounds. */
CommandSlot *build_gouraud_quad_packet(SpriteColor *tint_a, SpriteColor *tint_b, POLY_GT4 *packet,
                                       CommandSlot *command_cursor, SpritePartTexture *command) {
    s8 u_end;
    s8 v_end;
    void *color_1;
    void *color_2;
    void *color_3;
    void *color_0;

    memcpy(&packet->x3, &packet->x2, sizeof(s32));
    memcpy(&packet->x2, &packet->u1, sizeof(s32));
    memcpy(&packet->x1, &packet->r1, sizeof(s32));
    if ((command->rect.u0 + command->rect.width) >= SPRITE_UV_OVERFLOW_BIT) {
        command->rect.width--;
    }
    if ((command->rect.v0 + command->rect.height) >= SPRITE_UV_OVERFLOW_BIT) {
        command->rect.height--;
    }
    command_cursor++;
    color_1 = &packet->r1;
    memcpy(&packet->r1, &command_cursor->colors.vertex1_color, sizeof(s32));
    packet->r0 = packet->p1;
    multiply_rgb_tint_saturated(color_1, tint_a);
    multiply_rgb_tint_saturated(color_1, tint_b);
    color_2 = &packet->r2;
    memcpy(&packet->r2, &command_cursor->colors.vertex2_color, sizeof(s32));
    packet->g0 = packet->p2;
    multiply_rgb_tint_saturated(color_2, tint_a);
    multiply_rgb_tint_saturated(color_2, tint_b);
    color_3 = &packet->r3;
    memcpy(&packet->r3, &command_cursor->colors.vertex3_color, sizeof(s32));
    packet->b0 = packet->p3;
    multiply_rgb_tint_saturated(color_3, tint_a);
    multiply_rgb_tint_saturated(color_3, tint_b);
    color_0 = &packet->r0;
    multiply_rgb_tint_saturated(color_0, tint_a);
    multiply_rgb_tint_saturated(color_0, tint_b);
    setlen(packet, GPU_POLY_GT4_LENGTH);
    packet->code = command->code;
    packet->u0 = command->rect.u0;
    packet->clut = command->clut;
    packet->v0 = command->rect.v0;
    if ((packet->x1 < packet->x0) ||
        (packet->x0 != packet->x2)) {
        command->rect.width--;
    }
    u_end = command->rect.u0 + command->rect.width;
    packet->u1 = packet->u3 = u_end;
    packet->v1 = command->rect.v0;
    packet->tpage = command->tpage;
    packet->u2 = command->rect.u0;
    if ((packet->y2 < packet->y0) ||
        (packet->y0 != packet->y1)) {
        command->rect.height--;
    }
    v_end = command->rect.v0 + command->rect.height;
    packet->v2 = packet->v3 = v_end;
    return command_cursor;
}
