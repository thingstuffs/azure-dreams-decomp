#include "dungeon/level/tile_flags.h"
#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
/* Five-point effect geometry, orbiting animation, and movement toward an attack target. */
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "dungeon/effect/mesh/create_shrinking_arc_effect.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/mesh.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "sdk/libgpu_types.h"
void (*const dungeon_ovl_1930844_entry)(ApproachingImpactSpellBody *state, ObjectPosition *motion, SpriteFrameState *appearance) = update_approaching_impact_effect;

/* Moves a rotating, shrinking sprite along its velocity with a sinusoidal height offset until its
   duration ends. */
void advance_shrinking_arc_effect(RandomAngleSpriteEffectBody *body, ObjectPosition *motion, SpriteFrameState *visual) {
    s32 pos_x;
    s32 pos_y;
    s32 velocity_x;
    s32 velocity_y;
    s32 scale_step;
    u16 scale;

    body->owner->child_updates++;
    body->elapsed++;
    pos_x = motion->x.v;
    velocity_x = motion->velocity_x.v;
    pos_y = motion->y.v;
    velocity_y = motion->velocity_y.v;
    motion->x.v = pos_x + velocity_x;
    motion->y.v = pos_y + velocity_y;
    body->initial_z =
        body->initial_z + motion->velocity_z.v;
    motion->z.v =
        body->initial_z -
        ((rsin((0x800 / body->duration) *
                        body->elapsed) >> 4) << 0xE);
    scale_step = 0x200 / body->duration;
    scale = visual->scale_y; visual->angle_z += 0x300;
    scale -= scale_step;
    visual->scale_x = visual->scale_y = scale;
    if (body->elapsed > body->duration) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates a randomly rotated gray sprite with copied motion, the owner's duration, and a saved
   starting height. */
void * create_shrinking_arc_effect(ApproachingImpactSpellBody *owner, ObjectPosition *source_position)
{
    s32 random_value;
    s32 initial_z;
    s32 rounded_random;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    RandomAngleSpriteEffectBody *effect_state;
    ObjectPosition *position;

    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        effect_state = NODE_BODY(effect);
        effect->update_callback = advance_shrinking_arc_effect;
        effect_state->owner = owner;
        effect_state->elapsed = 0;
        effect_state->duration = owner->travel_frames;
        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
        sprite->source = shrinking_arc_sprite_source;
        sprite->clut = 0x7E00;
        sprite->flags |= SPRITE_OWN_CLUT;
        rounded_random = rand();
        random_value = rounded_random;
        if (random_value < 0) {
            rounded_random = random_value + 0xFFF;
        }
        sprite->angle_z = (random_value % 4096);
        sprite->scale_x = sprite->scale_y = 0x400;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        *position = *source_position;
        initial_z = position->z.v;
        effect_state->initial_z = initial_z;
        return effect;
    }
    return 0;
}

/* Projects five radial line segments between successive animation steps and queues them at their
   average depth. */
void queue_radial_line_burst(FivePointOrbitBody *effect_data, ObjectPosition *origin, s16 step_index, s16 scale_factor)
{
    ProjectedQuadScratch *scratch = PROJECTED_QUAD_SCRATCH;
    LINE_G2 *line;
    DR_MODE *mode;
    GameWork *work = &g_game_work;
    s32 i;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    for (i = 0; i < 5; i++) {
        line = work->draw_buffer->packetCursor;
        work->draw_buffer->packetCursor = line + 1;
        setlen(line, 4);
        line->code = 0x52;
        line->r0 = effect_data->red;
        line->g0 = effect_data->green;
        line->b0 = effect_data->blue;
        line->r1 = effect_data->red;
        line->g1 = effect_data->green;
        line->b1 = effect_data->blue;
        scratch->vertices[0].vx = scratch->vertices[1].vx = origin->x.w.i;
        scratch->step_x.v = ((rsin(i * 0x333 + effect_data->angle) >> 4) * effect_data->scale) << 8;
        scratch->vertices[0].vx += (scratch->step_x.v / scale_factor * (step_index - 1)) >> 16;
        scratch->vertices[1].vx += (scratch->step_x.v / scale_factor * step_index) >> 16;
        scratch->vertices[0].vy = scratch->vertices[1].vy = origin->y.w.i;
        scratch->step_y.v = ((rcos(i * 0x333 + effect_data->angle) >> 4) * effect_data->scale) << 8;
        scratch->vertices[0].vy += (scratch->step_y.v / scale_factor * (step_index - 1)) >> 16;
        scratch->vertices[1].vy += (scratch->step_y.v / scale_factor * step_index) >> 16;
        scratch->vertices[0].vz = scratch->vertices[1].vz = origin->z.w.i;
        scratch->step_z = (effect_data->ground_height << 16) - origin->z.v;
        scratch->vertices[0].vz += ((scratch->step_z >> scale_factor) << (step_index - 1)) >> 16;
        scratch->vertices[1].vz += ((scratch->step_z >> scale_factor) << step_index) >> 16;
        scratch->start_depth = RotTransPers(&scratch->vertices[0], &scratch->screen[0].word, &scratch->depth_cue,
                                            &scratch->gte_flag);
        scratch->end_depth = RotTransPers(&scratch->vertices[1], &scratch->screen[1].word, &scratch->depth_cue,
                                          &scratch->gte_flag);
        line->x0 = scratch->screen[0].parts.x;
        line->y0 = scratch->screen[0].parts.y;
        line->x1 = scratch->screen[1].parts.x;
        line->y1 = scratch->screen[1].parts.y;
        scratch->ot_index = (scratch->start_depth + scratch->end_depth) / 2;
        if ((u32)scratch->ot_index < 0x1E0) {
            addPrim(&scratch->ordering_table[scratch->ot_index], line);
            mode = work->draw_buffer->packetCursor;
            work->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, 0, GetTPage(0, effect_data->blend_mode, 0, 0) & 0xFFFF, 0);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }
}
/* Builds five translucent quads between the effect's interpolated points and queues their draw modes
   by depth. */

void build_and_enqueue_five_translucent_quads_between_interpolated_points(FivePointOrbitBody *shape, ObjectPosition *position, s16 scale_num, s16 scale_den)
{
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
        u16 coord;
        u16 vertex_y;
        u32 depth;

        packet = gfx_slot->draw_buffer->packetCursor;
        gfx_slot->draw_buffer->packetCursor = packet + 1;

        setlen(packet, 8);
        packet->code = 0x3A;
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

        start_x = (u16)shape->x[edge].w.i;

        scratch->vertices[0].vx = scratch->vertices[2].vx = start_x;

        coord_delta = shape->x[(edge + 2) % 5].v - shape->x[edge].v;
        scratch->step_x.v = coord_delta;
        if (interpolate) {
            scratch->step_x.v = (coord_delta / divisor) * scale;
        }

        coord = (u16)shape->x[edge].w.i + scratch->step_x.w.i;
        scratch->vertices[1].vx = scratch->vertices[3].vx = coord;

        vertex_y = (u16)shape->y[edge].w.i;
        scratch->vertices[0].vy = scratch->vertices[2].vy = vertex_y;

        coord_delta = shape->y[(edge + 2) % 5].v - shape->y[edge].v;
        scratch->step_y.v = coord_delta;
        if (interpolate) {
            scratch->step_y.v = (coord_delta / divisor) * scale;
        }

        vertex_y = (u16)shape->y[edge].w.i + scratch->step_y.w.i;
        scratch->vertices[1].vy = scratch->vertices[3].vy = vertex_y;

        coord = (u16)position->z.w.i - shape->quad_height;
        scratch->vertices[0].vz = scratch->vertices[1].vz = coord;

        coord = (u16)position->z.w.i;
        scratch->vertices[2].vz = coord;
        scratch->vertices[3].vz = coord;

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
        if (depth < 0x1E0) {

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode_packet = gfx_slot->draw_buffer->packetCursor;
            gfx_slot->draw_buffer->packetCursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, 0,
                (u16)GetTPage(0, shape->blend_mode, 0, 0), 0);


            addPrim(&scratch->ordering_table[scratch->ot_index], mode_packet);
        }

        edge++;
    } while (edge < 5);
}

/* Adds the radius-scaled trigonometric component to the fixed-point center coordinate. */
static __inline__ s32 radial_coordinate(s32 center, s32 trig, s16 radius)
{
    return center + (((trig >> 4) * radius) << 8);
}


/*
 * Builds two colored vertical quads for each of five radial targets, interpolating their moving
 * edges from adjacent saved X/Y points over the supplied duration. Projects and queues each quad
 * with its draw mode only for depths below 0x1E0.
 */
void queue_perimeter_vertical_quads(FivePointOrbitBody *effect, ObjectPosition *origin, s16 step_in, s16 duration_in)
{
    s32 step = step_in;
    s32 duration = duration_in;

    POLY_G4 *quad;
    DR_MODE *mode;
    s32 link_mask;
    s32 angle_x_or_mask_2;
    s32 target_x;
    s32 target_y;
    s32 radial_y;
    s32 interpolate;
    SVECTOR *vertex_base;
    s16 next_end_y;
    u32 *link;
    s32 next_delta_y;
    s32 next_delta_x;
    s32 point_index;
    s32 next_index;
    u16 top_z;
    s32 row_off;
    s32 modulo_result;
    s32 first_ot_slot;
    s32 second_ot_slot;
    ProjectedQuadScratch *scratch;
    GameWork *context_slot;
    SVECTOR *v1;
    SVECTOR *v2;
    SVECTOR *v3;
    s32 *sxy0;
    s32 *sxy1;
    s32 *sxy2;
    s32 *sxy3;
    s32 *depth;
    s32 *flag;
    GpuContext *render_context = g_game_work.draw_buffer;

    context_slot = &g_game_work;
    point_index = 0;
    scratch = PROJECTED_QUAD_SCRATCH;
    interpolate = step < duration;
    vertex_base = &scratch->vertices[0];
    scratch->ordering_table = &render_context->orderTag[GPU_ORDER_DEPTH_BASE];
    for (; point_index < 5; point_index = next_index) {
        angle_x_or_mask_2 = (point_index * 2 + 1) * 0x199;
        target_x = radial_coordinate(origin->x.v, rsin(angle_x_or_mask_2 + effect->angle), effect->scale);
        row_off = rcos(angle_x_or_mask_2 + effect->angle);
        row_off >>= 4;
        radial_y = origin->y.v +
            ((row_off * effect->scale) << 8);
        target_y = radial_y;
        quad = context_slot->draw_buffer->packetCursor;
        context_slot->draw_buffer->packetCursor = quad + 1;
        setlen(quad, 8);
        quad->code = 0x3A;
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
        /* BYTES: Shifting the step changes the width of the load used for the quad setup. */
        scratch->vertices[1].vx = scratch->vertices[3].vx = effect->x[point_index].w.i + scratch->step_x.w.i;
        scratch->vertices[0].vy = scratch->vertices[2].vy = effect->y[point_index].w.i;
        scratch->step_y.v = target_y - effect->y[point_index].v;
        if (interpolate != 0) {
            scratch->step_y.v = (scratch->step_y.v / duration) * step;
        }
        /* BYTES: Shifting the step changes the width of the load used for the quad setup. */
        scratch->vertices[1].vy = scratch->vertices[3].vy = effect->y[point_index].w.i + scratch->step_y.w.i;
        scratch->vertices[0].vz = scratch->vertices[1].vz = origin->z.w.i - effect->quad_height;
        top_z = origin->z.w.i;
        v1 = &scratch->vertices[1];
        v2 = &scratch->vertices[2];
        v3 = &scratch->vertices[3];
        sxy0 = &scratch->screen[0].word;
        sxy1 = &scratch->screen[1].word;
        sxy2 = &scratch->screen[2].word;
        sxy3 = &scratch->screen[3].word;
        depth = &scratch->depth_cue;
        flag = &scratch->gte_flag;
        scratch->ot_index = RotAverage4(vertex_base, v1, v2, v3,
                                   sxy0, sxy1, sxy2, sxy3,
                                   depth, (scratch->vertices[2].vz = top_z,
                                    scratch->vertices[3].vz = top_z,
                                    flag));
        quad->x0 = scratch->screen[0].parts.x;
        quad->y0 = scratch->screen[0].parts.y;
        quad->x1 = scratch->screen[1].parts.x;
        quad->y1 = scratch->screen[1].parts.y;
        quad->x2 = scratch->screen[2].parts.x;
        quad->y2 = scratch->screen[2].parts.y;
        quad->x3 = scratch->screen[3].parts.x;
        quad->y3 = scratch->screen[3].parts.y;
        link = (u32 *)scratch->ot_index;
        if ((u32)link < 0x1E0) {
            GpuContext *ctx;

            first_ot_slot = (u32)link << 2;
            link_mask = 0xFF000000;
            first_ot_slot += (unsigned long)scratch->ordering_table;
            setaddr(quad, getaddr((u32 *)first_ot_slot));
            link = (u32 *)scratch->ot_index;
            link = (u32 *)((u32)link << 2);
            link = (u32 *)((u8 *)link + (unsigned long)scratch->ordering_table);
            *link = (*link & link_mask) | ((u32)quad & 0xFFFFFF);
            ctx = context_slot->draw_buffer;
            mode = ctx->packetCursor;
            ctx->packetCursor = mode + 1;
            SetDrawMode(mode, 0, 0,
                          GetTPage(0, effect->blend_mode, 0, 0),
                          0);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
        quad = context_slot->draw_buffer->packetCursor;
        context_slot->draw_buffer->packetCursor = quad + 1;
        setlen(quad, 8);
        quad->code = 0x3A;
        quad->red0 = effect->red;
        quad->green0 = effect->green;
        next_index = point_index + 1;
        quad->blue0 = effect->blue;
        quad->red1 = effect->red;
        quad->green1 = effect->green;
        quad->blue1 = effect->blue;
        quad->red2 = effect->red;
        quad->green2 = effect->green;
        quad->blue2 = effect->blue;
        quad->red3 = effect->red;
        quad->green3 = effect->green;
        row_off = effect->blue;
        quad->blue3 = row_off;
        modulo_result = next_index % 5;
        row_off = modulo_result;
        scratch->vertices[0].vx = scratch->vertices[2].vx = effect->x[row_off].w.i;
        next_delta_x = target_x - effect->x[row_off].v;
        scratch->step_x.v = next_delta_x;
        if (interpolate != 0) {
            scratch->step_x.v = (next_delta_x / duration) * step;
        }
        scratch->vertices[1].vx = scratch->vertices[3].vx = effect->x[row_off].w.i + scratch->step_x.w.i;
        scratch->vertices[0].vy = scratch->vertices[2].vy = effect->y[row_off].w.i;
        next_delta_y = target_y - effect->y[row_off].v;
        scratch->step_y.v = next_delta_y;
        if (interpolate != 0) {
            scratch->step_y.v = (next_delta_y / duration) * step;
        }
        next_end_y = effect->y[row_off].w.i;
        scratch->ot_index = RotAverage4(vertex_base, v1, v2, v3,
                                   sxy0, sxy1, sxy2, sxy3,
                                   depth, (next_end_y += scratch->step_y.w.i,
                                    scratch->vertices[3].vy = next_end_y,
                                    scratch->vertices[1].vy = next_end_y,
                                    flag));
        quad->x0 = scratch->screen[0].parts.x;
        quad->y0 = scratch->screen[0].parts.y;
        quad->x1 = scratch->screen[1].parts.x;
        quad->y1 = scratch->screen[1].parts.y;
        quad->x2 = scratch->screen[2].parts.x;
        quad->y2 = scratch->screen[2].parts.y;
        quad->x3 = scratch->screen[3].parts.x;
        quad->y3 = scratch->screen[3].parts.y;
        link = (u32 *)scratch->ot_index;
        if ((u32)link < 0x1E0) {
            GpuContext *ctx;

            second_ot_slot = (u32)link << 2;
            link_mask = 0xFF000000;
            second_ot_slot += (unsigned long)scratch->ordering_table;
            setaddr(quad, getaddr((u32 *)second_ot_slot));
            link = (u32 *)scratch->ot_index;
            link = (u32 *)((u32)link << 2);
            link = (u32 *)((u8 *)link + (unsigned long)scratch->ordering_table);
            *link = (*link & link_mask) | ((u32)quad & 0xFFFFFF);
            ctx = context_slot->draw_buffer;
            mode = ctx->packetCursor;
            ctx->packetCursor = mode + 1;
            SetDrawMode(mode, 0, 0,
                          GetTPage(0, effect->blend_mode, 0, 0),
                          0);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }
}

/* Queues a translucent full-screen overlay with countdown-dependent color and removes the effect when
   the count ends. */
void draw_screen_overlay_fade(ScreenOverlayFadeBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {

    s8 green_blue;
    TILE *overlay;

    effect->owner->child_updates++;
    overlay = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = overlay + 1;
    overlay->w = 0x140;
    overlay->h = 0xE0;
    overlay->x0 = 0;
    overlay->y0 = 0;
    overlay->r0 = 0xC0;
    green_blue = -0x40 - ((s8)sprite->frame_ticks * 0xC);
    overlay->g0 = overlay->b0 = green_blue;
    SetTile(overlay);
    overlay->code |= 2;
    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], overlay);
    sprite->frame_ticks--;
    if ((s8)((s8)sprite->frame_ticks) == 0) {
        NODE_MARK_REMOVE(effect);
    }
}

void create_screen_overlay_effect(FivePointOrbitBody *orbit) {
    ObjectNodeHeader *object;
    ScreenOverlayFadeBody *body;

    object = allocate_flagged_object_node(0x212);
    if (object != NULL) {
        object->update_callback = draw_screen_overlay_fade;
        object->sprite->frame_ticks = 0x10;
        body = NODE_BODY(object);
        body->owner = orbit->owner;
    }
}

/* Animates five orbiting points through line, quad, spin, expansion, and fade phases before removal. */
void update_five_point_orbit_effect(FivePointOrbitBody *effect, ObjectPosition *position)
{
    s32 point_index;
    s32 brightness;
    s32 fade;
    u16 angle_step;
    s16 angle_sum;
    s32 signed_angle;
    s32 angle_dividend;
    s32 state;

    effect->owner->child_updates++;
    effect->timer++;

    for (point_index = 0; point_index < 5; point_index++) {
        effect->x[point_index].v = position->x.v + (((rsin(point_index * 0x333 + effect->angle) >> 4) * effect->scale) << 8);
        effect->y[point_index].v = position->y.v + (((rcos(point_index * 0x333 + effect->angle) >> 4) * effect->scale) << 8);
    }

    state = effect->state;
    if ((u32)state >= 7U) {
        return;
    }

    switch (state) {
    case 0:
        queue_radial_line_burst(effect, position, effect->timer, effect->duration);
        if (effect->timer < effect->duration) {
            return;
        }
        position->z.v = effect->ground_height << 16;
        effect->timer = 0;
        effect->state++;
        return;

    case 1:
        build_and_enqueue_five_translucent_quads_between_interpolated_points(effect, position, effect->timer, effect->duration);
        if (effect->timer < effect->duration) {
            return;
        }
        effect->timer = 0;
        effect->duration = 4;
        effect->state++;
        return;

    case 2:
        build_and_enqueue_five_translucent_quads_between_interpolated_points(effect, position, 0, 0);
        queue_perimeter_vertical_quads(effect, position, effect->timer, effect->duration);
        if (effect->timer < effect->duration) {
            return;
        }
        effect->blend_mode = 3;
        effect->timer = 0;
        effect->duration = 0x10;
        effect->state++;
        return;

    case 3:
        effect->angle_step += 0x10;
        effect->angle += effect->angle_step;
        signed_angle = effect->angle;
        effect->quad_height += 0x10;
        effect->angle = signed_angle % 0x1000;
        build_and_enqueue_five_translucent_quads_between_interpolated_points(effect, position, 0, 0);
        queue_perimeter_vertical_quads(effect, position, 0, 0);
        if (effect->timer < effect->duration) {
            return;
        }
        effect->timer = 0;
        effect->state++;
        return;

    case 4:
        angle_step = effect->angle_step;
        angle_sum = (u16)effect->angle;
        brightness = effect->blue;
        angle_step += 0x10;
        angle_sum += angle_step;
        signed_angle = (s16)angle_sum;
        angle_dividend = signed_angle;
        brightness += 0x0C;
        effect->green = effect->blue = brightness;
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
        effect->duration = 0x20;
        effect->state++;
        return;

    case 5:
        angle_step = effect->angle_step;
        angle_sum = (u16)effect->angle;
        fade = effect->blue;
        angle_step += 0x10;
        angle_sum += angle_step;
        signed_angle = (s16)angle_sum;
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

        for (point_index = 0; point_index < 5; point_index++) {
            effect->x[point_index].v = position->x.v + (((rsin(point_index * 0x333 + effect->angle) >> 4) * effect->scale) << 9);
            effect->y[point_index].v = position->y.v + (((rcos(point_index * 0x333 + effect->angle) >> 4) * effect->scale) << 9);
        }

        queue_perimeter_vertical_quads(effect, position, 0, 0);
        effect->scale = (s16)((u16)effect->scale) >> 1;
        if (effect->timer < effect->duration) {
            return;
        }

        effect->timer = 0;
        effect->state++;
        return;

    case 6:
        NODE_MARK_REMOVE(effect);
        return;
    }
}

/* Creates a controller for five orbiting points with copied motion, initial counters, and the supplied
   setting. */
void *create_five_point_orbit_effect(ApproachingImpactSpellBody *owner, ObjectPosition *origin, s16 ground_height) {
    ObjectNodeHeader *obj;
    FivePointOrbitBody *fields;
    ObjectPosition *object_data;

    obj = allocate_flagged_object_node(0x212);
    if (obj != 0) {
        obj->update_callback = update_five_point_orbit_effect;
        fields = NODE_BODY(obj);
        fields->owner = owner;
        fields->duration = 8;
        fields->quad_height = 2;
        fields->scale = 0x48;
        fields->blend_mode = 1;
        fields->state = 0;
        fields->timer = 0;
        fields->angle = 0;
        fields->angle_step = 0;
        fields->red = 0xC0;
        fields->green = fields->blue = 0;
        fields->ground_height = ground_height;
        object_data = obj->position;
        *object_data = *origin;
        return obj;
    }
    return 0;
}

/* Moves an effect toward an actor or terrain endpoint, starts its impact visuals, and applies a
   delayed attack. */
void update_approaching_impact_effect(ApproachingImpactSpellBody *body, ObjectPosition *motion, SpriteFrameState *sprite) {
    ObjectPosition fallback;
    GteOffset offset;
    s16 floor_height;
    s32 phase;
    s32 x_distance;
    s32 z_distance;
    s32 distance_base_z;
    s32 velocity_base_z;
    s32 distance_height_offset;
    s32 velocity_height_offset;
    s32 z_velocity;
    s32 next_state;
    s32 travel_frames;
    s32 direction;
    s32 step_direction;
    s32 step_count;
    s32 x_delta;
    s32 x_scaled;
    s16 end_tile_x;
    s16 tile_x;
    s16 tile_y;
    s32 y_delta;
    SpriteFrameState *source_sprite;
    ObjectPosition *destination;
    ObjectNodeHeader *owner_links;
    ActorRecord *owner;
    ActorRecord *target;
    ObjectPosition *origin;
    ActorRecord *entity;
    SpriteFrameState *grid_source;
    s16 *y_lookup_first;
    s16 *step_table;
    s16 *table_origin;
    s32 height;
    u16 end_tile_y;

    phase = body->spell.phase;
    owner = body->spell.caster;
    body->timer++;
    switch ((u32)phase) {
    case 0:
        body->timer = 0;
        body->spell.phase++;
        body->direction = ((u16)owner->facing >> 9) & 7;
        sprite->color.word = 0x808080;
    /* fallthrough */
    case 1:
        owner_links = NODE_HEADER(owner);
        source_sprite = owner_links->sprite;
        if (resolve_record_orientation_or_fallback(source_sprite->source, source_sprite, &offset.orientation, 0) == 0
            && !(owner_links->sprite->flags & SPRITE_OFFSCREEN)) {
            break;
        }
        origin = owner_links->position;
        motion->x.w.i = origin->x.w.i;
        motion->y.w.i = origin->y.w.i;
        motion->z.w.i = origin->z.w.i;
        if (!(owner_links->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += offset.orientation.vx;
            motion->y.w.i += offset.orientation.vy;
            motion->z.w.i += offset.orientation.vz;
        } else {
            motion->z.w.i -= 0x40;
        }
        if (!(*body->spell.context & 0x80)) {
            break;
        }
        target = owner->target;
        if (target != NULL) {
            destination = NODE_HEADER(target)->position;
            x_distance = abs(destination->x.w.i - motion->x.w.i);
            offset.distance[0] = x_distance;
            offset.distance[1] = abs(destination->y.w.i - motion->y.w.i);
            entity = owner->target;
            distance_height_offset = entity_height_offsets[entity->species] << 0x10;
            z_distance = destination->z.w.i - distance_height_offset;
            distance_base_z = motion->z.w.i + 0x300000;
            z_distance -= distance_base_z;
            offset.distance[2] = abs(z_distance);
            body->travel_frames = x_distance;
            for (step_count = 1; step_count < 3; step_count++) {
                if ((s16) offset.distance[step_count] > body->travel_frames) {
                    body->travel_frames = offset.distance[step_count];
                }
            }
            body->travel_frames >>= 4;
            if (body->travel_frames == 0) {
                body->travel_frames = 1;
            }
            motion->velocity_x.v = (destination->x.v
                - motion->x.v) / body->travel_frames;
            motion->velocity_y.v = (destination->y.v
                - motion->y.v) / body->travel_frames;
            velocity_height_offset = entity_height_offsets[owner->target->species] << 0x10;
            z_velocity = destination->z.v - velocity_height_offset;
            velocity_base_z = motion->z.v + 0x300000;
            z_velocity -= velocity_base_z;
            motion->velocity_z.v = z_velocity / body->travel_frames;
            create_shrinking_arc_effect(body, motion);
            next_state = (u16) body->spell.phase + 1;
        } else {
            table_origin = dir_step_x;
            step_count = 0;
            grid_source = owner_links->sprite;
            tile_x = grid_source->tile_x;
            tile_y = grid_source->tile_y;
            end_tile_x = tile_x;
            end_tile_y = tile_y;
            do {
                if (check_layer_offset_height(tile_origin(tile_x), tile_origin(tile_y),
                    owner->ground_height, body->direction << 9)
                    != 0) {
                    goto grid_hit;
                }
                direction = (s16) body->direction;
                height = (u16) owner->ground_height;
                entity = (void *)&dir_step_x[direction];
                height -= 0x20;
                y_lookup_first = &dir_step_y[direction];
                floor_height = sample_terrain_surface_height(tile_center((s16) tile_x + *((s16 *)entity)),
                    tile_center((s16) tile_y + *y_lookup_first), height);
                if (floor_height >= 0x201) {
                    break;
                }
                if ((s16) (floor_height - owner->ground_height) < -0x3F) {
                    break;
                }
                step_direction = (s16) body->direction;
                step_count++;
                tile_x += dir_step_x[step_direction];
                tile_y += dir_step_y[step_direction];
                end_tile_y = tile_y;
                end_tile_x = tile_x;
            } while (step_count < 8);
            destination = &fallback;
            x_scaled = (u32) end_tile_x << 0x10;
            step_table = table_origin;
            x_scaled >>= 0xA;
            goto grid_coords;
        grid_hit:
            destination = &fallback;
            x_scaled = (u32) end_tile_x << 0x10;
            step_table = table_origin;
            x_scaled >>= 0xA;
        grid_coords:
            x_delta = x_scaled;
            direction = (step_table[(s16) body->direction] + 1) << 5;
            x_delta += direction;
            destination->x.w.i = x_delta;
            x_delta = (u32) x_delta << 0x10;
            y_delta = ((s16) end_tile_y << 6) + ((dir_step_y[(s16) body->direction] + 1) << 5);
            destination->y.w.i = y_delta;
            x_delta >>= 0x10;
            destination->z.w.i = motion->z.w.i;
            y_delta = (u32) y_delta << 0x10;
            x_delta -= motion->x.w.i;
            x_delta = __builtin_abs(x_delta);
            offset.distance[0] = x_delta;
            y_delta >>= 0x10;
            y_delta -= motion->y.w.i;
            y_delta = __builtin_abs(y_delta);
            offset.distance[1] = y_delta;
            body->travel_frames = x_delta;
            if ((s16) offset.distance[1] > (s16) x_delta) {
                body->travel_frames = offset.distance[1];
            }
            body->travel_frames >>= 4;
            if (body->travel_frames == 0) {
                body->travel_frames = 1;
            }
            motion->velocity_x.v = (fallback.x.v
                - motion->x.v) / body->travel_frames;
            motion->velocity_y.v = (destination->y.v - motion->y.v) / body->travel_frames;
            motion->velocity_z.v = 0;
            create_shrinking_arc_effect(body, motion);
            next_state = 6;
        }
        goto set_state;
    case 2:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if ((s16) body->timer < body->travel_frames) {
            break;
        }
        create_five_point_orbit_effect(body, motion, owner->target->ground_height);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        body->timer = 0;
        body->spell.phase++;
        break;
    case 3:
        if ((s16) body->timer >= 8) {
            body->timer = 0;
            body->spell.phase++;
            break;
        }
        body->child_updates = 0;
        return;
    case 4:
        if ((s16) body->timer < 0x44) {
            break;
        }
        apply_attack_power_and_element_effects(owner->target, 0x18, body->spell.variant, 1,
            (s16)(body->direction << 9), owner, 1);
        body->timer = 0;
        body->spell.phase++;
        break;
    case 5:
        if (body->child_updates == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(body);
        }
        break;
    case 6:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        if ((s16) body->timer < body->travel_frames) {
            break;
        }
        next_state = 5;
    set_state:
        body->spell.phase = next_state;
        body->timer = 0;
    }
    body->child_updates = 0;
}
