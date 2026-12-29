#ifndef ENGINE_GRAPHICS_LINE_PACKET_H
#define ENGINE_GRAPHICS_LINE_PACKET_H
#include "common.h"
#include "sdk/libgpu_types.h"
#include "shared/sprite_frame_state.h"

/* SetLineF2 and the wireframe renderer emit the same three command words.
 * Projection writes each endpoint as one packed screen coordinate. */
typedef struct FlatLinePacket {
    GpuLinkTag tag;
    SpriteColor color;
    s32 first_xy;
    s32 second_xy;
} FlatLinePacket;

/* The same line with the four coordinates apart. draw_shaded_horizontal_line writes its length
 * before it joins the frame ordering table. */
typedef struct FlatLineXYPacket {
    GpuLinkTag tag;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
} FlatLineXYPacket;
#endif
