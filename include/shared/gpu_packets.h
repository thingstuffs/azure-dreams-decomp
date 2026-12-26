#ifndef SHARED_GPU_PACKETS_H
#define SHARED_GPU_PACKETS_H
#include "sdk/libgpu_types.h"

/* Packed-word access for renderers that keep the link mask in a local. */
#define GPU_TAG_LINK(tag, mask) ((tag) & (mask))
#define GPU_SET_TAG_LINK(tag, address, mask) \
    ((tag) = ((tag) & 0xFF000000) | GPU_TAG_LINK((address), (mask)))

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

/* One of the two frame draw contexts (0x108D4 bytes each, back to back in upper_draw_context), reached through
 * GameWork.draw_buffer. init_double_buffered_gpu_environments fills both environments; each frame
 * render_scene_frame_with_timing applies the current one, draws its ordering table, swaps to the other context,
 * clears that context's ordering table and resets its packet cursor to the start of its packet storage.
 *
 * BUG: The town scene packet builders advance packetCursor with a bounds mask, so once a frame's packets would pass
 * the end of the storage the cursor becomes null. The next builder then takes that null cursor as its packet and
 * writes through it. Retail never checks for this; the low 64 KB is mapped on the console, so the writes do not
 * fault. */
typedef struct GpuContext {
    /* 0x000 */ DRAWENV draw; /* drawing environment, applied by PutDrawEnv */
    /* 0x05C */ DISPENV disp; /* display environment, applied by PutDispEnv */
    /* 0x070 */ unsigned int orderTag[GPU_ORDER_COUNT]; /* ordering buckets cleared together by frame setup (ClearOTagR) */
    /* 0x8D0 */ void *packetCursor; /* next free packet byte; reset to packets when reused, then advanced by each packet builder */
    /* 0x8D4 */ unsigned char packets[0x10000]; /* packet storage for one frame */
} GpuContext;

/* The two frame draw contexts, back to back; init_double_buffered_gpu_environments fills them and every frame swap
 * steps between them. */
extern GpuContext upper_draw_context[2];

/* Three signed words supplying packed GPU vertex colors; not a position vector. */
typedef struct PacketColorWords {
    int vertex1_color;
    int vertex2_color;
    int vertex3_color;
} PacketColorWords;

/* Turn and offset of a menu part as three words, each a pair of halfwords, the first one low; display_vector_defaults
 * holds the start values, which initialize_text_entity_templates and initialize_menu_backdrop_display_nodes copy;
 * draw_tinted_node_sprites adds the offsets to the place of the part's block and copies the angles into its rotation. */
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

#endif
