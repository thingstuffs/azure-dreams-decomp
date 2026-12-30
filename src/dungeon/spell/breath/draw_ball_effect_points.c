#include "engine/graphics/sprite_scratch.h"
#include "dungeon/effect.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "shared/dungeon_effect_views.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"

/* Mark the Breath particle chain active and queue its in-range points as brightness-scaled additive pixels. */
s32 draw_ball_effect_points(PointRecord *first_point, ObjectPosition *first_position) {
    PointRecord *point;
    ObjectPosition *position;
    GameWork *render_state;
    GpuContext *render_ctx;
    void *packet_start;
    SpriteQuadScratch *scratch;
    PointPacket *tile;
    DR_MODE *draw_mode;
    GpuContext *final_render_ctx;
    s32 color_value;
    u16 draw_page;
    ObjectNodeHeader *next_node;
    PointRecord *next_point;

    particle_effect_active = PARTICLE_ACTIVITY_SEEN;
    point = first_point;
    position = first_position;
    render_state = &g_game_work;
    scratch = SPRITE_SCRATCH;

    render_ctx = g_game_work.draw_buffer;
    packet_start = render_ctx->packetCursor;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    for (;;) {
        tile = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = tile + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &tile->xy, &scratch->depth_cue, &scratch->gte_flag);
        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            tile->color.word = point->color;
            color_value = tile->color.c.r * point->brightness;
            if (color_value < 0) {
                color_value += 255;
            }
            tile->color.c.r = color_value >> 8;
            color_value = tile->color.c.g * point->brightness;
            if (color_value < 0) {
                color_value += 255;
            }
            tile->color.c.g = color_value >> 8;
            color_value = tile->color.c.b * point->brightness;
            if (color_value < 0) {
                color_value += 255;
            }
            tile->color.c.b = color_value >> 8;
            setlen(tile, GPU_TILE_1_LENGTH);
            tile->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);
            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, draw_page, NULL);
            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }
        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != NULL) {
            next_point = NODE_BODY(next_node);
            point = next_point;
            position = next_node->position;
            continue;
        }
        break;
    }
    final_render_ctx = render_state->draw_buffer;
    final_render_ctx->packetCursor = scratch->packet_cursor;
    return 0;
}
