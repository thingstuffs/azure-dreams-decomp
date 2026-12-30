#include "dungeon/spell/labind.h"
#include "dungeon/effect/particle/vertex_transform.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "common.h"
#include "shared/direction.h"
#include "engine/scene.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/rand.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"

#include "engine/graphics/sprite_packet.h"
#include "town/player/overlay_height_data.h"

static __inline__ void init_ripple_quad(SpriteQuadPacket *poly, u32 colour) {
    poly->color.word = colour;
    SetPolyFT4((POLY_FT4 *)poly);
}

#define QUEUE_RIPPLE_COPY(buffer, rect, x, y, order, mask, prio, copy) { \
    (prio) = (buffer)->packetCursor; \
    (buffer)->packetCursor = (prio) + 1; \
    SetPriority((prio), 0, (mask)); \
    addPrim(&(buffer)->orderTag[GPU_ORDER_DEPTH_BASE] + (order), (prio)); \
    (copy) = (buffer)->packetCursor; \
    (buffer)->packetCursor = (copy) + 1; \
    SetDrawMove((copy), (rect), (x), (y)); \
    addPrim(&(buffer)->orderTag[GPU_ORDER_DEPTH_BASE] + (order), (copy)); \
}

/* Draw callback of the patch chain. For every patch it projects a 96-wide quad standing at the patch position,
 * takes the screen box of the four points, has the GPU copy that box to the work page and draws it back over
 * itself as four layers of two-line strips, each shifted sideways by a sine of its row. */
s32 draw_rippled_screen_strips(GrowingTargetRipple *ripple, struct ObjectPosition *unused_position,
                               struct SpriteFrameState *unused_sprite) {
    RECT area;
    SVECTOR buffer[4];
    VertexTransformRequest request;
    PackedScreenPoint screen;
    s32 n; /* half width of the quad, then the unused outputs of RotTransPers, then the layer counter */
    GrowingTargetRipple *body;
    s32 depth;
    PackedScreenPoint low, high;
    SpriteQuadPacket *poly;
    DR_PRIO *priority;
    DR_MOVE *move;
    int i, delay_or_top, growth_or_bottom, limit, phase, colour;
    int y, frame_y, h;

    depth = 0;
    for (;;) {
        GameWork *game = &g_game_work;
        SVECTOR *vertices = buffer;
        int page_x = 832; /* where the work page lies in VRAM */
        int page_y = 256;

        n = 48;
        body = ripple;
        for (i = 3; i >= 0; i--) {
            vertices[i].vx = n;
            if (i < 2) {
                vertices[i].vx = -n;
            }
            vertices[i].vy = 0;
            if (i & 1) {
                vertices[i].vz = -128;
            } else {
                vertices[i].vz = 16;
            }
        }
        request.rotation.vx = request.rotation.vy = 0;
        request.source = vertices;
        request.destination = vertices;
        request.rotation.vz = game->view.view_rotation_offset.vz -
                              game->view.camera_rotation.parts.viewAngle;
        request.translation = body->position;
        request.count = 4;
        request.rotation_mode = VERTEX_ROT_MATRIX;
        transform_rotated_vertices(&request);
        low.parts.x = low.parts.y = 30000;
        high.parts.x = high.parts.y = -30000;
        for (i = 3; i >= 0; i--) {
            depth += RotTransPers(&vertices[i], &screen.word, &n, &n) - 8;
            if (high.parts.x < screen.parts.x) {
                high.parts.x = screen.parts.x;
            } else if (screen.parts.x < low.parts.x) {
                low.parts.x = screen.parts.x;
            }
            if (high.parts.y < screen.parts.y) {
                high.parts.y = screen.parts.y;
            } else if (screen.parts.y < low.parts.y) {
                low.parts.y = screen.parts.y;
            }
        }
        y = low.parts.y;
        area.w = high.parts.x - low.parts.x;
        area.x = low.parts.x;
        depth >>= 2;
        /* The lower draw context's frame lies 224 lines down in VRAM. */
        frame_y = y;
        if (game->draw_buffer != upper_draw_context) {
            frame_y += OVERLAY_BUFFER_HEIGHT;
        }
        h = high.parts.y - y;
        area.y = frame_y;
        area.h = h;
        if (depth >= 0 && depth < GPU_ORDER_DEPTH_COUNT) {
            /* In the unrotated view, strips of a box that runs past its frame end at the first row after that frame. */
            limit = area.y + area.h;
            if (area.y / OVERLAY_BUFFER_HEIGHT != limit / OVERLAY_BUFFER_HEIGHT) {
                limit = limit / OVERLAY_BUFFER_HEIGHT * OVERLAY_BUFFER_HEIGHT;
            }
            if (game->view.view_rotation_offset.vz) {
                growth_or_bottom = 40 - body->ticks_left;
                delay_or_top = area.y;
                if (growth_or_bottom > 8) {
                    growth_or_bottom = 8;
                }
                growth_or_bottom = area.h * growth_or_bottom / 8 + delay_or_top;
            } else {
                delay_or_top = body->ticks_left - 32;
                if (delay_or_top < 0) {
                    delay_or_top = 0;
                }
                delay_or_top = area.h * delay_or_top / 8 + area.y;
                growth_or_bottom = limit;
            }
            for (n = 4; n > 0; n--) {
                phase = (body->ticks_left + n) << 7;
                if (!(n & 1)) {
                    phase += ANGLE_HALF_TURN;
                }
                if (body->brightness > 0) {
                    colour = (body->brightness << 16) + (body->brightness << 8) + body->brightness;
                } else {
                    colour = 0;
                }
                for (i = delay_or_top; i <= growth_or_bottom; i++) {
                    poly = game->draw_buffer->packetCursor;
                    game->draw_buffer->packetCursor = poly + 1;
                    phase += 80 + n * 4;
                    if (body->ticks_left > 8) {
                        colour += 0x080808;
                        if (colour > 0x484848) {
                            colour = 0x484848;
                        }
                    }
                    init_ripple_quad(poly, colour);
                    SetSemiTrans(poly, GPU_SEMITRANS_ON);
                    poly->tex1.halves.attr = GetTPage(TEXTURE_16BIT, BLEND_RATE_ADD_QUARTER, page_x, page_y);
                    poly->tex0.bytes.u = poly->tex1.bytes.u = (area.w >> 3) + (area.w >> 4);
                    poly->tex2.bytes.u = poly->tex3.bytes.u = area.w - poly->tex0.bytes.u;
                    poly->tex0.bytes.v = poly->tex2.bytes.v = i - area.y;
                    poly->tex1.bytes.v = poly->tex3.bytes.v = poly->tex0.bytes.v + 2;
                    poly->xy0.parts.x = poly->xy1.parts.x = poly->tex0.bytes.u + (area.x + (rsin(phase) >> 10));
                    poly->xy2.parts.x = poly->xy3.parts.x = poly->xy0.parts.x + area.w - poly->tex0.bytes.u;
                    poly->xy0.parts.y = poly->xy2.parts.y = i % OVERLAY_BUFFER_HEIGHT - n;
                    poly->xy1.parts.y = poly->xy3.parts.y = poly->xy0.parts.y + 2;
                    addPrim(&game->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + depth, poly);
                }
            }
            if (delay_or_top == 0) {
                for (i = 4; i >= 0; i--) {
                    poly = game->draw_buffer->packetCursor;
                    game->draw_buffer->packetCursor = poly + 1;
                    init_ripple_quad(poly, COLOR_NEUTRAL);
                    SetSemiTrans(poly, GPU_SEMITRANS_ON);
                    poly->tex1.halves.attr = GetTPage(TEXTURE_16BIT, BLEND_RATE_HALF, page_x, page_y);
                    poly->xy0.parts.x = poly->xy1.parts.x = area.x + rand() % 5 - 2;
                    poly->xy2.parts.x = poly->xy3.parts.x = poly->xy0.parts.x + area.w;
                    poly->xy0.parts.y = poly->xy2.parts.y = area.y % OVERLAY_BUFFER_HEIGHT + rand() % 5 - 2;
                    poly->xy1.parts.y = poly->xy3.parts.y = poly->xy0.parts.y + area.h;
                    poly->tex0.bytes.u = poly->tex1.bytes.u = 0;
                    poly->tex2.bytes.u = poly->tex3.bytes.u = area.w;
                    poly->tex0.bytes.v = poly->tex2.bytes.v = 0;
                    poly->tex1.bytes.v = poly->tex3.bytes.v = area.h;
                    addPrim(&game->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + depth, poly);
                }
            }
            QUEUE_RIPPLE_COPY(game->draw_buffer, &area, page_x, page_y, depth, 0, priority, move);
            poly = game->draw_buffer->packetCursor;
            game->draw_buffer->packetCursor = poly + 1;
            init_ripple_quad(poly, COLOR_NEUTRAL);
            poly->tex1.halves.attr = GetTPage(TEXTURE_16BIT, BLEND_RATE_HALF, page_x, page_y);
            poly->xy0.parts.x = poly->xy1.parts.x = area.x;
            poly->xy2.parts.x = poly->xy3.parts.x = poly->xy0.parts.x + area.w;
            poly->xy0.parts.y = poly->xy2.parts.y = area.y % OVERLAY_BUFFER_HEIGHT;
            poly->xy1.parts.y = poly->xy3.parts.y = poly->xy0.parts.y + area.h;
            poly->tex0.bytes.u = poly->tex1.bytes.u = 0;
            poly->tex2.bytes.u = poly->tex3.bytes.u = area.w;
            poly->tex0.bytes.v = poly->tex2.bytes.v = 0;
            poly->tex1.bytes.v = poly->tex3.bytes.v = area.h;
            addPrim(&game->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + depth, poly);
            QUEUE_RIPPLE_COPY(game->draw_buffer, &area, page_x, page_y, depth, 1, priority, move);
        }
        if (!NODE_HEADER(ripple)->chain_next) {
            break;
        }
        ripple = NODE_BODY(NODE_HEADER(ripple)->chain_next);
    }
    return 0;
}
