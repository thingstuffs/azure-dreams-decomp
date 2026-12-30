#include "shared/direction.h"
#include "dungeon/level/tile_flags.h"
#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
/* Five-point effect geometry, orbiting animation, and movement toward an attack target. */
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "dungeon/spell/lagrave.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/mesh.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/level/movement_limits.h"
#include "sdk/libgpu_types.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/actor_property_flags.h"
#include "shared/ot_link.h"
#include "dungeon/effect.h"
#include "town/player/overlay_height_data.h"

#define ORBIT_POINT_COUNT 5

void (*const lagrave_entry)(ApproachingImpactSpellBody *state, ObjectPosition *motion,
                            SpriteFrameState *appearance) = update_lagrave_spell;

/* Moves a rotating, shrinking sprite along its velocity with a sinusoidal height offset until its
   duration ends. */
void update_shrinking_arc_effect(RandomAngleSpriteEffectBody *body, ObjectPosition *position,
                                 SpriteFrameState *sprite) {
    s32 pos_x;
    s32 pos_y;
    s32 velocity_x;
    s32 velocity_y;
    s32 scale_step;
    u16 scale;

    body->owner->child_updates++;
    body->elapsed++;
    pos_x = position->x.v;
    velocity_x = position->velocity_x.v;
    pos_y = position->y.v;
    velocity_y = position->velocity_y.v;
    position->x.v = pos_x + velocity_x;
    position->y.v = pos_y + velocity_y;
    body->base_z += position->velocity_z.v;
    position->z.v = body->base_z - ((rsin((ANGLE_HALF_TURN / body->duration) * body->elapsed) >> 4) << 14);
    scale_step = 0x200 / body->duration;
    scale = sprite->scale_y;
    sprite->angle_z += 0x300;
    scale -= scale_step;
    sprite->scale_x = sprite->scale_y = scale;
    if (body->elapsed > body->duration) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates a randomly rotated gray sprite with copied motion, the owner's duration, and a saved
   starting height. */
void *create_shrinking_arc_effect(ApproachingImpactSpellBody *owner, ObjectPosition *source_position) {
    s32 random_value;
    s32 initial_z;
    s32 angle_random;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    RandomAngleSpriteEffectBody *effect_state;
    ObjectPosition *position;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect->update_callback = update_shrinking_arc_effect;
        effect_state->owner = owner;
        effect_state->elapsed = 0;
        effect_state->duration = owner->travel_frames;
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->source = shrinking_arc_sprite_source;
        sprite->clut = CLUT_ID(EFFECT_PALETTE_BASE_X, EFFECT_PALETTE_ROW_Y);
        sprite->flags |= SPRITE_OWN_CLUT;
        angle_random = rand();
        random_value = angle_random;
        if (random_value < 0) {
            angle_random = random_value + 0xFFF;
        }
        sprite->angle_z = (random_value % ANGLE_FULL_TURN);
        sprite->scale_x = sprite->scale_y = ONE / 4;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        *position = *source_position;
        initial_z = position->z.v;
        effect_state->base_z = initial_z;
        return effect;
    }
    return NULL;
}

/* Projects five radial line segments between successive animation steps and queues them at their
   average depth. */
void queue_radial_line_burst(FivePointOrbitBody *effect_data, ObjectPosition *origin, s16 step_index, s16 duration) {
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    LINE_G2 *line;
    DR_MODE *mode;
    GameWork *work = &g_game_work;
    s32 i;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    for (i = 0; i < ORBIT_POINT_COUNT; i++) {
        line = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = line + 1;
        setlen(line, GPU_LINE_G2_LENGTH);
        line->code = GPU_LINE_G2 | GPU_CODE_SEMI_TRANS;
        line->r0 = effect_data->red;
        line->g0 = effect_data->green;
        line->b0 = effect_data->blue;
        line->r1 = effect_data->red;
        line->g1 = effect_data->green;
        line->b1 = effect_data->blue;
        scratch->vertices[0].vx = scratch->vertices[1].vx = origin->x.w.i;
        scratch->step_x.v = ((rsin(i * 0x333 + effect_data->angle) >> 4) * effect_data->scale) << 8;
        scratch->vertices[0].vx += (scratch->step_x.v / duration * (step_index - 1)) >> 16;
        scratch->vertices[1].vx += (scratch->step_x.v / duration * step_index) >> 16;
        scratch->vertices[0].vy = scratch->vertices[1].vy = origin->y.w.i;
        scratch->step_y.v = ((rcos(i * 0x333 + effect_data->angle) >> 4) * effect_data->scale) << 8;
        scratch->vertices[0].vy += (scratch->step_y.v / duration * (step_index - 1)) >> 16;
        scratch->vertices[1].vy += (scratch->step_y.v / duration * step_index) >> 16;
        scratch->vertices[0].vz = scratch->vertices[1].vz = origin->z.w.i;
        scratch->delta_z = (effect_data->ground_height << 16) - origin->z.v;
        scratch->vertices[0].vz += ((scratch->delta_z >> duration) << (step_index - 1)) >> 16;
        scratch->vertices[1].vz += ((scratch->delta_z >> duration) << step_index) >> 16;
        scratch->start_depth = RotTransPers(&scratch->vertices[0], &scratch->screen[0].word, &scratch->depth_cue,
                                            &scratch->gte_flag);
        scratch->end_depth = RotTransPers(&scratch->vertices[1], &scratch->screen[1].word, &scratch->depth_cue,
                                          &scratch->gte_flag);
        line->x0 = scratch->screen[0].parts.x;
        line->y0 = scratch->screen[0].parts.y;
        line->x1 = scratch->screen[1].parts.x;
        line->y1 = scratch->screen[1].parts.y;
        scratch->ot_index = (scratch->start_depth + scratch->end_depth) / 2;
        if (scratch->ot_index < GPU_ORDER_DEPTH_COUNT) {
            addPrim(&scratch->ordering_table[scratch->ot_index], line);
            mode = work->draw_buffer->packetCursor;
            work->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, effect_data->blend_mode, 0, 0) & 0xFFFF, NULL);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }
}
/* Builds five translucent quads between the effect's interpolated points and queues their draw modes
   by depth. */

void build_and_enqueue_five_translucent_quads_between_interpolated_points(FivePointOrbitBody *shape,
                                                                          ObjectPosition *position, s16 scale_num,
                                                                          s16 scale_den) {
    GameWork *gfx_slot = &g_game_work;
    GpuContext *gfx = gfx_slot->draw_buffer;
    s32 edge = 0;
    s32 scale = scale_num;
    s32 divisor = scale_den;
    s32 interpolate = scale < divisor;
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;

    scratch->ordering_table = &gfx->orderTag[GPU_ORDER_DEPTH_BASE];
    do {
        u16 start_x;
        POLY_G4 *packet;
        DR_MODE *mode_packet;
        s32 coord_delta;
        u16 end_x;
        u16 vertex_z;
        u16 vertex_y;
        u32 depth;

        packet = gfx_slot->draw_buffer->packetCursor;
        gfx_slot->draw_buffer->packetCursor = packet + 1;

        setlen(packet, GPU_POLY_G4_LENGTH);
        packet->code = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;
        packet->red0 = shape->red;
        packet->green0 = shape->green;
        packet->blue0 = shape->blue;
        packet->red1 = shape->red;
        packet->green1 = shape->green;
        packet->blue1 = shape->blue;
        packet->red2 = shape->red;
        packet->green2 = shape->green;
        packet->blue2 = shape->blue;
        packet->red3 = shape->red;
        packet->green3 = shape->green;
        packet->blue3 = shape->blue;

        start_x = shape->x[edge].w.i;

        scratch->vertices[0].vx = scratch->vertices[2].vx = start_x;

        coord_delta = shape->x[(edge + 2) % ORBIT_POINT_COUNT].v - shape->x[edge].v;
        scratch->step_x.v = coord_delta;
        if (interpolate) {
            scratch->step_x.v = (coord_delta / divisor) * scale;
        }

        end_x = shape->x[edge].w.i + scratch->step_x.w.i;
        scratch->vertices[1].vx = scratch->vertices[3].vx = end_x;

        vertex_y = shape->y[edge].w.i;
        scratch->vertices[0].vy = scratch->vertices[2].vy = vertex_y;

        coord_delta = shape->y[(edge + 2) % ORBIT_POINT_COUNT].v - shape->y[edge].v;
        scratch->step_y.v = coord_delta;
        if (interpolate) {
            scratch->step_y.v = (coord_delta / divisor) * scale;
        }

        vertex_y = shape->y[edge].w.i + scratch->step_y.w.i;
        scratch->vertices[1].vy = scratch->vertices[3].vy = vertex_y;

        vertex_z = position->z.w.i - shape->quad_height;
        scratch->vertices[0].vz = scratch->vertices[1].vz = vertex_z;

        vertex_z = position->z.w.i;
        scratch->vertices[2].vz = vertex_z;
        scratch->vertices[3].vz = vertex_z;

        scratch->ot_index = RotAverage4(
            &scratch->vertices[0], &scratch->vertices[1],
            &scratch->vertices[2], &scratch->vertices[3],
            &scratch->screen[0].word, &scratch->screen[1].word,
            &scratch->screen[2].word, &scratch->screen[3].word,
            &scratch->depth_cue, &scratch->gte_flag);

        packet->x0 = scratch->screen[0].parts.x;
        packet->y0 = scratch->screen[0].parts.y;
        packet->x1 = scratch->screen[1].parts.x;
        packet->y1 = scratch->screen[1].parts.y;
        packet->x2 = scratch->screen[2].parts.x;
        packet->y2 = scratch->screen[2].parts.y;
        packet->x3 = scratch->screen[3].parts.x;
        packet->y3 = scratch->screen[3].parts.y;

        depth = scratch->ot_index;
        if (depth < GPU_ORDER_DEPTH_COUNT) {

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode_packet = gfx_slot->draw_buffer->packetCursor;
            gfx_slot->draw_buffer->packetCursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF,
                        GetTPage(TEXTURE_4BIT, shape->blend_mode, 0, 0), NULL);

            addPrim(&scratch->ordering_table[scratch->ot_index], mode_packet);
        }

        edge++;
    } while (edge < ORBIT_POINT_COUNT);
}

/* Adds the radius-scaled trigonometric component to the fixed-point center coordinate. */
static __inline__ s32 radial_coordinate(s32 center, s32 trig, s16 radius) {
    return center + (((trig >> 4) * radius) << 8);
}

/*
 * Builds two colored vertical quads for each of five radial targets, interpolating their moving
 * edges from adjacent saved X/Y points over the supplied duration. Projects and queues each quad
 * with its draw mode only for depths below 0x1E0.
 */
void queue_perimeter_vertical_quads(FivePointOrbitBody *effect, ObjectPosition *origin, s16 step_in, s16 duration_in) {
    s32 step = step_in;
    s32 duration = duration_in;

    POLY_G4 *quad;
    DR_MODE *mode;
    s32 tag_mask;
    s32 point_angle;
    s32 target_x;
    s32 target_y;
    s32 radial_y;
    u32 ot_index;
    s32 interpolate;
    SVECTOR *vertex_base;
    s32 point_index;
    s32 radial_cosine;
    ProjectedQuadScratch *scratch;
    GameWork *game_work;
    SVECTOR *v1;
    SVECTOR *v2;
    SVECTOR *v3;
    s32 *sxy0;
    s32 *sxy1;
    s32 *sxy2;
    s32 *sxy3;
    s32 *depth_cue;
    s32 *gte_flags;

    game_work = &g_game_work;
    point_index = 0;
    scratch = PROJECTED_QUAD_SCRATCH;
    interpolate = step < duration;
    vertex_base = &scratch->vertices[0];
    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    for (; point_index < ORBIT_POINT_COUNT; point_index++) {
        point_angle = (point_index * 2 + 1) * (ANGLE_FULL_TURN / 10);
        target_x = radial_coordinate(origin->x.v, rsin(point_angle + effect->angle), effect->scale);
        radial_cosine = rcos(point_angle + effect->angle);
        radial_cosine >>= 4;
        radial_y = origin->y.v +
                   ((radial_cosine * effect->scale) << 8);
        target_y = radial_y;
        quad = game_work->draw_buffer->packetCursor;
        game_work->draw_buffer->packetCursor = quad + 1;
        setlen(quad, GPU_POLY_G4_LENGTH);
        quad->code = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;
        quad->red0 = effect->red;
        quad->green0 = effect->green;
        quad->blue0 = effect->blue;
        quad->red1 = effect->red;
        quad->green1 = effect->green;
        quad->blue1 = effect->blue;
        quad->red2 = effect->red;
        quad->green2 = effect->green;
        quad->blue2 = effect->blue;
        quad->red3 = effect->red;
        quad->green3 = effect->green;
        quad->blue3 = effect->blue;
        scratch->vertices[0].vx = scratch->vertices[2].vx = effect->x[point_index].w.i;
        scratch->step_x.v = target_x - effect->x[point_index].v;
        if (interpolate != 0) {
            scratch->step_x.v = (scratch->step_x.v / duration) * step;
        }
        scratch->vertices[1].vx = scratch->vertices[3].vx = effect->x[point_index].w.i + scratch->step_x.w.i;
        scratch->vertices[0].vy = scratch->vertices[2].vy = effect->y[point_index].w.i;
        scratch->step_y.v = target_y - effect->y[point_index].v;
        if (interpolate != 0) {
            scratch->step_y.v = (scratch->step_y.v / duration) * step;
        }
        scratch->vertices[1].vy = scratch->vertices[3].vy = effect->y[point_index].w.i + scratch->step_y.w.i;
        scratch->vertices[0].vz = scratch->vertices[1].vz = origin->z.w.i - effect->quad_height;
        scratch->vertices[3].vz = scratch->vertices[2].vz = origin->z.w.i;
        v1 = &scratch->vertices[1];
        v2 = &scratch->vertices[2];
        v3 = &scratch->vertices[3];
        sxy0 = &scratch->screen[0].word;
        sxy1 = &scratch->screen[1].word;
        sxy2 = &scratch->screen[2].word;
        sxy3 = &scratch->screen[3].word;
        depth_cue = &scratch->depth_cue;
        gte_flags = &scratch->gte_flag;
        scratch->ot_index = RotAverage4(vertex_base, v1, v2, v3,
                                        sxy0, sxy1, sxy2, sxy3,
                                        depth_cue, gte_flags);
        quad->x0 = scratch->screen[0].parts.x;
        quad->y0 = scratch->screen[0].parts.y;
        quad->x1 = scratch->screen[1].parts.x;
        quad->y1 = scratch->screen[1].parts.y;
        quad->x2 = scratch->screen[2].parts.x;
        quad->y2 = scratch->screen[2].parts.y;
        quad->x3 = scratch->screen[3].parts.x;
        quad->y3 = scratch->screen[3].parts.y;
        ot_index = scratch->ot_index;
        if (ot_index < GPU_ORDER_DEPTH_COUNT) {
            u32 ot_address = ot_index << 2;

            tag_mask = OT_LENGTH_MASK;
            ot_address += (u32)scratch->ordering_table;
            OT_SETADDR(quad, OT_GETADDR(ot_address, OT_ADDRESS_MASK), tag_mask, OT_ADDRESS_MASK);
            ot_index = scratch->ot_index;
            OT_SETADDR(&scratch->ordering_table[ot_index], quad, tag_mask, OT_ADDRESS_MASK);
            mode = game_work->draw_buffer->packetCursor;
            game_work->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_OFF,
                        GetTPage(TEXTURE_4BIT, effect->blend_mode, 0, 0),
                        NULL);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
        quad = game_work->draw_buffer->packetCursor;
        game_work->draw_buffer->packetCursor = quad + 1;
        setlen(quad, GPU_POLY_G4_LENGTH);
        quad->code = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;
        quad->red0 = effect->red;
        quad->green0 = effect->green;
        quad->blue0 = effect->blue;
        quad->red1 = effect->red;
        quad->green1 = effect->green;
        quad->blue1 = effect->blue;
        quad->red2 = effect->red;
        quad->green2 = effect->green;
        quad->blue2 = effect->blue;
        quad->red3 = effect->red;
        quad->green3 = effect->green;
        quad->blue3 = effect->blue;
        scratch->vertices[0].vx = scratch->vertices[2].vx = effect->x[(point_index + 1) % ORBIT_POINT_COUNT].w.i;
        scratch->step_x.v = target_x - effect->x[(point_index + 1) % ORBIT_POINT_COUNT].v;
        if (interpolate != 0) {
            scratch->step_x.v = (scratch->step_x.v / duration) * step;
        }
        scratch->vertices[1].vx = scratch->vertices[3].vx =
            effect->x[(point_index + 1) % ORBIT_POINT_COUNT].w.i + scratch->step_x.w.i;
        scratch->vertices[0].vy = scratch->vertices[2].vy = effect->y[(point_index + 1) % ORBIT_POINT_COUNT].w.i;
        scratch->step_y.v = target_y - effect->y[(point_index + 1) % ORBIT_POINT_COUNT].v;
        if (interpolate != 0) {
            scratch->step_y.v = (scratch->step_y.v / duration) * step;
        }
        scratch->vertices[1].vy = scratch->vertices[3].vy =
            effect->y[(point_index + 1) % ORBIT_POINT_COUNT].w.i + scratch->step_y.w.i;
        scratch->ot_index = RotAverage4(vertex_base, v1, v2, v3,
                                        sxy0, sxy1, sxy2, sxy3,
                                        depth_cue, gte_flags);
        quad->x0 = scratch->screen[0].parts.x;
        quad->y0 = scratch->screen[0].parts.y;
        quad->x1 = scratch->screen[1].parts.x;
        quad->y1 = scratch->screen[1].parts.y;
        quad->x2 = scratch->screen[2].parts.x;
        quad->y2 = scratch->screen[2].parts.y;
        quad->x3 = scratch->screen[3].parts.x;
        quad->y3 = scratch->screen[3].parts.y;
        ot_index = scratch->ot_index;
        if (ot_index < GPU_ORDER_DEPTH_COUNT) {
            u32 ot_address = ot_index << 2;

            tag_mask = OT_LENGTH_MASK;
            ot_address += (u32)scratch->ordering_table;
            OT_SETADDR(quad, OT_GETADDR(ot_address, OT_ADDRESS_MASK), tag_mask, OT_ADDRESS_MASK);
            ot_index = scratch->ot_index;
            OT_SETADDR(&scratch->ordering_table[ot_index], quad, tag_mask, OT_ADDRESS_MASK);
            mode = game_work->draw_buffer->packetCursor;
            game_work->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_OFF,
                        GetTPage(TEXTURE_4BIT, effect->blend_mode, 0, 0),
                        NULL);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }
}

/* Queues a translucent full-screen overlay with countdown-dependent color and removes the effect when
   the count ends. */
void draw_screen_overlay_fade(ScreenOverlayFadeBody *effect, ObjectPosition *unused_position,
                              SpriteFrameState *sprite) {

    s8 green_blue;
    TILE *overlay;

    effect->owner->child_updates++;
    overlay = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = overlay + 1;
    overlay->w = 320;
    overlay->h = OVERLAY_BUFFER_HEIGHT;
    overlay->x0 = 0;
    overlay->y0 = 0;
    overlay->r0 = 0xC0;
    green_blue = -0x40 - (sprite->frame_ticks * 0xC);
    overlay->g0 = overlay->b0 = green_blue;
    SetTile(overlay);
    overlay->code |= GPU_CODE_SEMI_TRANS;
    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], overlay);
    sprite->frame_ticks--;
    if (sprite->frame_ticks == 0) {
        NODE_MARK_REMOVE(effect);
    }
}

void create_screen_overlay_effect(FivePointOrbitBody *orbit) {
    ObjectNodeHeader *object;
    ScreenOverlayFadeBody *body;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = draw_screen_overlay_fade;
        object->sprite->frame_ticks = 16;
        body = NODE_BODY(object);
        body->owner = orbit->owner;
    }
}

/* Values of FivePointOrbitBody.state. */
enum FivePointOrbitState {
    ORBIT_RADIAL_LINES = 0, /* Five short lines travel outward toward the ground */
    ORBIT_DRAW_STAR = 1, /* Five translucent strips extend to alternate points to draw a star */
    ORBIT_TRACE_PERIMETER = 2, /* Keep the star visible while tracing the upright perimeter panels over four ticks */
    ORBIT_SPIN_AND_RAISE = 3, /* Accelerate the spin and raise the sides for sixteen ticks */
    ORBIT_SHRINK_AND_BRIGHTEN = 4, /* Shrink while green and blue rise to the level of red */
    /* Expand the star and its wider perimeter while fading all three colors for 32 ticks */
    ORBIT_EXPAND_AND_FADE = 5,
    ORBIT_REMOVE = 6, /* Mark the orbit node for removal */
    ORBIT_STATE_COUNT = 7, /* The update skips the switch for any state outside the seven defined states */
};

/* Animates five orbiting points through line, quad, spin, expansion, and fade phases before removal. */
void update_five_point_orbit_effect(FivePointOrbitBody *effect, ObjectPosition *position) {
    s32 point_index;
    s32 green_blue_level;
    s32 fade;
    u16 angle_step;
    s16 angle_sum;
    s32 signed_angle;
    s32 angle_dividend;
    s32 state;

    effect->owner->child_updates++;
    effect->timer++;

    for (point_index = 0; point_index < ORBIT_POINT_COUNT; point_index++) {
        effect->x[point_index].v =
            position->x.v + (((rsin(point_index * 0x333 + effect->angle) >> 4) * effect->scale) << 8);
        effect->y[point_index].v =
            position->y.v + (((rcos(point_index * 0x333 + effect->angle) >> 4) * effect->scale) << 8);
    }

    state = effect->state;
    if ((u32)state >= ORBIT_STATE_COUNT) {
        return;
    }

    switch (state) {
    case ORBIT_RADIAL_LINES:
        queue_radial_line_burst(effect, position, effect->timer, effect->duration);
        if (effect->timer < effect->duration) {
            return;
        }
        position->z.v = effect->ground_height << 16;
        effect->timer = 0;
        effect->state++;
        return;

    case ORBIT_DRAW_STAR:
        build_and_enqueue_five_translucent_quads_between_interpolated_points(effect, position, effect->timer,
                                                                             effect->duration);
        if (effect->timer < effect->duration) {
            return;
        }
        effect->timer = 0;
        effect->duration = 4;
        effect->state++;
        return;

    case ORBIT_TRACE_PERIMETER:
        build_and_enqueue_five_translucent_quads_between_interpolated_points(effect, position, 0, 0);
        queue_perimeter_vertical_quads(effect, position, effect->timer, effect->duration);
        if (effect->timer < effect->duration) {
            return;
        }
        effect->blend_mode = BLEND_RATE_ADD_QUARTER;
        effect->timer = 0;
        effect->duration = 16;
        effect->state++;
        return;

    case ORBIT_SPIN_AND_RAISE:
        effect->angle_step += 0x10;
        effect->angle += effect->angle_step;
        signed_angle = effect->angle;
        effect->quad_height += 16;
        effect->angle = signed_angle % ANGLE_FULL_TURN;
        build_and_enqueue_five_translucent_quads_between_interpolated_points(effect, position, 0, 0);
        queue_perimeter_vertical_quads(effect, position, 0, 0);
        if (effect->timer < effect->duration) {
            return;
        }
        effect->timer = 0;
        effect->state++;
        return;

    case ORBIT_SHRINK_AND_BRIGHTEN:
        angle_step = effect->angle_step;
        angle_sum = effect->angle;
        green_blue_level = effect->blue;
        angle_step += 0x10;
        angle_sum += angle_step;
        signed_angle = angle_sum;
        angle_dividend = signed_angle;
        green_blue_level += 0x0C;
        effect->green = effect->blue = green_blue_level;
        effect->angle_step = angle_step;
        effect->angle = angle_sum;
        effect->scale -= 4;
        if (angle_dividend < 0) {
            angle_dividend += 0xFFF;
        }
        effect->angle = signed_angle - ((angle_dividend >> 12) << 12);
        build_and_enqueue_five_translucent_quads_between_interpolated_points(effect, position, 0, 0);
        queue_perimeter_vertical_quads(effect, position, 0, 0);
        if (effect->timer < effect->duration) {
            return;
        }
        create_screen_overlay_effect(effect);
        effect->timer = 0;
        effect->duration = 32;
        effect->state++;
        return;

    case ORBIT_EXPAND_AND_FADE:
        angle_step = effect->angle_step;
        angle_sum = effect->angle;
        fade = effect->blue;
        angle_step += 0x10;
        angle_sum += angle_step;
        signed_angle = angle_sum;
        angle_dividend = signed_angle;
        fade -= 6;
        effect->red = effect->green = effect->blue = fade;
        effect->angle_step = angle_step;
        effect->angle = angle_sum;
        effect->scale += 0x0C;
        if (angle_dividend < 0) {
            angle_dividend += 0xFFF;
        }
        effect->angle = signed_angle - ((angle_dividend >> 12) << 12);
        build_and_enqueue_five_translucent_quads_between_interpolated_points(effect, position, 0, 0);
        effect->scale = (u16)effect->scale * 2;

        for (point_index = 0; point_index < ORBIT_POINT_COUNT; point_index++) {
            effect->x[point_index].v =
                position->x.v + (((rsin(point_index * 0x333 + effect->angle) >> 4) * effect->scale) << 9);
            effect->y[point_index].v =
                position->y.v + (((rcos(point_index * 0x333 + effect->angle) >> 4) * effect->scale) << 9);
        }

        queue_perimeter_vertical_quads(effect, position, 0, 0);
        effect->scale >>= 1;
        if (effect->timer < effect->duration) {
            return;
        }

        effect->timer = 0;
        effect->state++;
        return;

    case ORBIT_REMOVE:
        NODE_MARK_REMOVE(effect);
        return;
    }
}

/* Creates a controller for five orbiting points with copied motion, initial counters, and the supplied
   setting. */
void *create_five_point_orbit_effect(ApproachingImpactSpellBody *owner, ObjectPosition *origin, s16 ground_height) {
    ObjectNodeHeader *obj;
    FivePointOrbitBody *effect;
    ObjectPosition *position;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        obj->update_callback = update_five_point_orbit_effect;
        effect = NODE_BODY(obj);
        effect->owner = owner;
        effect->duration = 8;
        effect->quad_height = 2;
        effect->scale = 0x48;
        effect->blend_mode = BLEND_RATE_ADD;
        effect->state = ORBIT_RADIAL_LINES;
        effect->timer = 0;
        effect->angle = 0;
        effect->angle_step = 0;
        effect->red = 0xC0;
        effect->green = effect->blue = 0;
        effect->ground_height = ground_height;
        position = obj->position;
        *position = *origin;
        return obj;
    }
    return NULL;
}

/* spell.phase of the spell. */
enum ApproachingImpactPhase {
    APPROACHING_IMPACT_BEGIN = 0,
    APPROACHING_IMPACT_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    APPROACHING_IMPACT_FLY = 2, /* fly to the target, then create the points */
    APPROACHING_IMPACT_ORBIT = 3, /* wait eight ticks while the five lines of the point effect shoot out */
    APPROACHING_IMPACT_HIT = 4, /* wait 68 ticks, then do the damage */
    APPROACHING_IMPACT_WAIT_PARTS = 5, /* wait until no part is left, then remove */
    APPROACHING_IMPACT_FLY_ASTRAY = 6, /* without a target, fly up to eight tiles ahead */
};

/* Runs the Lagrave spell: flies from the caster to the target, shows the five-point orbit and hits with fire.
 * Without a target flies up to eight tiles ahead and hits nothing. */
void update_lagrave_spell(ApproachingImpactSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectPosition fallback;
    SVECTOR offset;
    s16 floor_height;
    s32 phase;
    s32 x_distance;
    s32 timing_z_delta;
    s32 distance_base_z;
    s32 velocity_base_z;
    s32 distance_height_offset;
    s32 velocity_height_offset;
    s32 z_delta;
    s32 next_state;
    s32 direction_or_offset;
    s32 axis_or_steps;
    s32 x_delta;
    s32 x_scaled;
    s16 end_tile_x;
    s16 tile_x;
    s16 tile_y;
    s32 y_delta;
    SpriteFrameState *source_sprite;
    ObjectPosition *destination;
    ObjectNodeHeader *caster_node;
    ActorRecord *owner;
    ActorRecord *target;
    ObjectPosition *origin;
    ActorRecord *target_actor;
    SpriteFrameState *grid_source;
    s16 *x_step_table;
    s16 *x_steps;
    s16 end_tile_y;

    phase = body->spell.phase;
    owner = body->spell.caster;
    body->timer++;
    switch (phase) {
    case APPROACHING_IMPACT_BEGIN:
        body->timer = 0;
        body->spell.phase++;
        body->direction = FACING_DIRECTION(owner->creature.facing);
        sprite->color.word = COLOR_NEUTRAL;
    /* fallthrough */
    case APPROACHING_IMPACT_AT_CASTER:
        caster_node = NODE_HEADER(owner);
        source_sprite = caster_node->sprite;
        if (get_sprite_attachment_offset(source_sprite->source, source_sprite, &offset, 0) == NULL &&
            !(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }
        origin = caster_node->position;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        position->z.w.i = origin->z.w.i;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += offset.vx;
            position->y.w.i += offset.vy;
            position->z.w.i += offset.vz;
        } else {
            position->z.w.i -= 64;
        }
        if (!(*body->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        target = owner->creature.target;
        if (target != NULL) {
            destination = NODE_HEADER(target)->position;
            x_distance = abs(destination->x.w.i - position->x.w.i);
            offset.vx = x_distance;
            offset.vy = abs(destination->y.w.i - position->y.w.i);
            target_actor = owner->creature.target;
            distance_height_offset = entity_height_offsets[target_actor->creature.species] << 16;
            timing_z_delta = destination->z.w.i - distance_height_offset;
            distance_base_z = position->z.w.i + 0x300000;
            timing_z_delta -= distance_base_z;
            offset.vz = abs(timing_z_delta);
            body->travel_frames = x_distance;
            for (axis_or_steps = 1; axis_or_steps < 3; axis_or_steps++) {
                s16 distance = (&offset.vx)[axis_or_steps];

                if (distance > body->travel_frames) {
                    body->travel_frames = distance;
                }
            }
            body->travel_frames >>= 4;
            if (body->travel_frames == 0) {
                body->travel_frames = 1;
            }
            position->velocity_x.v = (destination->x.v - position->x.v) / body->travel_frames;
            position->velocity_y.v = (destination->y.v - position->y.v) / body->travel_frames;
            velocity_height_offset = entity_height_offsets[owner->creature.target->creature.species] << 16;
            z_delta = destination->z.v - velocity_height_offset;
            velocity_base_z = position->z.v + 0x300000;
            z_delta -= velocity_base_z;
            position->velocity_z.v = z_delta / body->travel_frames;
            create_shrinking_arc_effect(body, position);
            next_state = (u16)body->spell.phase + 1;
        } else {
            x_steps = dir_step_x;
            axis_or_steps = 0;
            grid_source = caster_node->sprite;
            tile_x = grid_source->tile_x;
            tile_y = grid_source->tile_y;
            end_tile_x = tile_x;
            end_tile_y = tile_y;
            do {
                if (is_next_tile_blocked_or_without_floor(tile_origin(tile_x), tile_origin(tile_y),
                                                          owner->creature.ground_height,
                                                          body->direction << DIRECTION_SHIFT) != 0) {
                    goto grid_hit;
                }
                direction_or_offset = body->direction;
                floor_height = sample_terrain_surface_height(tile_center(tile_x + dir_step_x[direction_or_offset]),
                                                             tile_center(tile_y + dir_step_y[direction_or_offset]),
                                                             owner->creature.ground_height - HEIGHT_STEP);
                if (floor_height > TERRAIN_NO_FLOOR) {
                    break;
                }
                if ((s16)(floor_height - owner->creature.ground_height) < -SPELL_ASTRAY_MAX_RISE) {
                    break;
                }
                axis_or_steps++;
                tile_x += dir_step_x[body->direction];
                tile_y += dir_step_y[body->direction];
                end_tile_y = tile_y;
                end_tile_x = tile_x;
            } while (axis_or_steps < SPELL_ASTRAY_TILE_LIMIT);
            destination = &fallback;
            x_scaled = end_tile_x << 16;
            x_step_table = x_steps;
            x_scaled >>= 10;
            goto grid_coords;
grid_hit:
            destination = &fallback;
            x_scaled = end_tile_x << 16;
            x_step_table = x_steps;
            x_scaled >>= 10;
grid_coords:
            x_delta = x_scaled;
            direction_or_offset = (x_step_table[body->direction] + 1) << 5;
            x_delta += direction_or_offset;
            destination->x.w.i = x_delta;
            x_delta <<= 16;
            y_delta = tile_origin(end_tile_y) + ((dir_step_y[body->direction] + 1) << 5);
            destination->y.w.i = y_delta;
            x_delta >>= 16;
            destination->z.w.i = position->z.w.i;
            y_delta <<= 16;
            x_delta -= position->x.w.i;
            x_delta = __builtin_abs(x_delta);
            offset.vx = x_delta;
            y_delta >>= 16;
            y_delta -= position->y.w.i;
            y_delta = __builtin_abs(y_delta);
            offset.vy = y_delta;
            body->travel_frames = x_delta;
            if (offset.vy > (s16)x_delta) {
                body->travel_frames = offset.vy;
            }
            body->travel_frames >>= 4;
            if (body->travel_frames == 0) {
                body->travel_frames = 1;
            }
            position->velocity_x.v = (fallback.x.v - position->x.v) / body->travel_frames;
            position->velocity_y.v = (destination->y.v - position->y.v) / body->travel_frames;
            position->velocity_z.v = 0;
            create_shrinking_arc_effect(body, position);
            next_state = APPROACHING_IMPACT_FLY_ASTRAY;
        }
        goto set_state;
    case APPROACHING_IMPACT_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (body->timer < body->travel_frames) {
            break;
        }
        create_five_point_orbit_effect(body, position, owner->creature.target->creature.ground_height);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        body->timer = 0;
        body->spell.phase++;
        break;
    case APPROACHING_IMPACT_ORBIT:
        if (body->timer >= 8) {
            body->timer = 0;
            body->spell.phase++;
            break;
        }
        body->child_updates = 0;
        return;
    case APPROACHING_IMPACT_HIT:
        if (body->timer < 68) {
            break;
        }
        apply_attack_power_and_element_effects(owner->creature.target, 0x18, body->spell.variant, ACTOR_ELEMENT_FIRE,
                                               body->direction << DIRECTION_SHIFT, owner, 1);
        body->timer = 0;
        body->spell.phase++;
        break;
    case APPROACHING_IMPACT_WAIT_PARTS:
        if (body->child_updates == 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(body);
        }
        break;
    case APPROACHING_IMPACT_FLY_ASTRAY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (body->timer < body->travel_frames) {
            break;
        }
        next_state = APPROACHING_IMPACT_WAIT_PARTS;
set_state:
        body->spell.phase = next_state;
        body->timer = 0;
    }
    body->child_updates = 0;
}
