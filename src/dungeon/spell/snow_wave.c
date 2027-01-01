#include "common.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgte.h"
#include "shared/actor_status_flags.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/direction.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "shared/entity_objects.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/tile_object.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "engine/scene.h"
#include "dungeon/effect.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "dungeon/spell/deaforth.h"
#include "dungeon/system.h"
#include "slus.h"

/* The spell Snow Wave: it looks up to eight tiles ahead for a target, draws a line of water there, and tints and
 * hits the target. The other routines are the line, the turning strips, the sprites and the bursts around it. */

#define BAND_CHANNEL_MASK 0xFF

#define BAND_BODY_QUADS 23

#define SHADED_STRIP_POINTS 30

/* Snow Wave uses one tile range for its target scan and its fallback line. */
#define SNOW_WAVE_RANGE_TILES 8 /* Look ahead this far for an actor or stop at the last clear tile */

enum {
    LINE_SPIN_PLAYER = 0,
    LINE_ADVANCE_ORIGIN = 1,
    LINE_HOLD_AT_END = 2,
    LINE_WAIT_REMOVAL = 3,
    LINE_REMOVE = 4
};

/* spell.phase of the spell that draws a line to its target. */
enum LineSpellPhase {
    LINE_SPELL_BEGIN = 0, /* create the sprite at the caster */
    LINE_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    LINE_SPELL_AIM = 2, /* wait ten ticks, then create the line */
    LINE_SPELL_WAIT_LINE = 3, /* wait 16 ticks */
    LINE_SPELL_HIT = 4, /* tint the target for 25 ticks, then do the damage; at once with the player off screen */
    LINE_SPELL_FINISH = 5, /* wait until the line has ended, then remove */
};

/* The entry pointer, the first word of the bank. */
void (*const snow_wave_entry)(PlacedEffectSpellBody *, ObjectPosition *, SpriteFrameState *) = update_snow_wave_spell;

/* Follow the source, then brighten and move to the target over ten frames. */
static void follow_source_then_seek_target(FollowSeekSpriteBody *effect, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    SVECTOR delta;
    SpriteFrameState *source;
    ObjectPosition *source_pos;
    ObjectPosition *target_pos;
    ActorRecord *player;
    ObjectNodeHeader *node;
    s32 z_offset;
    u16 source_z;
    u8 brightness;

    switch (effect->phase) {
    case SNOW_SEEK_REGISTER:
        node = NODE_HEADER(effect);
        register_node(node, project_sprite_chain);
        effect->phase++;
        /* Fall through to follow the source on the initialization frame. */

    case SNOW_SEEK_FOLLOW_SOURCE:
        source = effect->source_node->sprite;
        if ((source->flags & SPRITE_OFFSCREEN) ||
            get_sprite_attachment_offset(source->source, source, &delta, 0)) {
            source_pos = effect->source_node->position;
            position->x.w.i = source_pos->x.w.i;
            position->y.w.i = source_pos->y.w.i;
            source_z = source_pos->z.w.i;
            position->z.w.i = source_z;

            if (!(source->flags & SPRITE_OFFSCREEN)) {
                position->x.w.i += delta.vx;
                position->y.w.i += delta.vy;
                position->z.w.i += delta.vz;
            } else {
                position->z.w.i = source_z - 32;
            }
        }

        if (*effect->spell_context & ACTION_SPELL_RELEASED) {
            effect->frames_left = 10;
            effect->phase++;
        }
        break;

    case SNOW_SEEK_FLY_TO_PLAYER:
        brightness = sprite->color.c.b + 8;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;

        target_pos = effect->target_node->position;
        position->velocity_x.v = target_pos->x.v;
        position->velocity_y.v = target_pos->y.v;

        player = primary_actor_record;
        position->velocity_z.v =
            (player->creature.ground_height - 0x50) << 16;

        if (get_sprite_attachment_offset(
                actor_direction_sprites[VIEW_DIRECTION(player->creature.facing)],
                &reference_tile_object,
                &delta,
                0) != NULL) {
            position->velocity_x.v += delta.vx << 16;
            position->velocity_y.v += delta.vy << 16;
            position->velocity_z.v += delta.vz << 16;
        }

        position->x.v +=
            (position->velocity_x.v - position->x.v) /
            effect->frames_left;

        position->y.v +=
            (position->velocity_y.v - position->y.v) /
            effect->frames_left;

        z_offset = rsin(effect->frames_left * 0xAA) << 7;
        position->z.v += (position->velocity_z.v - position->z.v) / effect->frames_left - z_offset;

        effect->frames_left--;
        if (effect->frames_left <= 0) {
            position->x.v = position->velocity_x.v;
            position->y.v = position->velocity_y.v;
            position->z.v = position->velocity_z.v;
            NODE_MARK_REMOVE(effect);
            return;
        }

        break;
    default:
        break;
    }
    effect->updates++;
    sprite->angle_z += 0x300;
}

/* Creates an additive sprite with a random rotation for a spell, keeping the source object and the spell's context. */
static void create_random_angle_sprite_effect(ObjectNodeHeader *source_node, u16 *spell_context) {
    s32 random_value;
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    FollowSeekSpriteBody *effect;

    object = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = follow_source_then_seek_target;
        effect = NODE_BODY(object);
        effect->phase = SNOW_SEEK_REGISTER;
        effect->frames_left = 0;
        effect->updates = 0;
        effect->source_node = source_node;
        effect->target_node = &scene_object_list_anchor;
        effect->spell_context = spell_context;
        sprite = object->sprite;
        sprite->source = random_angle_sprite_sources[0];
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        random_value = rand();
        sprite->angle_z = random_value % 0x1000;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_SEMI_TRANS | SPRITE_SET_SEMI_TRANS | SPRITE_OWN_CLUT;
    }
}

/*
 * Allocates a shaded textured triangle packet with CLUT 0x7DCF, translates scratch vertices by
 * effect_position_source, and projects them. Links the packet into the ordering table only for
 * depths below 0x1E0.
 */
static s32 queue_offset_gouraud_triangle(s32 vertex_color0, s32 vertex_color1, s32 vertex_color2) {
    GpuContext *draw_buffer;
    POLY_GT3 *packet;
    RadialBandQuadScratch *scratch = RADIAL_BAND_SCRATCH;
    FixedVector3 *vertex_offset;
    s32 *screen_xy1;
    s32 *screen_xy2;
    void *depth_cue;
    void *transform_flags;

    draw_buffer = g_game_work.draw_buffer;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = draw_buffer->packetCursor;
    draw_buffer->packetCursor = packet + 1;

    setlen(packet, GPU_POLY_GT3_LENGTH);
    packet->code = GPU_POLY_GT3 | GPU_CODE_SEMI_TRANS;
    packet->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, MESH_BAND_PAGE_X, MESH_BAND_PAGE_Y);
    screen_xy1 = &scratch->screen[1].word;
    screen_xy2 = &scratch->screen[2].word;
    depth_cue = &scratch->depth_cue;
    transform_flags = scratch;
    packet->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
    packet->u0 = BAND_U_LEFT;
    packet->v0 = BAND_V_BOTTOM;
    packet->u1 = BAND_U_RIGHT;
    packet->v1 = BAND_V_TOP;
    packet->u2 = BAND_U_RIGHT;
    packet->v2 = BAND_V_BOTTOM;
    packet->r0 = vertex_color0 >> 16;
    packet->g0 = vertex_color0 >> 8;
    packet->b0 = vertex_color0;
    packet->r1 = vertex_color1 >> 16;
    packet->g1 = vertex_color1 >> 8;
    packet->b1 = vertex_color1;
    packet->r2 = vertex_color2 >> 16;
    packet->g2 = vertex_color2 >> 8;
    packet->b2 = vertex_color2;

    vertex_offset = effect_position_source;
    scratch->vertices[0].vx = (scratch->positions[0].vx + vertex_offset->x.v) >> 16;
    transform_flags = &scratch->gte_flag;
    scratch->vertices[1].vx = (scratch->positions[1].vx + vertex_offset->x.v) >> 16;
    scratch->vertices[2].vx = (scratch->positions[2].vx + vertex_offset->x.v) >> 16;
    scratch->vertices[0].vy = (scratch->positions[0].vy + vertex_offset->y.v) >> 16;
    scratch->vertices[1].vy = (scratch->positions[1].vy + vertex_offset->y.v) >> 16;
    scratch->vertices[2].vy = (scratch->positions[2].vy + vertex_offset->y.v) >> 16;
    scratch->vertices[0].vz = (scratch->positions[0].vz + vertex_offset->z.v) >> 16;
    scratch->vertices[1].vz = (scratch->positions[1].vz + vertex_offset->z.v) >> 16;
    scratch->vertices[2].vz = (scratch->positions[2].vz + vertex_offset->z.v) >> 16;

    scratch->ot_index = RotAverage3(
        &scratch->vertices[0], &scratch->vertices[1],
        &scratch->vertices[2], &scratch->screen[0].word,
        screen_xy1, screen_xy2, depth_cue, transform_flags);

    packet->x0 = scratch->screen[0].parts.x;
    packet->y0 = scratch->screen[0].parts.y;
    packet->x1 = scratch->screen[1].parts.x;
    packet->y1 = scratch->screen[1].parts.y;
    packet->x2 = scratch->screen[2].parts.x;
    packet->y2 = scratch->screen[2].parts.y;

    if (scratch->ot_index < GPU_ORDER_DEPTH_LIMIT) {
        addPrim(&scratch->ordering_table[scratch->ot_index], packet);
    }

    return 0;
}

/*
 * Allocates a shaded textured triangle using CLUT 0x7DCF and texture page (0x300, 0x100),
 * translates and projects its vertices, and links it into the ordering table only for depths below
 * 0x1E0.
 */
static s32 queue_gouraud_triangle(s32 vertex_color0, s32 vertex_color1, s32 vertex_color2) {
    GpuContext *draw_buffer;
    POLY_GT3 *packet;
    RadialBandQuadScratch *scratch = RADIAL_BAND_SCRATCH;
    FixedVector3 *vertex_offset;
    s32 texture_u;
    s32 texture_page;
    s32 *screen_xy1;
    s32 *screen_xy2;
    void *depth_cue_out;

    draw_buffer = g_game_work.draw_buffer;
    scratch->ordering_table = &draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    packet = draw_buffer->packetCursor;
    draw_buffer->packetCursor = packet + 1;

    setlen(packet, GPU_POLY_GT3_LENGTH);
    packet->code = GPU_POLY_GT3 | GPU_CODE_SEMI_TRANS;
    texture_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, MESH_BAND_PAGE_X, MESH_BAND_PAGE_Y);
    screen_xy1 = &scratch->screen[1].word;
    screen_xy2 = &scratch->screen[2].word;
    depth_cue_out = &scratch->depth_cue;
    packet->tpage = texture_page;
    packet->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
    texture_u = BAND_U_LEFT;
    packet->u0 = texture_u;
    packet->v0 = BAND_V_BOTTOM;
    packet->u1 = BAND_U_RIGHT;
    packet->v1 = BAND_V_TOP;
    packet->v2 = BAND_V_TOP;
    packet->r0 = vertex_color0 >> 16;
    packet->g0 = vertex_color0 >> 8;
    packet->r1 = vertex_color1 >> 16;
    packet->g1 = vertex_color1 >> 8;
    packet->r2 = vertex_color2 >> 16;
    packet->g2 = vertex_color2 >> 8;
    packet->u0 = texture_u;
    packet->u2 = texture_u;
    packet->b0 = vertex_color0;
    packet->b1 = vertex_color1;
    packet->b2 = vertex_color2;

    vertex_offset = effect_position_source;
    scratch->vertices[0].vx = (scratch->positions[0].vx + vertex_offset->x.v) >> 16;
    scratch->vertices[1].vx = (scratch->positions[1].vx + vertex_offset->x.v) >> 16;
    scratch->vertices[2].vx = (scratch->positions[2].vx + vertex_offset->x.v) >> 16;
    scratch->vertices[0].vy = (scratch->positions[0].vy + vertex_offset->y.v) >> 16;
    scratch->vertices[1].vy = (scratch->positions[1].vy + vertex_offset->y.v) >> 16;
    scratch->vertices[2].vy = (scratch->positions[2].vy + vertex_offset->y.v) >> 16;
    scratch->vertices[0].vz = (scratch->positions[0].vz + vertex_offset->z.v) >> 16;
    scratch->vertices[1].vz = (scratch->positions[1].vz + vertex_offset->z.v) >> 16;
    scratch->vertices[2].vz = (scratch->positions[2].vz + vertex_offset->z.v) >> 16;

    scratch->ot_index = RotAverage3(
        &scratch->vertices[0], &scratch->vertices[1],
        &scratch->vertices[2], &scratch->screen[0].word,
        screen_xy1, screen_xy2, depth_cue_out, &scratch->gte_flag);

    packet->x0 = scratch->screen[0].parts.x;
    packet->y0 = scratch->screen[0].parts.y;
    packet->x1 = scratch->screen[1].parts.x;
    packet->y1 = scratch->screen[1].parts.y;
    packet->x2 = scratch->screen[2].parts.x;
    packet->y2 = scratch->screen[2].parts.y;

    if (scratch->ot_index < GPU_ORDER_DEPTH_LIMIT) {
        addPrim(&scratch->ordering_table[scratch->ot_index], packet);
    }

    return 0;
}

/*
 * Builds a four-color textured quad with CLUT 0x7DCF and texture page (0x300, 0x100), translating
 * the scratch vertices by effect_position_source before projection. Links it into the ordering
 * table only for depths below 0x1E0 and returns zero.
 */
static s32 queue_gouraud_textured_quad(s32 color0, s32 color1, s32 color2, s32 color3) {
    POLY_GT4 *quad;
    GpuContext *context;
    s16 texture_page;
    RadialBandQuadScratch *band;
    FixedVector3 *offsets;
    s32 *screen0;
    s32 *screen1;
    s32 *screen2;
    s32 *screen3;
    void *depth_cue;
    void *transform_flags;
    void *vertex0;
    void *vertex1;
    void *vertex2;
    void *vertex3;

    context = g_game_work.draw_buffer;
    band = RADIAL_BAND_SCRATCH;
    band->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE];
    quad = context->packetCursor;
    context->packetCursor = quad + 1;
    setlen(quad, GPU_POLY_GT4_LENGTH);
    quad->code = GPU_POLY_GT4 | GPU_CODE_SEMI_TRANS;
    texture_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, MESH_BAND_PAGE_X, MESH_BAND_PAGE_Y);
    screen0 = &band->screen[0].word;
    screen1 = &band->screen[1].word;
    screen2 = &band->screen[2].word;
    screen3 = &band->screen[3].word;
    quad->tpage = texture_page;
    quad->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
    quad->u0 = BAND_U_LEFT;
    quad->v0 = BAND_V_TOP;
    quad->u1 = BAND_U_RIGHT;
    quad->v1 = BAND_V_TOP;
    quad->u2 = BAND_U_LEFT;
    quad->v2 = BAND_V_BOTTOM;
    quad->u3 = BAND_U_RIGHT;
    quad->v3 = BAND_V_BOTTOM;
    quad->r0 = (color0 >> 16);
    quad->g0 = (color0 >> 8);
    quad->r1 = (color1 >> 16);
    quad->g1 = (color1 >> 8);
    quad->r2 = (color2 >> 16);
    quad->g2 = (color2 >> 8);
    quad->r3 = (color3 >> 16);
    quad->g3 = (color3 >> 8);
    quad->b0 = color0;
    quad->b1 = color1;
    quad->b2 = color2;
    quad->b3 = color3;
    offsets = effect_position_source;
    band->vertices[0].vx = (band->positions[0].vx + offsets->x.v) >> 16;
    band->vertices[1].vx = (band->positions[1].vx + offsets->x.v) >> 16;
    depth_cue = &band->depth_cue;
    band->vertices[2].vx = (band->positions[2].vx + offsets->x.v) >> 16;
    band->vertices[3].vx = (band->positions[3].vx + offsets->x.v) >> 16;
    transform_flags = &band->gte_flag;
    band->vertices[0].vy = (band->positions[0].vy + offsets->y.v) >> 16;
    band->vertices[1].vy = (band->positions[1].vy + offsets->y.v) >> 16;
    vertex0 = &band->vertices[0];
    band->vertices[2].vy = (band->positions[2].vy + offsets->y.v) >> 16;
    band->vertices[3].vy = (band->positions[3].vy + offsets->y.v) >> 16;
    vertex1 = &band->vertices[1];
    band->vertices[0].vz = (band->positions[0].vz + offsets->z.v) >> 16;
    band->vertices[1].vz = (band->positions[1].vz + offsets->z.v) >> 16;
    vertex2 = &band->vertices[2];
    band->vertices[2].vz = (band->positions[2].vz + offsets->z.v) >> 16;
    band->vertices[3].vz = (band->positions[3].vz + offsets->z.v) >> 16;
    vertex3 = &band->vertices[3];
    band->ot_index = RotAverage4(vertex0, vertex1, vertex2, vertex3, screen0, screen1, screen2, screen3,
                                 depth_cue, transform_flags);
    quad->x0 = band->screen[0].parts.x;
    quad->y0 = band->screen[0].parts.y;
    quad->x1 = band->screen[1].parts.x;
    quad->y1 = band->screen[1].parts.y;
    quad->x2 = band->screen[2].parts.x;
    quad->y2 = band->screen[2].parts.y;
    quad->x3 = band->screen[3].parts.x;
    quad->y3 = band->screen[3].parts.y;
    if (band->ot_index < GPU_ORDER_DEPTH_LIMIT) {
        addPrim(band->ordering_table + band->ot_index, quad);
    }
    return 0;
}

/* Builds scaled vertices and submits a shaded strip using scratchpad storage. */
static s32 draw_shaded_rotating_vertex_strip(ShadedVertexStripRecord *strip) {
    RadialBandQuadScratch *scratch = RADIAL_BAND_SCRATCH;
    Fixed1616 shade;
    s32 segment;
    s32 lower_shade;
    s32 upper_shade;
    u32 upper_color;
    u32 angle_or_color;
    u32 prev_upper_color;
    u32 prev_lower_color;

    shade.v = 0;
    switch (strip->phase) {
    case VERTEX_STRIP_SPIN_UP:
        shade.w.i = strip->phase_ticks * 20;
        break;
    case VERTEX_STRIP_LONG_HOLD:
        shade.w.i = 160;
        break;
    case VERTEX_STRIP_SHORT_HOLD:
        shade.w.i = 160;
        break;
    case VERTEX_STRIP_FADE_OUT:
        shade.w.i = 160 - strip->phase_ticks * 20;
        break;
    default:
        shade.w.i = 0;
        break;
    }
    shade.v /= 29;

    scratch->positions[0].vx =
        ((rsin(strip->angle[BAND_FIRST_ROW_LAST] + strip->angle_step) >> 4) * strip->radius[BAND_FIRST_ROW_LAST]) << 8;
    scratch->positions[1].vx =
        ((rsin(strip->angle[BAND_ROW_POINTS] + strip->angle_step) >> 4) * strip->radius[BAND_ROW_POINTS]) << 8;
    scratch->positions[2].vx = ((rsin(strip->angle[0] + strip->angle_step) >> 4) * strip->radius[0]) << 8;
    scratch->positions[0].vy =
        ((rcos(strip->angle[BAND_FIRST_ROW_LAST] + strip->angle_step) >> 4) * strip->radius[BAND_FIRST_ROW_LAST]) << 8;
    scratch->positions[1].vy =
        ((rcos(strip->angle[BAND_ROW_POINTS] + strip->angle_step) >> 4) * strip->radius[BAND_ROW_POINTS]) << 8;
    angle_or_color = strip->angle[0] + strip->angle_step;
    scratch->positions[2].vy = ((rcos(angle_or_color) >> 4) * strip->radius[0]) << 8;
    angle_or_color = (((shade.v * 23) >> 16) & BAND_CHANNEL_MASK) * 0x10101;
    prev_upper_color = (((shade.v * 29) >> 16) & BAND_CHANNEL_MASK) * 0x10101;
    scratch->positions[0].vz = strip->height[BAND_FIRST_ROW_LAST] << 16;
    scratch->positions[1].vz = strip->height[BAND_ROW_POINTS] << 16;
    scratch->positions[2].vz = strip->height[0] << 16;
    queue_gouraud_triangle((((shade.v * 24) >> 16) & BAND_CHANNEL_MASK) * 0x10101, angle_or_color, prev_upper_color);
    upper_color = prev_upper_color;
    scratch->positions[3].vx = scratch->positions[2].vx;
    scratch->positions[3].vy = scratch->positions[2].vy;
    scratch->positions[3].vz = scratch->positions[2].vz;
    for (segment = 0; segment < BAND_BODY_QUADS; segment++) {
        s32 scaled_coord;
        s32 saved_upper_color;
        s32 last_trig_value;
        s32 last_scaled_coord;
        s32 prev_z;

        scratch->positions[0].vx = scratch->positions[1].vx;
        scaled_coord = (rsin(strip->angle[segment + BAND_NEXT_ROW_SECOND] + strip->angle_step) >> 4) *
                       strip->radius[segment + BAND_NEXT_ROW_SECOND];
        scratch->positions[2].vx = scratch->positions[3].vx;
        scratch->positions[1].vx = scaled_coord << 8;
        scaled_coord = (rsin(strip->angle[segment + 1] + strip->angle_step) >> 4) * strip->radius[segment + 1];
        scratch->positions[0].vy = scratch->positions[1].vy;
        scratch->positions[3].vx = scaled_coord << 8;
        scaled_coord = (rcos(strip->angle[segment + BAND_NEXT_ROW_SECOND] + strip->angle_step) >> 4) *
                       strip->radius[segment + BAND_NEXT_ROW_SECOND];
        scratch->positions[2].vy = scratch->positions[3].vy;
        scratch->positions[1].vy = scaled_coord << 8;
        last_trig_value = rcos(strip->angle[segment + 1] + strip->angle_step);

        lower_shade = (22 - segment) * shade.v;
        upper_shade = (28 - segment) * shade.v;
        prev_upper_color = upper_color;
        prev_lower_color = angle_or_color;
        saved_upper_color = prev_upper_color;
        last_scaled_coord = (last_trig_value >> 4) * strip->radius[segment + 1];
        scratch->positions[0].vz = scratch->positions[1].vz;
        angle_or_color = (((lower_shade >> 16) & BAND_CHANNEL_MASK) * 0x10101);
        upper_color = (((upper_shade >> 16) & BAND_CHANNEL_MASK) * 0x10101);
        prev_z = scratch->positions[3].vz;
        scratch->positions[3].vy = last_scaled_coord << 8;
        scratch->positions[1].vz = strip->height[segment + BAND_NEXT_ROW_SECOND] << 16;
        scratch->positions[2].vz = prev_z;
        scratch->positions[3].vz = strip->height[segment + 1] << 16;
        queue_gouraud_textured_quad(prev_lower_color, angle_or_color, saved_upper_color, upper_color);
    }

    scratch->positions[0].vx = scratch->positions[1].vx;
    scratch->positions[1].vx = scratch->positions[3].vx;
    scratch->positions[0].vy = scratch->positions[1].vy;
    scratch->positions[1].vy = scratch->positions[3].vy;
    scratch->positions[0].vz = scratch->positions[1].vz;
    scratch->positions[1].vz = scratch->positions[3].vz;
    queue_gouraud_triangle(angle_or_color, upper_color, prev_upper_color);
    return 0;
}

/* Rotate and spread the spell strip's 30 vertices, changing the height of all but the first six. Mark the strip for
 * removal after phases of 8, 12, 4 and 8 ticks. */
static void update_rotating_spell_vertex_strip(ShadedVertexStripRecord *strip) {
    s32 entry_index;
    u16 angle;
    u16 increment;
    u16 radius;
    s32 height;
    s32 next_height;

    strip->spell->child_updates++;
    strip->phase_ticks++;
    switch (strip->phase) {
    case VERTEX_STRIP_SPIN_UP:
        strip->angle_step -= 0xC0;
        if (strip->phase_ticks < 8) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case VERTEX_STRIP_LONG_HOLD:
        if (strip->phase_ticks < 12) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case VERTEX_STRIP_SHORT_HOLD:
        if (strip->phase_ticks < 4) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case VERTEX_STRIP_FADE_OUT:
        if (strip->phase_ticks < 8) {
            break;
        }
        strip->phase_ticks = 0;
        strip->phase++;
        break;
    case VERTEX_STRIP_REMOVE:
        NODE_MARK_REMOVE(strip);
        return;
    }

    entry_index = 0;

    do {
        angle = strip->angle[entry_index];
        increment = strip->angle_step;
        radius = strip->radius[entry_index];
        radius++;
        strip->angle[entry_index] = angle + increment;
        radius += entry_index / BAND_ROW_POINTS;
        strip->radius[entry_index] = radius;
        if (entry_index >= BAND_ROW_POINTS) {
            height = strip->height[entry_index];
            if (entry_index < 24) {
                next_height = height + 5;
                next_height -= entry_index;
            } else {
                next_height = height - 19;
            }
            strip->height[entry_index] = next_height;
        }
        entry_index++;
    } while (entry_index < SHADED_STRIP_POINTS);
}

/* Creates an object with 30 randomized entries spread across six angular directions. */
static void create_radial_spell_vertex_strip(ObjectNodeHeader *line) {
    s32 entry_index;
    ObjectNodeHeader *object;
    ShadedVertexStripRecord *strip;
    InterpolatedLineBody *motion;

    object = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    entry_index = 0;
    if (object != NULL) {
        object->update_callback = update_rotating_spell_vertex_strip;
        strip = NODE_BODY(object);
        motion = NODE_BODY(line);
        strip->spell = motion->spell;
        strip->phase = VERTEX_STRIP_SPIN_UP;
        strip->phase_ticks = 0;
        strip->angle_step = 0;
        do {
            strip->radius[entry_index] = 0;
            strip->angle[entry_index] = ((entry_index % BAND_ROW_POINTS) * 0x2AA) + (rand() % 33) - 0x10;
            strip->height[entry_index] = (rand() % 9) - 4;
            entry_index++;
        } while (entry_index < 0x1E);
        register_node(object, draw_shaded_rotating_vertex_strip);
    }
}

/* Counts itself in its spell's line activity, animates the sprite and removes it when the animation loops or ends. */
static void update_owner_linked_sprite_effect(OwnerLinkedSpriteEffectBody *body, ObjectPosition *unused_position,
                                              SpriteFrameState *sprite) {
    PlacedEffectSpellBody *spell;

    spell = body->owner;
    spell->child_updates += 1;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates an enlarged additive sprite above the given point by half the height of the owner's object. */
static void create_owner_offset_sprite_effect(PlacedEffectSpellBody *owner, ObjectPosition *position) {
    ObjectPosition *effect_pos;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    OwnerLinkedSpriteEffectBody *body;

    effect = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (effect != NULL) {
        s32 color;
        SpriteSourceEntry *sprite_data = shared_effect_sprite_entries;

        effect->update_callback = update_owner_linked_sprite_effect;
        color = COLOR_NEUTRAL_LEVEL;

        sprite = effect->sprite;

        body = NODE_BODY(effect);
        body->owner = owner;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = color;
        select_record_entry_and_value(sprite, sprite_data, 0);
        sprite->scale_x = sprite->scale_y = ONE * 3 / 2;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        effect_pos = effect->position;
        effect_pos->x.v = position->x.v;
        effect_pos->y.v = position->y.v;
        effect_pos->z.v = position->z.v -
                          (entity_height_offsets[owner->target->creature.species] >> 1 << 16);
        register_node(effect, project_sprite_chain);
    }
}

/* Expand and fade a spiraling effect while updating its position. */
static void update_expanding_fade_effect(ExpandingFadeEffectBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    u8 brightness;

    effect->age++;
    if (effect->age >= 10) {
        brightness = sprite->color.c.b - 0x10;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    }
    effect->angle += 0x100;
    effect->radius++;
    effect->height_offset = (u16)(effect->height_offset - 8) - (rand() % 9);
    if (sprite->scale_x < ONE / 4) {
        sprite->scale_x = sprite->scale_y = (sprite->scale_y + 0x40);
    }
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(effect);
        return;
    }
    position->x.v = effect_position_source->x.v + (((rsin(effect->angle) >> 4) * effect->radius) << 8);
    position->y.v = effect_position_source->y.v +
                    (((rcos(effect->angle) >> 4) * effect->radius) << 8);
    position->z.w.i = (effect_position_source->z.w.i +
                       effect->height_offset);
}

/*
 * Creates a small additive sprite at a random angle around effect_position_source, at or just above it, animated by
 * update_expanding_fade_effect.
 */
static void create_expand_fade_sprite_effect(void) {
    s32 axis_offset;
    s32 angle_random;
    s32 height_random;
    s32 axis_factor;
    s16 height_or_shade;
    s32 angle_quotient;
    s32 height_quotient;
    ExpandingFadeEffectBody *motion;
    ObjectNodeHeader *obj;
    obj = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (obj != NULL) {
        SpriteFrameState *render_data;
        SpriteSourceEntry *render_config;
        ObjectPosition *position;
        FixedVector3 *origin;

        motion = NODE_BODY(obj);
        obj->update_callback = &update_expanding_fade_effect;
        motion->age = 0;
        motion->radius = 32;
        angle_random = rand();
        angle_quotient = angle_random;
        angle_quotient = angle_random / 4096;
        motion->angle = angle_random % 4096;
        height_random = rand();
        height_quotient = height_random;
        height_quotient /= 32;
        height_or_shade = (height_quotient << 5) - height_random;
        render_config = expand_fade_sprite_source;
        motion->height_offset = height_or_shade;
        render_data = obj->sprite;
        render_data->color.c.b = (height_or_shade = COLOR_NEUTRAL_LEVEL);
        render_data->color.c.r = render_data->color.c.g = height_or_shade;
        select_record_entry_and_value(render_data, render_config, 0);
        render_data->scale_x = render_data->scale_y = ONE / 8;
        render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_data->tpage_abr |= BLEND_ADD;
        position = obj->position;
        axis_offset = (rsin(motion->angle) >> 4) * motion->radius;
        position->x.v = effect_position_source->x.v + (axis_offset << 8);
        axis_factor = rcos(motion->angle);
        axis_offset = (axis_factor >> 4) * motion->radius;
        origin = effect_position_source;
        position->y.v = origin->y.v + (axis_offset << 8);
        position->z.w.i = origin->z.w.i + motion->height_offset;
        register_node(obj, project_sprite_chain);
    }
}

/* Runs a spell line: turns the player for 8 updates, moves the line's origin for 12, then removes it shortly after. */
static void update_timed_movement_sequence(InterpolatedLineBody *line) {
    s32 state;

    line->spell->child_updates++;
    state = line->phase;
    line->elapsed_ticks++;
    switch (state) {
    case LINE_SPIN_PLAYER:
        create_expand_fade_sprite_effect();
        create_expand_fade_sprite_effect();
        primary_actor_record->creature.facing -= ANGLE_STEP;
        if (line->elapsed_ticks < 8) {
            break;
        }
        line->elapsed_ticks = 0;
        line->phase++;
        break;

    case LINE_ADVANCE_ORIGIN:
        create_expand_fade_sprite_effect();
        create_expand_fade_sprite_effect();
        line->origin.x.v += line->step_x;
        line->origin.y.v += line->step_y;
        line->origin.z.v += line->step_z;
        if (line->elapsed_ticks < 12) {
            break;
        }
        line->elapsed_ticks = 0;
        line->phase++;
        break;

    case LINE_HOLD_AT_END:
        create_expand_fade_sprite_effect();
        create_expand_fade_sprite_effect();
        if (line->elapsed_ticks < 4) {
            break;
        }
        line->elapsed_ticks = 0;
        line->phase++;
        break;

    case LINE_WAIT_REMOVAL:
        if (line->elapsed_ticks < 8) {
            break;
        }
        line->elapsed_ticks = 0;
        line->phase++;
        break;

    case LINE_REMOVE:
        NODE_MARK_REMOVE(line);
        break;
    }
}

/* Creates an object with height-adjusted endpoints and movement increments for 12 steps. */
static void create_interpolated_line_effect(PlacedEffectSpellBody *spell, ObjectPosition *start_pos,
                                            ObjectPosition *end_pos) {
    ObjectNodeHeader *obj;
    InterpolatedLineBody *motion;
    s32 end_z;
    s32 start_z;
    s32 step_z;
    s32 step_y;
    s32 z_value;
    s16 height;

    obj = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != NULL) {
        motion = NODE_BODY(obj);
        motion->spell = spell;
        obj->update_callback = update_timed_movement_sequence;
        motion->phase = 0;
        motion->elapsed_ticks = 0;
        motion->x1 = start_pos->x.v;
        motion->origin.x.v = motion->x1;
        motion->y1 = start_pos->y.v;
        motion->origin.y.v = motion->y1;
        height = get_surface_height_at_record(start_pos);
        if (height >= 513) {
            z_value = start_pos->z.v;
        } else {
            z_value = height << 16;
        }
        motion->z1 = z_value;
        motion->origin.z.v = z_value;
        motion->x0 = end_pos->x.v;
        motion->y0 = end_pos->y.v;
        height = get_surface_height_at_record(end_pos);
        if (height >= 513) {
            motion->z0 = start_pos->z.v;
        } else {
            motion->z0 = height << 16;
        }
        motion->step_x = (end_pos->x.v - start_pos->x.v) / 12;
        end_z = motion->z0;
        start_z = motion->z1;
        effect_position_source = &motion->origin;
        step_z = (end_z - start_z) / 12;
        step_y = (end_pos->y.v - start_pos->y.v) / 12;
        motion->step_z = step_z;
        motion->step_y = step_y;
        create_radial_spell_vertex_strip(obj);
    }
}

static __inline__ void finish_snow_wave(PlacedEffectSpellBody *spell) {
    g_dungeon_status.active_actor = NULL;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    NODE_MARK_REMOVE(spell);
}

/* Scan up to eight tiles ahead of the player for an eligible target, checking height and obstacles. Draw the water
 * line, then tint and hit the target if one was found. */
void update_snow_wave_spell(PlacedEffectSpellBody *spell, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    ObjectPosition *target_pos;
    s32 step_count;
    SpriteFrameState *reference_sprite;
    SpriteFrameState *target_sprite;
    ObjectPosition fallback_pos;
    ActorRecord *scanned_actor;
    ActorRecord *start_player;
    ActorRecord *hit_actor;

    spell->counter++;
    switch (spell->spell.phase) {
    case LINE_SPELL_BEGIN: {
        ActorRecord *player_record;

        player_record = primary_actor_record;
        spell->counter = 0;
        spell->spell.phase++;
        ((PlayerRecord *)player_record)->trail_sprite_source = NULL;
        create_random_angle_sprite_effect(NODE_HEADER(spell->spell.caster), spell->spell.context);
    }
    /* fallthrough */
    case LINE_SPELL_WAIT_RELEASE: {
        ActorRecord *player_state;
        ActorRecord *facing_player;

        if ((*spell->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }
        player_state = primary_actor_record;
        spell->timer = 10;
        player_state->action_timer = 8;
        player_state->action_data.halves.high--;
        player_state->tail.player.attack_spell_id = spell->spell.spell_id;
        facing_player = primary_actor_record;
        spell->angle = facing_player->creature.facing;
        spell->spell.phase++;
        if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            break;
        }
        play_sound_if_enabled(AUDIO_RESUME_CD);
        break;
    }

    case LINE_SPELL_AIM:
        spell->timer--;
        if (spell->timer > 0) {
            break;
        }

        start_player = primary_actor_record;
        position->x.v = view_reference_entity.x.v;
        position->y.v = view_reference_entity.y.v;
        position->z.v = start_player->creature.ground_height << 16;
        reference_sprite = &reference_tile_object;
        scanned_actor = scan_actor_along_heading(start_player, reference_sprite->tile_x, reference_sprite->tile_y,
                                                 start_player->creature.facing, SNOW_WAVE_RANGE_TILES);
        spell->target = scanned_actor;
        if (scanned_actor != NULL) {
            target_pos = NODE_HEADER(scanned_actor)->position;
        } else {
            target_pos = &fallback_pos;

            target_pos->x.w.i = tile_center(reference_sprite->tile_x);
            target_pos->y.w.i = tile_center(reference_sprite->tile_y);

            for (step_count = 0; step_count < SNOW_WAVE_RANGE_TILES; step_count++) {
                ActorRecord *step_player;

                step_player = primary_actor_record;
                target_pos->x.w.i += tile_origin(dir_step_x[FACING_DIRECTION(step_player->creature.facing)]);
                target_pos->y.w.i += tile_origin(dir_step_y[FACING_DIRECTION(step_player->creature.facing)]);
                target_pos->z.w.i = step_player->creature.ground_height;
                target_pos->z.w.i = get_surface_height_at_record(target_pos);
                if (target_pos->z.w.i > TERRAIN_NO_FLOOR) {
                    ActorRecord *player;
                    player = primary_actor_record;
                    target_pos->z.w.i = player->creature.ground_height;
                }

                if (is_position_blocked_or_without_floor(target_pos->x.w.i, target_pos->y.w.i,
                                                         target_pos->z.w.i) != 0) {
                    ActorRecord *player;

                    player = primary_actor_record;
                    target_pos->x.w.i -= tile_origin(dir_step_x[FACING_DIRECTION(player->creature.facing)]);
                    target_pos->y.w.i -= tile_origin(dir_step_y[FACING_DIRECTION(player->creature.facing)]);
                    target_pos->z.w.i = player->creature.ground_height;
                    target_pos->z.w.i = get_surface_height_at_record(target_pos);
                    if (target_pos->z.w.i > TERRAIN_NO_FLOOR) {
                        ActorRecord *height_player;
                        height_player = primary_actor_record;
                        target_pos->z.w.i = height_player->creature.ground_height;
                    }
                    break;
                }
            }
        }

        create_interpolated_line_effect(spell, position, target_pos);
        spell->timer = 16;
        spell->spell.phase++;
        break;

    case LINE_SPELL_WAIT_LINE:
        spell->timer--;
        if (spell->timer > 0) {
            break;
        }
        spell->timer = 24;
        hit_actor = spell->target;
        spell->spell.phase++;
        if (hit_actor != NULL) {
            create_owner_offset_sprite_effect(spell, NODE_HEADER(hit_actor)->position);
        }
        break;

    case LINE_SPELL_HIT:
        if (spell->target != NULL) {
            s16 tint_timer;

            spell->target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            tint_timer = spell->timer;
            target_sprite = NODE_HEADER(spell->target)->sprite;
            if (tint_timer >= 12) {
                target_sprite->color.c.b += 8;
                if (target_sprite->color.c.r >= 0xE1) {
                    target_sprite->color.c.r = 0xE0;
                }
            } else {
                target_sprite->color.c.b -= 8;
                if (target_sprite->color.c.b < COLOR_NEUTRAL_LEVEL) {
                    target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                }
            }
        }

        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            spell->timer--;
            if (spell->timer >= 0) {
                break;
            }
        }

        if (spell->target != NULL) {
            ActorRecord *reset_object;
            apply_attack_power_and_element_effects(spell->target, 10, spell->spell.variant,
                                                   ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                                   (spell->angle << 9) + ANGLE_HALF_TURN, spell->spell.caster, 1);
            reset_object = spell->target;
            target_sprite = NODE_HEADER(reset_object)->sprite;

            reset_object->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
            target_sprite->color.word = COLOR_NEUTRAL;
        }
        if (spell->child_updates != 0) {
            spell->spell.phase++;
            break;
        }
        finish_snow_wave(spell);
        return;

    case LINE_SPELL_FINISH:
        if (spell->child_updates != 0) {
            break;
        }

        finish_snow_wave(spell);
        return;
    }
    spell->child_updates = 0;
}
