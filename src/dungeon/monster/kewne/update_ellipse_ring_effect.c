/* Kewne's attack ellipse: its drawing and the particles that trail it. */
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/monster/kewne/kewne_ellipse_ring.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/effect.h"
#include "town/player/overlay_height_data.h"

/* Values of KewneEllipseEffect.state. */
enum KewneRingState {
    KEWNE_RING_PREPARE = 0, /* The ring prepares a texture by drawing concentric quads in a temporary drawing area */
    KEWNE_RING_REGISTER = 1, /* The ring registers its drawing callback and immediately advances */
    KEWNE_RING_BRIGHTEN = 2, /* The ring brightens as it follows Kewne until the attack changes phase */
    /* Stop following and emitting, then lower red by eight per tick and remove the ring at zero */
    KEWNE_RING_FADE = 3,
};

/* Exclusive end_segment for a full ring in emit_concentric_ellipse_quads. */
#define KEWNE_RING_SEGMENTS 0x20 /* Close the ring with a full turn of textured quads */

/* Prepares an ellipse render region, follows the linked position, emits particles, and fades out the
 * effect. */
void update_ellipse_ring_effect(KewneEllipseEffect *ring, ObjectPosition *position, SpriteFrameState *sprite) {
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
    s32 center_x;
    s32 packed_size;
    s32 state;
    u8 decay_level;
    u8 rise_level;

    initial_page = g_game_work.draw_buffer;
    base_page = upper_draw_context;
    state = ring->state;
    alternate_page = initial_page != base_page;
    packet_list = &initial_page->orderTag[GPU_ORDER_DEPTH_BASE];

    if (state == KEWNE_RING_PREPARE) {
        page_packet = initial_page->packetCursor;
        initial_page->packetCursor = page_packet + 1;
        SetDrawArea(page_packet, &g_game_work.draw_buffer->draw.clip);
        AddPrim(packet_list, page_packet);

        draw_y = 272;
        draw_region.area.x = 832;
        draw_region.area.y = 256;
        draw_region.area.w = 32;
        draw_region.area.h = 32;
        center_x = 848;
        draw_region.center_x = center_x;
        adjust_y = alternate_page;
        if (adjust_y != 0) {
            draw_y = 48;
        }
        draw_region.center_y = draw_y;

        emit_concentric_ellipse_quads(16, 16, 0, 0, center_x, draw_region.center_y,
                                      &ring->center_color, &ring->rim_color, packet_list, 0, KEWNE_RING_SEGMENTS);

        rect_page = g_game_work.draw_buffer;
        rect_packet = rect_page->packetCursor;
        rect_page->packetCursor = rect_packet + 1;
        /* BYTES: Separate channel and command stores change the rectangle setup. */
        *(u32 *)&rect_packet->r0 = GPU_COLOR_WORD(GPU_TILE, GPU_RGB_BLACK);
        setlen(rect_packet, GPU_TILE_LENGTH);
        rect_packet->x0 = draw_region.area.x;
        draw_y = draw_region.area.y;
        if (adjust_y != 0) {
            draw_y -= OVERLAY_BUFFER_HEIGHT;
        }
        /* BYTES: Reading the dimensions separately changes the size transfer. */
        packed_size = *(s32 *)&draw_region.area.w;
        rect_packet->y0 = draw_y;
        /* BYTES: Separate width and height stores change the packet write. */
        *(s32 *)&rect_packet->w = packed_size;
        AddPrim(packet_list, rect_packet);

        region_page = g_game_work.draw_buffer;
        region_packet = region_page->packetCursor;
        region_page->packetCursor = region_packet + 1;
        SetDrawArea(region_packet, &draw_region.area);
        AddPrim(packet_list, region_packet);
        ring->state++;
    } else if (state == KEWNE_RING_REGISTER) {
        register_node(NODE_HEADER(ring), draw_linked_segment_aligned_quads);
        ring->state++;
    } else if (state == KEWNE_RING_FADE) {
        decay_level = sprite->color.c.r;
        if (decay_level != 0) {
            decay_level -= 8;
            sprite->color.c.r = decay_level;
            if (decay_level == 0) {
                NODE_MARK_REMOVE(ring);
            }
        }
    } else {
        rise_level = sprite->color.c.r;
        if (rise_level < 0xC0) {
            sprite->color.c.r = rise_level + 0x20;
        }
        if (ring->phase_at_spawn != *ring->source_phase) {
            ring->state++;
        }
    }
    steps_left = 4;
    if (ring->state != KEWNE_RING_FADE) {
        position->x.w.i = ring->source_position->x.w.i;
        position->y.w.i = ring->source_position->y.w.i;
        position->z.w.i = ring->source_position->z.w.i - 12;
        do {
            spawn_randomized_motion_sprite(NODE_HEADER(ring), FACING_DIRECTION(*ring->source_facing),
                                           0xFF);
            next_steps = steps_left - 1;
            steps_left = next_steps;
        } while (next_steps > 0);
    }
}

/* Creates an ellipse effect that follows the parent and fades once the parent's action phase changes. */
void create_ellipse_ring_effect(ObjectNodeHeader *parent, s16 *source_facing, u8 *source_phase) {
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteFrameState *display;
    KewneEllipseEffect *ring;
    ObjectPosition *parent_position;
    u16 coordinate;

    effect = alloc_list_node(NODE_WITH_SPRITE, &parent->next);
    if (effect != NULL) {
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
        display->scale_x = display->scale_y = ONE;
        display->color.word = 0;
        display->depth_bias = 8;

        parent_position = parent->position;
        ring = NODE_BODY(effect);
        ring->source_facing = source_facing;
        ring->source_phase = source_phase;
        ring->source_position = parent_position;
        ring->phase_at_spawn = *source_phase;
        ring->center_color = 0x40;
        ring->rim_color = 0;
    }
}

/* Moves the sprite against its stored direction while it is above the ground, slows it down, and removes it when it
 * stops. */
void update_directional_effect_motion(ReverseDirectionParticleBody *particle, ObjectPosition *position) {
    s16 height;
    height = sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i + 2);
    if (position->z.w.i < height) {
        position->x.v -= (dir_step_x[particle->direction] * particle->speed) << 11;
        position->y.v -= (dir_step_y[particle->direction] * particle->speed) << 11;
        position->z.v += (0xC0 - particle->speed) << 10;
    }
    particle->speed -= 8;
    if (particle->speed <= 0) {
        NODE_MARK_REMOVE(particle);
    }
}

/* Creates a sprite near its parent, with a random offset and speed, that moves against the supplied direction. */
void spawn_randomized_motion_sprite(ObjectNodeHeader *parent, s16 direction, s32 color) {
    ObjectNodeHeader *object;
    SpriteFrameState *draw;
    ReverseDirectionParticleBody *particle;
    object = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &parent->next);
    if (object != NULL) {
        object->update_callback = update_directional_effect_motion;
        register_node(object, project_sprite_chain);
        object->position->x.w.i = parent->position->x.w.i + (rand() & 0x3F) - 0x20;
        object->position->y.w.i = parent->position->y.w.i + (rand() & 0x3F) - 0x20;
        object->position->z.w.i = parent->position->z.w.i + (rand() & 0x3F) - 0x20;
        draw = object->sprite;
        particle = NODE_BODY(object);
        draw->source = kewne_motion_particle_sprite_source;
        draw->scale_x = draw->scale_y = ONE;
        draw->color.word = color;
        draw->depth_bias = 8;
        particle->direction = direction;
        particle->speed = (rand() & 0xFF) | 0x80;
    }
}

/*
 * Adds radius times the trigonometric value shifted right eight bits to the center, returning a
 * signed 16-bit coordinate.
 */
static __inline__ s16 project_ring_coordinate(s32 radius, s32 trig, u16 center) {
    return center + ((radius * trig) >> 8);
}

/* Emit colored quads between two concentric elliptical arcs. */
void emit_concentric_ellipse_quads(u16 radius_a_x, u16 radius_a_y, u16 radius_b_x, u16 radius_b_y,
                                   u16 center_x, s16 center_y, s32 *color_b_ptr, s32 *color_a_ptr,
                                   u32 *draw_bucket, s32 start_segment, s32 end_segment) {
    GameWork *work = &g_game_work;
    s16 limit;
    s16 segment;
    s32 angle;
    s32 cosine;
    s32 sine;
    s32 prev_cosine;
    s32 prev_sine;
    POLY_GT4 *prim;
    s32 x, y;

    angle = (s16)start_segment << 7;
    prim = work->draw_buffer->packetCursor;
    cosine = rcos(angle) >> 4;
    sine = rsin(angle) >> 4;
    limit = end_segment;
    for (segment = start_segment; segment < limit; segment++) {
        angle += 0x80;
        prev_cosine = cosine;
        cosine = rcos(angle) >> 4;
        prev_sine = sine;
        sine = rsin(angle) >> 4;

        /* BYTES: Storing the channels one by one adds stores; SetPolyGT4 then writes the code byte. */
        *(u32 *)&prim->r0 = *(u32 *)&prim->r1 = *color_b_ptr;
        /* BYTES: Storing the color by member changes the compiled unit. */
        *(u32 *)&prim->r2 = *(u32 *)&prim->r3 = *color_a_ptr;
        SetPolyGT4(prim);
        prim->u0 = prim->u2 = 1;
        prim->u1 = prim->u3 = 2;
        prim->v2 = prim->v3 = prim->v0 = prim->v1 = 251;
        x = project_ring_coordinate(radius_b_x, prev_cosine, center_x);
        prim->x0 = x;
        y = project_ring_coordinate(radius_b_y, prev_sine, center_y);
        prim->y0 = y;
        x = project_ring_coordinate(radius_b_x, cosine, center_x);
        prim->x1 = x;
        y = project_ring_coordinate(radius_b_y, sine, center_y);
        prim->y1 = y;
        x = project_ring_coordinate(radius_a_x, prev_cosine, center_x);
        prim->x2 = x;
        y = project_ring_coordinate(radius_a_y, prev_sine, center_y);
        prim->y2 = y;
        x = project_ring_coordinate(radius_a_x, cosine, center_x);
        prim->x3 = x;
        y = project_ring_coordinate(radius_a_y, sine, center_y);
        prim->y3 = y;
        prim->tpage = 0x133;
        AddPrim(draw_bucket, prim);
        prim++;
    }
    work->draw_buffer->packetCursor = prim;
}
