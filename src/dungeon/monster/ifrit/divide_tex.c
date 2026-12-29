/* Ifrit texture division and linked textured-strip rendering. */
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "sdk/libgpu.h"
#include "dungeon/monster/ifrit.h"
#include "dungeon/effect/particle/vertex_transform.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/data.h"

enum { IFRIT_STRIP_COUNT = 23 };

/* The width of one of the 23 strips. */
static __inline__ s16 divide_tex(s16 n) { return n / IFRIT_STRIP_COUNT; }

/*
 * Draws each linked effect as 23 shaded texture strips with a mirrored height profile and center
 * displacement.
 */
s32 render_linked_textured_strips(IfritStripEffectBody *body, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite)
{
    RECT texture;
    SVECTOR corners[4];
    VertexTransformRequest request;
    s16 strip_heights[24];
    s32 screen; /* the projected point as RotTransPers writes it: x in the low half, y in the high half */
    s32 n; /* half width of the quad, then the unused outputs of RotTransPers, then the shade and the strip offset */
    IfritStripEffectBody *strip;
    s32 depth;
    PackedScreenPoint low, high;
    POLY_FT4 *prim;
    ObjectNodeHeader *next_node;
    s32 i, width, shade, bias;
    u8 u, h;
    u8 bottom_v;

    texture = ifrit_strip_texture_rect_alias;
    depth = 0;
    for (;;) {
        GameWork *game = &g_game_work;
        SVECTOR *vertices = corners;

        n = 64;
        strip = body;
        for (i = 3; i >= 0; i--) {
            vertices[i].vx = n;
            if (i < 2) {
                vertices[i].vx = -n;
            }
            vertices[i].vy = 0;
            if (i & 1) {
                vertices[i].vz = -160;
            } else {
                vertices[i].vz = 16;
            }
        }
        request.rotation.vx = request.rotation.vy = 0;
        request.source = vertices;
        request.destination = vertices;
        request.rotation.vz = -game->view.camera_rotation.parts.viewAngle;
        request.translation = strip->origin;
        request.count = 4;
        request.rotation_mode = VERTEX_ROT_MATRIX;
        transform_rotated_vertices(&request);
        low.parts.x = low.parts.y = 30000;
        high.parts.x = high.parts.y = -30000;
        for (i = 3; i >= 0; i--) {
            depth += RotTransPers(&vertices[i], &screen, &n, &n) - 8;
            if (high.parts.x < (s16)screen) {
                high.parts.x = screen;
            } else if ((s16)screen < low.parts.x) {
                low.parts.x = screen;
            }
            if (high.parts.y < (s16)((u32)screen >> 16)) {
                high.parts.y = (u32)screen >> 16;
            } else if ((s16)((u32)screen >> 16) < low.parts.y) {
                low.parts.y = (u32)screen >> 16;
            }
        }
        depth >>= 2;
        strip_heights[11] = strip->profile_peak.w.i;
        for (i = 1; i < 12; i++) {
            strip_heights[11 - i] = strip_heights[11 + i] = strip_heights[12 - i] >> 1;
        }

        if (depth >= 0 && depth < GPU_ORDER_DEPTH_COUNT) {
            for (i = 0; i < IFRIT_STRIP_COUNT; i++) {
                prim = game->draw_buffer->packetCursor;
                game->draw_buffer->packetCursor = prim + 1;
                shade = (strip_heights[i] - __builtin_abs(11 - i)) * 2;
                bias = strip->remaining_ticks * 4 + 92;
                shade += bias;
                n = shade;
                if (n < 0) {
                    n = 0;
                }
                prim->color.c.r = prim->color.c.g = prim->color.c.b = n;
                SetPolyFT4(prim);
                SetSemiTrans(prim, GPU_SEMITRANS_ON);
                prim->tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_ADD, 0x340, 0x100);
                u = i * texture.w / IFRIT_STRIP_COUNT;
                prim->u0 = prim->u1 = u;
                u += divide_tex(texture.w);
                prim->v0 = prim->v2 = 0;
                prim->u2 = prim->u3 = u;
                h = texture.h;
                prim->v3 = h;
                bottom_v = prim->v0 + (h >= 2 ? prim->v3 : 2);
                prim->v1 = prim->v3 = bottom_v;
                width = high.parts.x - low.parts.x;
                n = width * i / IFRIT_STRIP_COUNT;
                if (i < 11) {
                    n += strip->pinch_offset.w.i;
                    if (n > width >> 1) {
                        n = width >> 1;
                    }
                } else if (i > 11) {
                    n -= strip->pinch_offset.w.i;
                    if (n < width >> 1) {
                        n = width >> 1;
                    }
                }
                prim->x0 = prim->x1 = low.parts.x + n;
                prim->x2 = prim->x3 = prim->x0 + width / IFRIT_STRIP_COUNT;
                prim->y0 = prim->y2 = low.parts.y + strip_heights[i];
                prim->y1 = prim->y3 = high.parts.y + strip_heights[i];
                addPrim(&game->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + depth, prim);
            }
        }
        next_node = NODE_HEADER(body)->chain_next;
        if (next_node == 0) {
            break;
        }
        body = NODE_BODY(next_node);
    }
    return 0;
}
