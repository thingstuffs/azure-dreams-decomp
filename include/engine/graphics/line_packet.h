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

/* Sixteen-byte flat two-point line packet. Its DMA length byte and full link word
 * are both written before the packet joins the frame ordering table. */
typedef struct ShadedLinePacket {
    /* UNION: draw_shaded_horizontal_line sets the length byte (+3) of each line packet it takes from the
     * draw buffer and then links the same tag word, keeping that byte under the 0xFF000000 mask. */
    union { u32 word; struct { u8 pad_00[3]; u8 len; } bytes; } tag;
    u8 r0;
    u8 g0;
    u8 b0;
    u8 code;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
} ShadedLinePacket;
#endif
