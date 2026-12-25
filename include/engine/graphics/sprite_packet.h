#ifndef ENGINE_GRAPHICS_SPRITE_PACKET_H
#define ENGINE_GRAPHICS_SPRITE_PACKET_H
#include "common.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "shared/sprite_frame_state.h"

/* The texture word of a packet corner: coordinates in the low half, palette or texture page in the high half.
 * UNION: draw_sprites_with_dimmed_copies and draw_linked_sprite_nodes store the first corner as one word;
 * they and project_sprite_commands store the other coordinate pairs as halfwords and then correct single bytes
 * of the same corners. */
typedef union PacketTexel {
    u32 word;
    struct { u16 uv; u16 attr; } halves; /* attr: clut in corner 0, texture page in corner 1 */
    struct { u8 u; u8 v; } bytes;
} PacketTexel;

/* The settings renderer emits 0x14-byte textured sprites with these access
 * widths before linking their tags into the ordering table. */
typedef struct TexturedSpritePacket {
    GpuLinkTag tag;
    s32 color_code;
    s16 x;
    s16 y;
    PacketTexel tex;
    s16 width;
    s16 height;
} TexturedSpritePacket;

/* A textured quad (POLY_FT4) as the sprite renderers fill it. */
typedef struct SpriteQuadPacket {
    GpuLinkTag tag;
    SpriteColor color;
    s16 x0, y0;
    PacketTexel tex0;
    s16 x1, y1;
    PacketTexel tex1;
    s16 x2, y2;
    PacketTexel tex2;
    s16 x3, y3;
    PacketTexel tex3;
} SpriteQuadPacket;

/* A priority change and the packet place behind it, for the renderers that queue textured quads. */
typedef struct PriorityAndQuad {
    DR_PRIO priority;
    POLY_FT4 quad;
} PriorityAndQuad;

typedef struct PriorityAndSpriteQuad {
    DR_PRIO priority;
    SpriteQuadPacket quad;
} PriorityAndSpriteQuad;

/* A textured quad with one colour per corner (POLY_GT4). */
typedef struct ShadedSpriteQuadPacket {
    GpuLinkTag tag;
    SpriteColor color0;
    s16 x0, y0;
    PacketTexel tex0;
    SpriteColor color1;
    s16 x1, y1;
    PacketTexel tex1;
    SpriteColor color2;
    s16 x2, y2;
    PacketTexel tex2;
    SpriteColor color3;
    s16 x3, y3;
    PacketTexel tex3;
} ShadedSpriteQuadPacket;

struct Prim12;
struct Prim12 *init_tpage_prims(struct Prim12 *prim);

#endif
