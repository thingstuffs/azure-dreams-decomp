/* Draw a fading ring around the selected bobbing item using sixteen shaded quads between two radii with a common
 * centre. */
#include "shared/sprite_frame_state.h"
#include "town/scene/monster_hut/fading_hatch_ring.h"
#include "shared/game_work.h"
#include "town/menu.h"
#include "town/menu/line_effects.h"

/* Project and enqueue a shaded quad, then enqueue its draw mode packet. */
void project_and_enqueue_shaded_quad(SVECTOR vertex_0, SVECTOR vertex_1, SVECTOR vertex_2, SVECTOR vertex_3,
                                     s32 shade_word) {
    u16 shade = shade_word;
    GpuContext *quad_ctx;
    OutputPair screen_0;
    OutputPair screen_1;
    OutputPair screen_2;
    OutputPair screen_3;
    u32 depth_cue;
    u32 transform_flags;
    s32 depth_or_page;
    GpuContext *draw_ctx;
    DR_MODE *draw_mode;
    ShadedQuadPacket *quad_packet;

    quad_ctx = g_game_work.draw_buffer;
    quad_packet = quad_ctx->packetCursor;
    quad_ctx->packetCursor = quad_packet + 1;
    quad_packet->blue2 = shade;
    quad_packet->green2 = shade;
    quad_packet->red2 = shade;
    quad_packet->blue0 = shade;
    quad_packet->green0 = shade;
    quad_packet->red0 = shade;
    quad_packet->blue3 = 0;
    quad_packet->green3 = 0;
    quad_packet->red3 = 0;
    quad_packet->blue1 = 0;
    quad_packet->green1 = 0;
    quad_packet->red1 = 0;
    SetPolyG4(quad_packet);
    SetSemiTrans(quad_packet, GPU_SEMITRANS_ON);

    depth_or_page = RotTransPers4(&vertex_0, &vertex_1, &vertex_2, &vertex_3,
                                  &screen_0.projected.word, &screen_1.projected.word,
                                  &screen_2.projected.word, &screen_3.projected.word,
                                  &depth_cue, &transform_flags);

    quad_packet->x0 = screen_0.projected.point.x;
    quad_packet->y0 = screen_0.projected.point.y;
    quad_packet->x1 = screen_1.projected.point.x;
    quad_packet->y1 = screen_1.projected.point.y;
    quad_packet->x2 = screen_2.projected.point.x;
    quad_packet->y2 = screen_2.projected.point.y;
    quad_packet->x3 = screen_3.projected.point.x;
    quad_packet->y3 = screen_3.projected.point.y;

    if (depth_or_page >= GPU_ORDER_DEPTH_COUNT) {
        depth_or_page = GPU_ORDER_LAST_DEPTH;
    }
    if (depth_or_page < 0) {
        depth_or_page = 0;
    }

    AddPrim(&g_game_work.draw_buffer->orderTag[26], quad_packet);

    draw_ctx = g_game_work.draw_buffer;
    draw_mode = draw_ctx->packetCursor;
    draw_ctx->packetCursor = draw_mode + 1;
    depth_or_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 320, 0);
    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, depth_or_page, NULL);

    AddPrim(&g_game_work.draw_buffer->orderTag[26], draw_mode);
}

/* Returns the signed low halfword of the trigonometric value times radius shifted right 16 bits. */
static __inline__ s16 scale_trig(s32 trig, s32 radius) {
    return (trig * radius) >> 16;
}

/* Adds the offset to the base coordinate and returns the signed low halfword. */
static __inline__ s16 offset_ring_coordinate(s16 base, s32 offset) {
    return base + offset;
}

/* Builds 16 segments between two radii around a shared center. */
void draw_fading_ring(struct ObjectPosition *center_source, s32 lit_radius, s32 black_radius, s16 shade) {
    SVECTOR center;
    SVECTOR prev_a;
    SVECTOR prev_b;
    SVECTOR point_a;
    SVECTOR point_b;
    SVECTOR *start_a;
    SVECTOR *start_b;
    SVECTOR *point_a_ptr;
    SVECTOR *point_b_ptr;
    s32 angle;
    s32 segment_count;

    copy_position_to_vertex(&center, &center_source->x);
    start_a = &point_a;
    copy_vertex_xyz(start_a, &center);
    start_b = &point_b;
    copy_vertex_xyz(start_b, &center);
    point_a.vx = offset_ring_coordinate(point_a.vx, scale_trig(rsin(0), lit_radius));
    point_a.vy = offset_ring_coordinate(point_a.vy, scale_trig(rcos(0), lit_radius));
    point_b.vx = offset_ring_coordinate(point_b.vx, scale_trig(rsin(0), black_radius));
    point_b.vy = offset_ring_coordinate(point_b.vy, scale_trig(rcos(0), black_radius));
    angle = 0;
    segment_count = 0;
    point_a_ptr = start_a;
    point_b_ptr = start_b;

    do {
        copy_vertex_xyz(&prev_a, point_a_ptr);
        copy_vertex_xyz(&prev_b, point_b_ptr);
        angle += 0x100;
        copy_vertex_xyz(point_a_ptr, &center);
        copy_vertex_xyz(point_b_ptr, &center);
        point_a.vx = offset_ring_coordinate(point_a.vx, scale_trig(rsin(angle), lit_radius));
        point_a.vy = offset_ring_coordinate(point_a.vy, scale_trig(rcos(angle), lit_radius));
        point_b.vx = offset_ring_coordinate(point_b.vx, scale_trig(rsin(angle), black_radius));
        segment_count++;
        point_b.vy = offset_ring_coordinate(point_b.vy, scale_trig(rcos(angle), black_radius));
        project_and_enqueue_shaded_quad(prev_a, prev_b,
                                        point_a,
                                        point_b,
                                        shade);
    } while (segment_count < 0x10);
}
