/* Mandara effect phase updates and layered wavy-strip rendering. */
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/vector.h"
#include "dungeon/effect/particle.h"
#include "dungeon/monster/mandara.h"
#include "shared/object_node.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "sdk/libc.h"

typedef struct {
    PackedScreenPoint screen;
    s32 outer;
} LayeredStripProjectionWork;

#include "dungeon/data.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "town/player/overlay_height_data.h"

/* Adds 80 and four times the layer index to the phase. */
static __inline__ s32 advance_strip_wave_phase(s32 phase, s32 layer) {
    phase += 80;
    return phase + (layer << 2);
}

/* Projection and layer counts for draw_layered_wavy_object_strips. */
enum MandaraStripLayout {
    MANDARA_STRIP_CORNERS = 4, /* Project exactly the number of vertices reserved for the bounding quad */
    MANDARA_STRIP_LAYERS = 4, /* Draw a separate wave pass for each layer */
};

/* Draw four layers of wavy strips. Start each object with the previous depth (zero for the first).
 * Add each of the four projected depths minus eight, then shift the total right by two. */
s32 draw_layered_wavy_object_strips(MandaraWavyStripBody *object_data, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    RECT bounds;
    RECT texture = { 832, 256, 64, 64 };
    SVECTOR vertices[MANDARA_STRIP_CORNERS];
    VertexTransformRequest projection;
    LayeredStripProjectionWork scratch;
    PackedScreenPoint min_xy;
    PackedScreenPoint max_xy;
    ObjectNodeHeader *next;
    POLY_FT4 *quad;
    MandaraWavyStripBody *object;
    s16 half_width;
    s16 top;
    s16 max_screen_y;
    s16 height;
    s32 y;
    GameWork *work = &g_game_work;
    s32 crop;
    s32 bottom;
    s32 first;
    s32 depth;
    s32 last;
    s32 phase;
    s32 i;

    depth = 0;
    while (1) {
        object = object_data;
        scratch.outer = 48;
        half_width = scratch.outer;
        for (i = 3; i >= 0; i--) {
            vertices[i].vx = half_width;
            if (i < 2) {
                vertices[i].vx = -half_width;
            }
            vertices[i].vy = 0;
            if (i & 1) {
                vertices[i].vz = -160;
            } else {
                vertices[i].vz = 16;
            }
        }
        projection.rotation.vx = projection.rotation.vy = 0;
        projection.source = vertices;
        projection.destination = vertices;
        projection.rotation.vz = -work->view.camera_rotation.parts.viewAngle;
        projection.translation = object->position;
        projection.count = MANDARA_STRIP_CORNERS;
        projection.rotation_mode = VERTEX_ROT_MATRIX;
        transform_rotated_vertices(&projection);
        min_xy.parts.x = min_xy.parts.y = 30000;
        max_xy.parts.x = max_xy.parts.y = -30000;
        for (i = 3; i >= 0; i--) {
            depth += RotTransPers(&vertices[i], &scratch.screen.word, &scratch.outer, &scratch.outer) - 8;
            if (max_xy.parts.x < scratch.screen.parts.x) {
                max_xy.parts.x = scratch.screen.parts.x;
            } else if (scratch.screen.parts.x < min_xy.parts.x) {
                min_xy.parts.x = scratch.screen.parts.x;
            }
            if (max_xy.parts.y < scratch.screen.parts.y) {
                max_xy.parts.y = scratch.screen.parts.y;
            } else if (scratch.screen.parts.y < min_xy.parts.y) {
                min_xy.parts.y = scratch.screen.parts.y;
            }
        }
        bounds.x = min_xy.parts.x;
        top = min_xy.word >> 16;
        y = top;
        bounds.w = max_xy.parts.x - min_xy.parts.x;
        depth >>= 2;
        if (work->draw_buffer != upper_draw_context) {
            y += OVERLAY_BUFFER_HEIGHT;
        }
        bounds.y = y;
        max_screen_y = max_xy.word >> 16;
        height = max_screen_y - top;
        bounds.h = height;
        if ((u32)depth < GPU_ORDER_DEPTH_COUNT) {
            crop = object->ticks_remaining - 0x34;
            if (crop < 0) {
                crop = 0;
            }
            crop = height * crop / 8;
            bottom = (s16)y + height;
            last = bottom;
            if ((s16)y / OVERLAY_BUFFER_HEIGHT != bottom / OVERLAY_BUFFER_HEIGHT) {
                last = bottom / OVERLAY_BUFFER_HEIGHT * OVERLAY_BUFFER_HEIGHT;
            }
            for (scratch.outer = MANDARA_STRIP_LAYERS; scratch.outer > 0; scratch.outer--) {
                phase = (object->ticks_remaining + scratch.outer) << 7;
                if (!(scratch.outer & 1)) {
                    phase += ANGLE_HALF_TURN;
                }
                first = bounds.y + crop;
                for (i = first; i <= last; i++) {
                    phase = advance_strip_wave_phase(phase, scratch.outer);
                    quad = work->draw_buffer->packetCursor;
                    work->draw_buffer->packetCursor = quad + 1;
                    quad->color = sprite->color;
                    SetPolyFT4(quad);
                    SetSemiTrans(quad, GPU_SEMITRANS_ON);
                    quad->tpage = GetTPage(TEXTURE_16BIT, sprite->color.c.r != COLOR_NEUTRAL_LEVEL, 832, 256);
                    quad->u0 = quad->u1 = 0;
                    quad->u2 = quad->u3 = texture.w;
                    quad->x0 = bottom - first;
                    if (quad->x0 == 0) {
                        quad->x0 = bottom - first + 1;
                    }
                    quad->v0 = quad->v2 = texture.h * (i - first) / quad->x0;
                    quad->v3 = texture.h / quad->x0;
                    quad->v1 = quad->v3 = quad->v0 + (quad->v3 >= 2 ? quad->v3 : 2);
                    quad->x0 = quad->x1 = bounds.x + (rsin(phase) >> 9);
                    quad->x2 = quad->x3 = quad->x0 + bounds.w;
                    quad->y0 = quad->y2 = i % OVERLAY_BUFFER_HEIGHT - scratch.outer;
                    quad->y1 = quad->y3 = quad->y0 + 2;
                    addPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], quad);
                }
            }
        }
        next = NODE_HEADER(object_data)->chain_next;
        if (next == NULL) {
            break;
        }
        object_data = NODE_BODY(next);
        sprite = next->sprite;
    }
    return 0;
}
