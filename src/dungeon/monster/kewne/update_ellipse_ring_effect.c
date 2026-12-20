/* Kewne actor rendering, moving sprite effects, and projected ellipse geometry. */
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "modules/dungeon_ovl_9c32d4.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/effect.h"

/* Prepares an ellipse render region, follows the linked position, emits particles, and fades out the
 * effect. */
void update_ellipse_ring_effect(KewneEllipseEffect *actor, ObjectPosition *output, SpriteFrameState *sprite)
{
    EllipseDrawRegion draw_region;
    GpuContext *initial_page;
    GpuContext *rect_page;
    GpuContext *region_page;
    GpuContext *base_page;
    u32 *packet_list;
    DR_AREA *page_packet;
    TILE *rect_packet;
    DR_AREA *region_packet;
    u8 alternate_page;
    u8 adjust_y;
    s16 steps_left;
    s16 next_steps;
    s32 draw_y;
    s32 texture_u;
    s32 packed_size;
    s32 state;
    u8 decay_level;
    u8 rise_level;

    initial_page = DUNGEON_INITIAL;
    base_page = upper_draw_context;
    state = actor->state;
    alternate_page = initial_page != base_page;
    packet_list = &initial_page->orderTag[GPU_ORDER_DEPTH_BASE];

    if (state == 0) {
        page_packet = initial_page->packetCursor;
        initial_page->packetCursor = page_packet + 1;
        SetDrawArea(page_packet, &DUNGEON_FROM_PAGE->draw.clip);
        AddPrim(packet_list, page_packet);

        draw_y = 0x110;
        draw_region.area.x = 0x340;
        draw_region.area.y = 0x100;
        draw_region.area.w = 0x20;
        draw_region.area.h = 0x20;
        texture_u = 0x350;
        draw_region.texture_u = texture_u;
        adjust_y = alternate_page;
        if (adjust_y != 0) {
            draw_y = 0x30;
        }
        draw_region.texture_v = draw_y;

        emit_concentric_ellipse_quads(0x10, 0x10, 0, 0, texture_u, draw_region.texture_v,
                      &actor->outer_color, &actor->inner_color, packet_list, 0, 0x20);

        rect_page = DUNGEON_FROM_PAGE;
        rect_packet = rect_page->packetCursor;
        rect_page->packetCursor = rect_packet + 1;
        /* BYTES: Separate channel and command stores change the rectangle setup (bytes-20261220-603, bytes-20261220-604). */
        *(u32 *)&rect_packet->r0 = 0x60000000;
        setlen(rect_packet, 3);
        rect_packet->x0 = draw_region.area.x;
        draw_y = draw_region.area.y;
        if (adjust_y != 0) {
            draw_y -= 0xE0;
        }
        /* BYTES: Reading the dimensions separately changes the size transfer (bytes-20261220-606-74, bytes-20261220-611). */
        packed_size = *(s32 *)&draw_region.area.w;
        rect_packet->y0 = draw_y;
        /* BYTES: Separate width and height stores change the packet write (bytes-20261220-605, bytes-20261220-606-76). */
        *(s32 *)&rect_packet->w = packed_size;
        AddPrim(packet_list, rect_packet);

        region_page = DUNGEON_FROM_PAGE;
        region_packet = region_page->packetCursor;
        region_page->packetCursor = region_packet + 1;
        SetDrawArea(region_packet, &draw_region.area);
        AddPrim(packet_list, region_packet);
        actor->state++;
    } else if (state == 1) {
        register_node(NODE_HEADER(actor), draw_linked_segment_aligned_quads);
        actor->state++;
    } else if (state == 3) {
        decay_level = sprite->color.c.r;
        if (decay_level != 0) {
            decay_level -= 8;
            sprite->color.c.r = decay_level;
            if (decay_level == 0) {
                NODE_HEADER(actor)->flags |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            }
        }
    } else {
        rise_level = sprite->color.c.r;
        if (rise_level < 0xC0) {
            sprite->color.c.r = rise_level + 0x20;
        }
        if (actor->phase_at_spawn != *actor->source_phase) {
            actor->state++;
        }
    }
    steps_left = 4;
    if (actor->state != 3) {
        output->x.w.i = actor->source_position->x.w.i;
        output->y.w.i = actor->source_position->y.w.i;
        output->z.w.i = actor->source_position->z.w.i - 0xC;
        do {
            spawn_randomized_motion_sprite(NODE_HEADER(actor), (*actor->source_facing >> 9) & 7,
                0xFF);
            next_steps = steps_left - 1;
            steps_left = next_steps;
        } while ((next_steps << 16) > 0);
    }
}

/* Creates an ellipse effect linked to the parent's position and watches the supplied state byte for a
 * change. */
void create_ellipse_ring_effect(ObjectNodeHeader *parent, s16 *source_facing, u8 *source_phase)
{
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteFrameState *display;
    KewneEllipseEffect *state;
    ObjectPosition *parent_position;
    u16 coordinate;

    effect = allocate_list_node(0x12, &parent->next);
    if (effect != 0) {
        effect->update_callback = update_ellipse_ring_effect;
        position = effect->position;

        coordinate = parent->position->x.w.i;
        position->velocity_x.w.i = coordinate;
        position->x.w.i = coordinate;

        coordinate = parent->position->y.w.i;
        position->velocity_y.w.i = coordinate;
        position->y.w.i = coordinate;

        coordinate = parent->position->z.w.i;
        position->velocity_z.w.i = coordinate;
        position->z.w.i = coordinate;

        display = effect->sprite;
        display->source = kewne_ellipse_ring_sprite_source;
        display->scale_y = 0x1000;
        display->scale_x = 0x1000;
        display->color.word = 0;
        display->depth_bias = 8;

        parent_position = parent->position;
        state = NODE_BODY(effect);
        state->source_facing = source_facing;
        state->source_phase = source_phase;
        state->source_position = parent_position;
        state->phase_at_spawn = *source_phase;
        state->outer_color = 0x40;
        state->inner_color = 0;
    }
}

/* Moves the effect along its direction while below the terrain height, reduces speed, and removes it when
 * stopped. */
void advance_directional_effect_motion(KewneMotionSprite *state, ObjectPosition *position)
{
    s16 height;
    s16 speed;
    height = sample_terrain_surface_height((u16)position->x.w.i,
        (u16)position->y.w.i, position->z.w.i + 2);
    if (position->z.w.i < height) {
        position->x.v -= (dir_step_x[state->direction] * state->speed) << 11;
        position->y.v -= (dir_step_y[state->direction] * state->speed) << 11;
        position->z.v += (0xC0 - state->speed) << 10;
    }
    speed = state->speed - 8;
    state->speed = speed;
    if (speed <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a sprite near its parent with randomized position and speed along the supplied direction. */
void spawn_randomized_motion_sprite(ObjectNodeHeader *parent, s16 direction, s32 value)
{
    ObjectNodeHeader *object;
    SpriteFrameState *draw;
    KewneMotionSprite *state;
    object = allocate_list_node(0x212, &parent->next);
    if (object != 0) {
        object->update_callback = advance_directional_effect_motion;
        register_node(object, project_sprite_chain);
        object->position->x.w.i = parent->position->x.w.i + (rand() & 0x3F) - 0x20;
        object->position->y.w.i = parent->position->y.w.i + (rand() & 0x3F) - 0x20;
        object->position->z.w.i = parent->position->z.w.i + (rand() & 0x3F) - 0x20;
        draw = object->sprite;
        state = NODE_BODY(object);
        draw->source = kewne_motion_particle_sprite_source;
        draw->scale_x = draw->scale_y = 0x1000;
        draw->color.word = value;
        draw->depth_bias = 8;
        state->direction = direction;
        state->speed = (rand() & 0xFF) | 0x80;
    }
}

/*
 * Adds radius times the trigonometric value shifted right eight bits to the center, returning a
 * signed 16-bit coordinate.
 */
static __inline__ s16 project_ring_coordinate(s32 radius, s32 trig, u16 center)
{
    return center + ((radius * trig) >> 8);
}

/* The loop keeps its field cursor at POLY_GT4.tpage and submits the packet from its tag. */
#define ELLIPSE_QUAD_FROM_TPAGE(cursor) ((POLY_GT4 *)((cursor) - 0x1A))

/* Emit colored quads between two concentric elliptical arcs. */
void emit_concentric_ellipse_quads(u16 radius_a_x, u16 radius_a_y, u16 radius_b_x, u16 radius_b_y,
                   u16 center_x, s16 center_y, s32 *color_b_ptr, s32 *color_a_ptr,
                   u32 *draw_bucket, s32 start_segment, s32 end_segment)
{
    ovl_9c32d4_809A38E4_RingRadii radii;
    /* UNION: The initialized segment_limit local holds the endpoint used by the ellipse loop. */
    union { u16 v; } segment_limit = {0};
    u16 segment;
    s32 scale_b_x;
    s32 scale_b_y;
    s32 scale_a_x;
    s32 scale_a_y;
    s32 angle;
    s32 sin_angle;
    s32 cos_angle;
    s32 prev_sin;
    s32 prev_cos;
    POLY_GT4 *prim;
    POLY_GT4 *submit_prim;
    u8 *next_vertex;
    u8 *vertex_data;
    GpuContext **graphics_ptr;
    u8 *graphics;
    u16 next_segment;
    s32 outer_prev_x;
    s32 outer_prev_y;
    s32 outer_next_x;
    s32 outer_next_y;
    s32 inner_prev_x;
    s32 inner_prev_y;
    s32 inner_next_x;
    s32 inner_next_y;

    s32 color_b;
    s32 color_a;

    vertex_data = (u8 *)((s16)start_segment);
    angle = (s32)vertex_data << 7;
    radii.inner_x = radius_a_x;
    graphics_ptr = &g_game_work.draw_buffer;
    /* one local holds the context, then the address of its packet cursor */
    graphics = (u8 *)*graphics_ptr;
    graphics += 0x8D0;
    prim = *(void **)graphics;
    radii.inner_y = radius_a_y;
    radii.outer_x = radius_b_x;
    radii.outer_y = radius_b_y;
    sin_angle = rcos(angle) >> 4;
    cos_angle = rsin(angle) >> 4;
    segment_limit.v = end_segment;
    segment = start_segment;

    vertex_data = (u8 *)((s32)vertex_data < (s16)end_segment);
    if (vertex_data != 0) {
        scale_b_x = radii.outer_x;
        scale_b_y = radii.outer_y;
        scale_a_x = radii.inner_x;
        do {
            scale_a_y = radii.inner_y;
            vertex_data = (u8 *)&prim->tpage;
        } while (0);
        do {
            angle += 0x80;
            prev_sin = sin_angle;
            sin_angle = rcos(angle) >> 4;
            prev_cos = cos_angle;
            cos_angle = rsin(angle);
            cos_angle = cos_angle >> 4;

            color_b = *color_b_ptr;
            *(u32 *)(vertex_data - 0x0A) = color_b;
            *(u32 *)(vertex_data - 0x16) = color_b;
            color_a = *color_a_ptr;
            *(u32 *)(vertex_data + 0x0E) = color_a;
            *(u32 *)(vertex_data + 0x02) = color_a;
            SetPolyGT4(prim);

            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->u2 = 1;
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->u0 = 1;
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->u3 = 2;
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->u1 = 2;
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->v1 = 0xFB;
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->v0 = 0xFB;
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->v3 = 0xFB;
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->v2 = 0xFB;

            outer_prev_x = project_ring_coordinate(scale_b_x, prev_sin, center_x);
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->x0 = outer_prev_x;
            outer_prev_y = project_ring_coordinate(scale_b_y, prev_cos, center_y);
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->y0 = outer_prev_y;
            outer_next_x = project_ring_coordinate(scale_b_x, sin_angle, center_x);
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->x1 = outer_next_x;
            outer_next_y = project_ring_coordinate(scale_b_y, cos_angle, center_y);
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->y1 = outer_next_y;
            inner_prev_x = project_ring_coordinate(scale_a_x, prev_sin, center_x);
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->x2 = inner_prev_x;
            inner_prev_y = project_ring_coordinate(scale_a_y, prev_cos, center_y);
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->y2 = inner_prev_y;
            inner_next_x = project_ring_coordinate(scale_a_x, sin_angle, center_x);
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->x3 = inner_next_x;
            inner_next_y = project_ring_coordinate(scale_a_y, cos_angle, center_y);
            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->y3 = inner_next_y;

            ELLIPSE_QUAD_FROM_TPAGE(vertex_data)->tpage = 0x133;

            submit_prim = prim;
            AddPrim(draw_bucket, submit_prim);
            prim++;
            next_vertex = vertex_data + sizeof(*prim);
            next_segment = segment;
            next_segment += 1;
            vertex_data = next_vertex;
            segment = next_segment;
        } while (((s32)(u32)next_segment << 16) < ((s32)(u32)segment_limit.v << 16));
    }
    (*graphics_ptr)->packetCursor = prim;
}
