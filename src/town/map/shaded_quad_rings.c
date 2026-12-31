#include "common.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/data.h"
#include "town/map.h"
#include "town/map/animation.h"
#include "town/map/effect.h"
#include "town/shop.h"

/* The ring of shaded quads around an object and the objects linked behind it: its points, its quads and the ring
 * itself.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and those that others
 * call are called only from near by. */

/* Copy the integer part of each 16.16 position component to a projection vertex. */
void copy_position_integer_parts(SVECTOR *destination, const ObjectPosition *position) {
    destination->vx = position->x.w.i;
    destination->vy = position->y.w.i;
    destination->vz = position->z.w.i;
}

/* Updates three offset points, their projected coordinates, and phase-based intensities. */
void update_projected_effect_points(SpriteLinkedScratch *ring, s32 phase, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    u32 phase_bits;
    s32 offset_phase;
    s32 double_phase;
    s32 y_offset;
    s32 x_offset;
    SVECTOR *start_point;
    s32 *depth_cue;
    s32 *projection_flags;
    SVECTOR *mid_point;
    SVECTOR *end_point;
    s16 z_extent;

    phase_bits = phase + 0x800;
    offset_phase = (s16)(phase_bits + 0);
    double_phase = offset_phase << 1;
    ring->ring_color.c.r = ((rsin((position->velocity_x.v >> 16) + double_phase) + 0x1000) / 128);
    ring->ring_color.c.g = ((rsin((position->velocity_y.v >> 16) + double_phase) + 0x1000) / 128);
    ring->ring_color.c.b = ((rsin((position->velocity_z.v >> 16) + double_phase) + 0x1000) / 128);
    start_point = &ring->vertices[0];
    copy_position_integer_parts(start_point, position);
    mid_point = &ring->vertices[1];
    copy_position_integer_parts(mid_point, position);
    end_point = &ring->vertices[2];
    copy_position_integer_parts(end_point, position);
    x_offset = (rsin(offset_phase) * sprite->scale_x) / 4096;
    y_offset = (rcos(offset_phase) * sprite->scale_y) / 4096;
    depth_cue = &ring->depth_cue;
    projection_flags = &ring->gte_flag;
    ring->vertices[0].vx += x_offset;
    ring->vertices[0].vy += y_offset;
    ring->ordering_depth = RotTransPers(start_point, &ring->screen[0].word, depth_cue, projection_flags);
    ring->vertices[1].vx += x_offset;
    ring->vertices[1].vy += y_offset;
    z_extent = sprite->offset_x;
    ring->vertices[1].vz += z_extent / 2;
    ring->ordering_depth =
        ((ring->ordering_depth + RotTransPers(mid_point, &ring->screen[1].word, depth_cue, projection_flags)) / 2) - 8;
    ring->vertices[2].vx += x_offset;
    ring->vertices[2].vy += y_offset;
    ring->vertices[2].vz += sprite->offset_x;
    RotTransPers(end_point, &ring->outer.word, depth_cue, projection_flags);
}

/* Queue each of two adjoining shaded quads if any of its corners is on the screen or just off it. */
void queue_adjacent_shaded_quads(SpriteLinkedScratch *strip) {
    POLY_G4 *poly;
    DR_MODE *tpage;
    GameWork *render_state_ptr = &g_game_work;

    if ((((u16)(strip->screen[0].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[0].point.y + 0x20) < 0x121)) |
        (((u16)(strip->screen[1].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[1].point.y + 0x20) < 0x121)) |
        (((u16)(strip->screen[2].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[2].point.y + 0x20) < 0x121)) |
        (((u16)(strip->screen[3].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[3].point.y + 0x20) < 0x121))) {
        GpuContext *poly_state;
        GpuContext *tpage_state;

        poly_state = render_state_ptr->draw_buffer;
        poly = poly_state->packetCursor;
        poly_state->packetCursor = poly + 1;

        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red0 = 0x383838;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red1 = strip->ring_color.word;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red2 = 0x383838;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red3 = strip->previous_ring_color.word;
        SetPolyG4(poly);
        SetSemiTrans(poly, GPU_SEMITRANS_ON);

        addPrim(&strip->ordering_table[strip->ordering_depth], poly);

        poly->x0 = strip->screen[0].point.x;
        poly->y0 = strip->screen[0].point.y;
        poly->x1 = strip->screen[1].point.x;
        poly->y1 = strip->screen[1].point.y;
        poly->x2 = strip->screen[2].point.x;
        poly->y2 = strip->screen[2].point.y;
        poly->x3 = strip->screen[3].point.x;
        poly->y3 = strip->screen[3].point.y;

        tpage_state = render_state_ptr->draw_buffer;
        tpage = tpage_state->packetCursor;
        tpage_state->packetCursor = tpage + 1;
        SetDrawMode(tpage, 1, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 320, 0), NULL);
        AddPrim(strip->ordering_table + strip->ordering_depth, tpage);
    }

    if ((((u16)(strip->screen[1].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[1].point.y + 0x20) < 0x121)) |
        (((u16)(strip->outer.point.x + 0x20) < 0x181) &&
         ((u16)(strip->outer.point.y + 0x20) < 0x121)) |
        (((u16)(strip->screen[3].point.x + 0x20) < 0x181) &&
         ((u16)(strip->screen[3].point.y + 0x20) < 0x121)) |
        (((u16)(strip->previous_outer.point.x + 0x20) < 0x181) &&
         ((u16)(strip->previous_outer.point.y + 0x20) < 0x121))) {
        GpuContext *poly_state;
        GpuContext *tpage_state;

        poly_state = render_state_ptr->draw_buffer;
        poly = poly_state->packetCursor;
        poly_state->packetCursor = poly + 1;

        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red0 = strip->ring_color.word;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red1 = 0;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red2 = strip->previous_ring_color.word;
        /* BYTES: red, green, blue and the byte after them are stored as one word; storing the members does not match. */
        *(u32 *)&poly->red3 = 0;
        SetPolyG4(poly);
        SetSemiTrans(poly, GPU_SEMITRANS_ON);

        addPrim(&strip->ordering_table[strip->ordering_depth], poly);

        poly->x0 = strip->screen[1].point.x;
        poly->y0 = strip->screen[1].point.y;
        poly->x1 = strip->outer.point.x;
        poly->y1 = strip->outer.point.y;
        poly->x2 = strip->screen[3].point.x;
        poly->y2 = strip->screen[3].point.y;
        poly->x3 = strip->previous_outer.point.x;
        poly->y3 = strip->previous_outer.point.y;

        tpage_state = render_state_ptr->draw_buffer;
        tpage = tpage_state->packetCursor;
        tpage_state->packetCursor = tpage + 1;
        SetDrawMode(tpage, 1, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 320, 0), NULL);
        AddPrim(strip->ordering_table + strip->ordering_depth, tpage);
    }
}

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

/* Draws a shaded quad ring for the object and for each node after it in the draw chain. Returns 0. */
s32 draw_linked_shaded_quad_rings(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *next;

    for (;;) {
        draw_shaded_quad_ring(sprite, position);
        next = NODE_HEADER(object)->chain_next;
        if (next == NULL) {
            break;
        }
        object = NODE_BODY(next);
        position = next->position;
        sprite = next->sprite;
    }
    return 0;
}
