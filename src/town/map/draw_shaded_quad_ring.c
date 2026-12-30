#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "town/map.h"
#include "town/map/effect.h"
#include "town/shop.h"
#include "town/data.h"

/* Draws a closed ring of shaded quads using evenly spaced angular samples. */
void draw_shaded_quad_ring(SpriteFrameState *sprite, ObjectPosition *position) {
    SpriteLinkedScratch *scratch;
    GpuContext *draw_buffer;
    s32 segment;
    s16 angle_sum;
    s16 angle;
    s32 saved_outer_xy;
    s32 saved_inner_xy;
    s32 saved_middle_xy;
    u32 saved_color;

    angle_sum = 0;
    scratch = LINKED_SPRITE_SCRATCH;
    ring_segment_count = ring_segment_counts[get_monster_hut_size_index()];
    draw_buffer = g_game_work.draw_buffer;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    update_projected_effect_points(scratch, 0, position, sprite);
    saved_color = scratch->previous_ring_color.word = scratch->ring_color.word;
    saved_inner_xy = scratch->screen[2].word = scratch->screen[0].word;
    saved_middle_xy = scratch->screen[3].word = scratch->screen[1].word;
    saved_outer_xy = scratch->previous_outer.word = scratch->outer.word;

    for (segment = 0; segment < ring_segment_count - 1; segment++) {
        angle = angle_sum + ANGLE_FULL_TURN / ring_segment_count;
        angle_sum = angle;
        update_projected_effect_points(scratch, angle, position, sprite);
        if ((u32)scratch->ordering_depth < GPU_ORDER_DEPTH_LIMIT) {
            queue_adjacent_shaded_quads(scratch);
        }
        scratch->previous_ring_color.word = scratch->ring_color.word;
        scratch->screen[2].word = scratch->screen[0].word;
        scratch->screen[3].word = scratch->screen[1].word;
        scratch->previous_outer.word = scratch->outer.word;
    }

    angle = angle_sum + ANGLE_FULL_TURN / ring_segment_count;
    update_projected_effect_points(scratch, angle, position, sprite);
    scratch->ring_color.word = saved_color;
    scratch->screen[0].word = saved_inner_xy;
    scratch->screen[1].word = saved_middle_xy;
    scratch->outer.word = saved_outer_xy;
    if ((u32)scratch->ordering_depth < GPU_ORDER_DEPTH_LIMIT) {
        queue_adjacent_shaded_quads(scratch);
    }
}
