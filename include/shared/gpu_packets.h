#ifndef SHARED_GPU_PACKETS_H
#define SHARED_GPU_PACKETS_H
#include "sdk/libgpu_types.h"
#include "shared/ot_link.h"

/* Packed-word access for renderers that keep the link mask in a local. */
#define GPU_TAG_LINK(tag, mask) ((tag) & (mask))
#define GPU_SET_TAG_LINK(tag, address, mask) \
    ((tag) = ((tag) & OT_LENGTH_MASK) | GPU_TAG_LINK((address), (mask)))

/* Textured four-vertex packet. The grid renderer advances its cursor by
 * 0x28, copies four packed XY words, sets four UV pairs and fills the CLUT
 * and texture-page words. The high tag byte is preserved while linking.
 * Word members retain the demonstrated access widths and alignment. */
/* Textured quad built in the current frame context's packet storage, then linked into its ordering table.
 * The grid renderer advances by 0x28 bytes; the packet is valid until that draw context is reused. */
typedef struct PolyFT4 {
    /* 0x00 */ int tag; /* DMA link address/count word; link updates preserve the high length byte */
    /* 0x04 */ int colorCode; /* packed RGB modulation and GPU primitive command byte */
    /* 0x08 */ int xy0; /* vertex 0 packed signed screen X/Y halfwords */
    /* 0x0C */ unsigned char u0; /* vertex 0 texture U coordinate, in texels */
    /* 0x0D */ unsigned char v0; /* vertex 0 texture V coordinate, in texels */
    /* 0x0E */ short clut; /* texture palette identifier for this quad */
    /* 0x10 */ int xy1; /* vertex 1 packed signed screen X/Y halfwords */
    /* 0x14 */ unsigned char u1; /* vertex 1 texture U coordinate, in texels */
    /* 0x15 */ unsigned char v1; /* vertex 1 texture V coordinate, in texels */
    /* 0x16 */ short tpage; /* texture-page and blend-mode bits */
    /* 0x18 */ int xy2; /* vertex 2 packed signed screen X/Y halfwords */
    /* 0x1C */ unsigned char u2; /* vertex 2 texture U coordinate, in texels */
    /* 0x1D */ unsigned char v2; /* vertex 2 texture V coordinate, in texels */
    /* 0x1E */ unsigned char pad_1E[2];
    /* 0x20 */ int xy3; /* vertex 3 packed signed screen X/Y halfwords */
    /* 0x24 */ unsigned char u3; /* vertex 3 texture U coordinate, in texels */
    /* 0x25 */ unsigned char v3; /* vertex 3 texture V coordinate, in texels */
    /* 0x26 */ unsigned char pad_26[2];
} PolyFT4;

/* The ordering table of a frame has GPU_ORDER_COUNT entries. The things of the scene use GPU_ORDER_DEPTH_COUNT of them,
 * from GPU_ORDER_DEPTH_BASE on, by the depth that the projection returns; what lies farther away is not drawn. */
enum { GPU_ORDER_COUNT = 0x218, GPU_ORDER_DEPTH_BASE = 16, GPU_ORDER_DEPTH_COUNT = 480 };
#define GPU_ORDER_DEPTH_LIMIT 480U /* GPU_ORDER_DEPTH_COUNT for an unsigned comparison, in which a negative depth fails as well */

/* upper_draw_context holds two 0x108D4-byte contexts initialized by init_double_buffered_gpu_environments. Each
 * frame applies the current environments and draws the ordering table unless restoring. It then switches
 * GameWork.draw_buffer, clears the next table and resets its packet cursor. */
typedef struct GpuContext {
    /* 0x000 */ DRAWENV draw; /* drawing environment, applied by PutDrawEnv */
    /* 0x05C */ DISPENV disp; /* display environment, applied by PutDispEnv */
    /* 0x070 */ unsigned int orderTag[GPU_ORDER_COUNT]; /* ordering buckets cleared together by frame setup (ClearOTagR) */
    /* 0x8D0 */ void *packetCursor; /* next free packet byte; reset to packets when reused, then advanced by each packet builder */
    /* 0x8D4 */ unsigned char packets[0x10000]; /* packet storage for one frame */
} GpuContext;

extern GpuContext upper_draw_context[2];

/* Three signed words supplying packed GPU vertex colors; not a position vector. */
typedef struct PacketColorWords {
    int vertex1_color;
    int vertex2_color;
    int vertex3_color;
} PacketColorWords;

/* Menu initializers copy three packed words from display_vector_defaults. The first three halfwords are rotation
 * angles and the last three are offsets. The renderer adds offsets to the head position and subtracts X and Y
 * offsets when forming child corners. */
typedef struct DisplayPositionWords {
    int rotation_xy;
    int rotation_z_offset_x;
    int offset_yz;
} DisplayPositionWords;

/* One word of a GpuRectBuffer: words[0] holds x and y, words[1] width and height. */
#define RECT_WORD(low, high) ((high) << 16 | (low))

/* UNION: begin_map_marker_draw fills the rectangle as two words and passes it to draw_textured_ellipse, which reads
 * its members, copies width and height as one word into the fill packet and gives the same RECT to SetDrawArea. */
typedef union GpuRectBuffer {
    int words[2];
    RECT rect;
} GpuRectBuffer;

/* Special index of GpuContext.orderTag for drawing into textures before scene geometry. */
enum GpuOrderSlot {
    GPU_ORDER_BEFORE_SCENE = 528, /* Queue drawing area changes and texture passes ahead of the depth-sorted scene */
};

/* Projection depth indexes the scene portion of the GPU ordering table. */
enum GpuOrderDepth {
    GPU_ORDER_LAST_DEPTH = 0x1DF, /* Clamp distant primitives to the last valid scene depth */
};

#endif
