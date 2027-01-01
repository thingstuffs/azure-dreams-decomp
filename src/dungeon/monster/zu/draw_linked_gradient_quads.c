#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/vector.h"
#include "dungeon/effect/motion.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "dungeon/monster/zu.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "dungeon/effect/projected_quad_scratch.h"

typedef struct {
    PackedScreenPoint xy;
    s32 projection_scratch; /* also holds the half width before and the middle x after */
} ScreenPoint;

/*
 * Projects each linked effect into two color-gradient quads and queues them with a drawing-mode
 * packet by depth.
 */
s32 draw_linked_gradient_quads(CylindricalEffectWork *body, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR ends[2];
    VertexTransformRequest request;
    ScreenPoint screen;
    CylindricalEffectWork *effect;
    s32 depth;
    PackedScreenPoint low, high;
    ProjectedShadedQuad *quad;
    DR_MODE *mode;
    ObjectNodeHeader *next_node;
    s32 i;
    s32 shade;
    s16 half;

    for (;;) {
        GameWork *game = &g_game_work;

        screen.projection_scratch = 8;
        half = screen.projection_scratch;
        effect = body;
        for (i = 1; i >= 0; i--) {
            ends[i].vx = half;
            if (i) {
                ends[i].vx = -half;
            }
            ends[i].vz = 0;
            ends[i].vy = 0;
        }
        request.rotation.vx = request.rotation.vy = 0;
        request.source = ends;
        request.destination = ends;
        request.rotation.vz = -game->view.camera_rotation.parts.viewAngle;
        request.translation = effect->origin;
        request.count = 2;
        request.rotation_mode = VERTEX_ROT_MATRIX;
        transform_rotated_vertices(&request);
        low.parts.x = low.parts.y = 30000;
        high.parts.x = high.parts.y = -30000;
        for (i = 1; i >= 0; i--) {
            depth = RotTransPers(&ends[i], &screen.xy.word, &screen.projection_scratch, &screen.projection_scratch) - 4;
            if (high.parts.x < screen.xy.parts.x) {
                high.parts.x = screen.xy.parts.x;
            }
            if (screen.xy.parts.x < low.parts.x) {
                low.parts.x = screen.xy.parts.x;
            }
            if (high.parts.y < screen.xy.parts.y) {
                high.parts.y = screen.xy.parts.y;
            }
            if (screen.xy.parts.y < low.parts.y) {
                low.parts.y = screen.xy.parts.y;
            }
        }
        if (depth >= 0 && depth < GPU_ORDER_DEPTH_COUNT) {
            screen.projection_scratch = (high.parts.x + low.parts.x) >> 1;
            for (i = 1; i >= 0; i--) {
                quad = game->draw_buffer->packetCursor;
                game->draw_buffer->packetCursor = quad + 1;
                if (i != 0) {
                    shade = effect->shade;
                    quad->color2.word = quad->color3.word = 0;
                    quad->color0.word = quad->color1.word = shade;
                    quad->xy0.parts.x = quad->xy1.parts.x = screen.projection_scratch;
                    quad->xy2.parts.x = quad->xy3.parts.x = high.parts.x;
                } else {
                    quad->color0.word = quad->color1.word = 0;
                    quad->color2.word = quad->color3.word = effect->shade;
                    quad->xy2.parts.x = quad->xy3.parts.x = screen.projection_scratch;
                    quad->xy0.parts.x = quad->xy1.parts.x = low.parts.x;
                }
                SetPolyG4(quad);
                SetSemiTrans(quad, GPU_SEMITRANS_ON);
                quad->xy0.parts.y = quad->xy2.parts.y = 0;
                quad->xy1.parts.y = quad->xy3.parts.y = high.parts.y;
                addPrim(&game->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + depth, quad);
            }
            mode = game->draw_buffer->packetCursor;
            game->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);
            addPrim(&game->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] + depth, mode);
        }
        next_node = NODE_HEADER(body)->chain_next;
        if (next_node == NULL) {
            break;
        }
        body = NODE_BODY(next_node);
    }
    return 0;
}
