#ifndef ENGINE_GRAPHICS_SPRITE_PACKET_H
#define ENGINE_GRAPHICS_SPRITE_PACKET_H
#include "common.h"
#include "shared/vector.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "shared/sprite_frame_state.h"

/* The texture word of a packet corner: coordinates in the low half, palette or texture page in the high half.
 * UNION: word stores all of it at once; halves stores the pair of coordinates (V in the high byte) and the palette or
 * page apart; bytes changes one coordinate of a stored pair, as the correction of flipped parts does. */
typedef union PacketTexel {
    u32 word;
    struct {
        u16 uv;
        u16 attr;
    } halves; /* attr: clut in corner 0, texture page in corner 1 */
    struct {
        u8 u;
        u8 v;
    } bytes;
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
    PackedScreenPoint xy0;
    PacketTexel tex0;
    PackedScreenPoint xy1;
    PacketTexel tex1;
    PackedScreenPoint xy2;
    PacketTexel tex2;
    PackedScreenPoint xy3;
    PacketTexel tex3;
} SpriteQuadPacket;

/* A priority change and the next free packet place behind it, seen as a textured quad. This is not one block that is
 * always queued whole: a renderer may take only the priority change, or fill the place later. The one definition for all
 * renderers that queue textured quads. */
typedef struct PriorityAndQuad {
    DR_PRIO priority;
    SpriteQuadPacket quad;
} PriorityAndQuad;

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

union CommandSlot;
union CommandSlot *init_tpage_prims(union CommandSlot *slot);

#endif
