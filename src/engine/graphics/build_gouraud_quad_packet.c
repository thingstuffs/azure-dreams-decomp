#include "shared/sprite_part_command.h"
#include "common.h"
#include "sdk/libgpu.h"
#include "sdk/libc.h"
#include "sdk/libgpu_packets.h"

#include "shared/gpu_packets.h"
#include "engine/graphics.h"
#include "slus/display_commands.h"

/* Build a textured Gouraud quad packet with tinted vertex colors and adjusted UV bounds. */
void *build_gouraud_quad_packet(SpriteColor *tint_a, SpriteColor *tint_b, POLY_GT4 *packet,
                                void *record, SpritePartTexture *command) {
    PacketColorWords *color_record;
    s8 u_end;
    s8 v_end;
    void *color_1;
    void *color_2;
    void *color_3;
    void *color_0;

    memcpy(&packet->x3, &packet->x2, sizeof(s32));
    memcpy(&packet->x2, &packet->u1, sizeof(s32));
    memcpy(&packet->x1, &packet->r1, sizeof(s32));
    color_record = record;
    if ((command->u0 + command->width) >= 0x100) {
        command->width--;
    }
    if ((command->v0 + command->height) >= 0x100) {
        command->height--;
    }
    color_record++;
    color_1 = &packet->r1;
    memcpy(&packet->r1, &color_record->vertex1_color, sizeof(s32));
    packet->r0 = packet->p1;
    multiply_rgb_tint_saturated(color_1, tint_a);
    multiply_rgb_tint_saturated(color_1, tint_b);
    color_2 = &packet->r2;
    memcpy(&packet->r2, &color_record->vertex2_color, sizeof(s32));
    packet->g0 = packet->p2;
    multiply_rgb_tint_saturated(color_2, tint_a);
    multiply_rgb_tint_saturated(color_2, tint_b);
    color_3 = &packet->r3;
    memcpy(&packet->r3, &color_record->vertex3_color, sizeof(s32));
    packet->b0 = packet->p3;
    multiply_rgb_tint_saturated(color_3, tint_a);
    multiply_rgb_tint_saturated(color_3, tint_b);
    color_0 = &packet->r0;
    multiply_rgb_tint_saturated(color_0, tint_a);
    multiply_rgb_tint_saturated(color_0, tint_b);
    setlen(packet, 0xC);
    packet->code = (u8) command->code;
    packet->u0 = (u8) command->u0;
    packet->clut = (u16) command->clut;
    packet->v0 = (u8) command->v0;
    if (((s16)packet->x1 < (s16)packet->x0) ||
        ((s16)packet->x0 != (s16)packet->x2)) {
        command->width = (u8) (command->width - 1);
    }
    u_end = command->u0 + command->width;
    packet->u3 = u_end;
    packet->u1 = u_end;
    packet->v1 = (u8) command->v0;
    packet->tpage = (u16) command->tpage;
    packet->u2 = (u8) command->u0;
    if (((s16)packet->y2 < (s16)packet->y0) ||
        ((s16)packet->y0 != (s16)packet->y1)) {
        command->height = (u8) (command->height - 1);
    }
    v_end = command->v0 + command->height;
    packet->v3 = v_end;
    packet->v2 = v_end;
    return color_record;
}
