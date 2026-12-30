#include "dungeon/effect/projected_quad_scratch.h"
/* Projected effect quads, linked trails, particle animation, and a timed attack sequence. */
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "shared/object_node.h"
#include "dungeon/spell/wind_cutter.h"
#include "shared/object_flags.h"
#include "shared/audio_commands.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"

#define WIND_TRAIL_CORNERS 4

/* Transforms four colored vertices and queues a visible shaded quad with the requested depth bias. */
void project_vertex_shaded_effect_quad(EntityEffectSequencePrefix *quad, ObjectPosition *position,
                                       SpriteFrameState *render_state, s16 depth_bias) {
    GpuContext *render_context;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *mode;
    ProjectedShadedQuad *packet;
    const SpritePartTexture *texture;
    s32 ot_index;
    u16 render_flags;
    u8 primitive_code;
    GameWork *game_work = &g_game_work;
    MATRIX base_matrix;

    scratch->ordering_table = &game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    render_state->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = render_state->angle_x;
    scratch->angles.vz = render_state->angle_z;
    scratch->angles.vy = render_state->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&base_matrix);
    CompMatrix(&base_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = render_state->source;
    scratch->render_flags = render_state->flags;

    mode = game_work->draw_buffer->packetCursor;
    game_work->draw_buffer->packetCursor = mode + 1;
    SetDrawMode(mode, 0, GPU_DITHER_ON, GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0) & 0xFFFF, NULL);
    addPrim(&game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], mode);

    render_context = game_work->draw_buffer;
    packet = render_context->packetCursor;
    render_context->packetCursor = packet + 1;

    scratch->vertices[0].vx = quad->vertices[0].x;
    scratch->vertices[1].vx = quad->vertices[1].x;
    scratch->vertices[2].vx = quad->vertices[2].x;
    scratch->vertices[3].vx = quad->vertices[3].x;
    scratch->vertices[0].vy = quad->vertices[0].y;
    scratch->vertices[1].vy = quad->vertices[1].y;
    scratch->vertices[2].vy = quad->vertices[2].y;
    scratch->vertices[3].vy = quad->vertices[3].y;
    scratch->vertices[0].vz = quad->vertices[0].z;
    scratch->vertices[1].vz = quad->vertices[1].z;
    scratch->vertices[2].vz = quad->vertices[2].z;
    scratch->vertices[3].vz = quad->vertices[3].z;

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                           &packet->xy0.word, &packet->xy1.word, &packet->xy2.word, &packet->xy3.word,
                           &scratch->depth_cue, &scratch->gte_flag) -
               depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
        if ((((u16)(packet->xy0.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy0.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy1.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy1.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy2.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy2.parts.y + 0x20) < 0x121)) |
            (((u16)(packet->xy3.parts.x + 0x20) < 0x181) &&
             ((u16)(packet->xy3.parts.y + 0x20) < 0x121))) {
            render_state->flags &= ~SPRITE_OFFSCREEN;
            primitive_code = texture->code;
            render_state->color.c.cd = primitive_code;
            render_flags = scratch->render_flags;
            if (render_flags & SPRITE_SET_SEMI_TRANS) {
                render_state->color.c.cd = (render_flags & SPRITE_SEMI_TRANS) ? (primitive_code | GPU_CODE_SEMI_TRANS)
                                                                              : (primitive_code & ~GPU_CODE_SEMI_TRANS);
            }

            packet->color0.word = quad->colors[0].word;
            packet->color1.word = quad->colors[1].word;
            packet->color2.word = quad->colors[2].word;
            packet->color3.word = quad->colors[3].word;
            setlen(packet, GPU_POLY_G4_LENGTH);
            packet->color0.c.cd = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode = game_work->draw_buffer->packetCursor;
            game_work->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_ON, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, NULL);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }

    PopMatrix();
}

/* Draws a shaded quad for each node in the linked effect chain using that node's position and appearance. */
s32 draw_linked_effect_chain(EntityEffectSequencePrefix *quad, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;
    for (;;) {
        project_vertex_shaded_effect_quad(quad, position, sprite, 0);
        node = NODE_HEADER(quad)->chain_next;
        quad = NODE_BODY(node);
        if (node == NULL) break;
        position = node->position;
        sprite = node->sprite;
    }
    return 0;
}

/* Steps the two sprite parts through their texture frames as the countdown runs, moves them apart, cuts their
   height near the end and removes the effect at zero. */
void animate_paired_sprites_by_timer(EntityEffectSequenceBody *body) {
    s16 timer;

    timer = body->prefix.ticks_left;
    linked_effect_update_flag[0] = 1;
    switch (timer) {
    case 6:
    case 10:
        body->sprite_source[0].rect.u0 -= 96;
        body->sprite_source[1].rect.u0 -= 96;
        body->sprite_source[0].rect.v0 += 32;
        body->sprite_source[1].rect.v0 += 32;
        break;
    case 7:
    case 9:
    case 11:
    case 12:
        body->sprite_source[0].rect.u0 += 32;
        body->sprite_source[1].rect.u0 += 32;
        body->sprite_source[0].offset_x -= 1;
        body->sprite_source[1].offset_x += 1;
        break;
    case 5:
        body->sprite_source[0].rect.height = 24;
        body->sprite_source[1].rect.height = 24;
        body->sprite_source[0].offset_y = -12;
        body->sprite_source[1].offset_y = -12;
        body->sprite_source[0].rect.u0 += 32;
        body->sprite_source[1].rect.u0 += 32;
        break;
    case 3:
        body->sprite_source[0].rect.height = 16;
        body->sprite_source[1].rect.height = 16;
        body->sprite_source[0].offset_y = -8;
        body->sprite_source[1].offset_y = -8;
    /* fallthrough */
    case 4:
    case 8:
    case 13:
        body->sprite_source[0].rect.u0 += 32;
        body->sprite_source[1].rect.u0 += 32;
        break;
    }
    body->prefix.ticks_left--;
    if (body->prefix.ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
/* Eight direction pairs of one step for unit motion,
 * then eight of five steps for the sweep of the trail. */
const SpriteDirectionSteps rotating_sprite_direction_steps = { { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, 65535 }, { 0, 65535 }, { 1, 65535 } } };
const SpriteDirectionSteps linked_effect_octant_offsets[1] = { { { { 5, 0 }, { 5, 5 }, { 0, 5 }, { -5, 5 }, { -5, 0 }, { -5, 65531 }, { 0, 65531 }, { 5, 65531 } } } };

/* Moves and animates a sprite while fading its grayscale color in proportion to its remaining lifetime. */
void fade_moving_effect(EntityEffectSequencePrefix *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 brightness;
    s32 x;
    s32 y;
    s32 dx;
    s32 dy;
    u16 ticks_left;

    ticks_left = effect->ticks_left;
    linked_effect_update_flag[0] = 1;
    effect->ticks_left = ticks_left - 1;
    advance_sprite_animation_and_textures(sprite);
    brightness = (effect->ticks_left << 7) /
                 effect->duration;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    x = position->x.v;
    dx = position->velocity_x.v;
    y = position->y.v;
    dy = position->velocity_y.v;
    position->x.v = x + dx;
    position->y.v = y + dy;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Fades the sprite's grayscale color in proportion to its remaining lifetime and removes it at zero. What creates this
 * sprite is not known. */
void fade_gray_sprite_by_remaining_life(EntityEffectSequencePrefix *fadeState, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite) {
    s32 brightness;
    s16 remainingTicks;

    remainingTicks = fadeState->ticks_left - 1;
    brightness = (remainingTicks * COLOR_NEUTRAL_LEVEL) / fadeState->duration;
    linked_effect_update_flag[0] = 1;
    fadeState->ticks_left = remainingTicks;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
    if (fadeState->ticks_left <= 0) {
        NODE_MARK_REMOVE(fadeState);
    }
}

/* Scales four saved vertex colors by the remaining lifetime and removes the effect when the countdown
   ends. */
void fade_quad_vertex_colors(EntityEffectSequencePrefix *fade) {
    s32 color_index;
    s16 ticks_left;

    ticks_left = fade->ticks_left;
    linked_effect_update_flag[0] = 1;
    ticks_left--;
    fade->ticks_left = ticks_left;
    for (color_index = 0; color_index < WIND_TRAIL_CORNERS; color_index++) {
        fade->colors[color_index].c.r =
            fade->initial_colors[color_index].c.r * fade->ticks_left /
            fade->duration;
        fade->colors[color_index].c.g =
            fade->initial_colors[color_index].c.g * fade->ticks_left /
            fade->duration;
        fade->colors[color_index].c.b =
            fade->initial_colors[color_index].c.b * fade->ticks_left /
            fade->duration;
    }
    if (fade->ticks_left <= 0) {
        NODE_MARK_REMOVE(fade);
    }
}

/* Move the first two corners over sweep_ticks updates and fade all four until the quad expires. */
void interpolate_quad_geometry_and_fade_colors(EntityEffectSequencePrefix *effect) {
    s32 sweep_ticks;
    s32 elapsed_ticks;
    s32 color_index;
    s16 ticks_left;

    ticks_left = effect->ticks_left - 1;
    linked_effect_update_flag[0] = 1;
    sweep_ticks = effect->sweep_ticks;
    effect->ticks_left = ticks_left;
    elapsed_ticks = effect->duration - ticks_left;
    if (sweep_ticks >= elapsed_ticks) {
        effect->vertices[0].x = effect->vertices[2].x +
                                (effect->sweep[0].x * elapsed_ticks / sweep_ticks);
        effect->vertices[0].y = effect->vertices[2].y +
                                (effect->sweep[0].y * (effect->duration - effect->ticks_left) / effect->sweep_ticks);
        effect->vertices[0].z = effect->vertices[2].z +
                                (effect->sweep[0].z * (effect->duration - effect->ticks_left) / effect->sweep_ticks);
        effect->vertices[1].x = effect->vertices[3].x +
                                (effect->sweep[1].x * (effect->duration - effect->ticks_left) / effect->sweep_ticks);
        effect->vertices[1].y = effect->vertices[3].y +
                                (effect->sweep[1].y * (effect->duration - effect->ticks_left) / effect->sweep_ticks);
        effect->vertices[1].z = effect->vertices[3].z +
                                (effect->sweep[1].z * (effect->duration - effect->ticks_left) / effect->sweep_ticks);
    }
    for (color_index = 0; color_index < WIND_TRAIL_CORNERS; color_index++) {
        effect->colors[color_index].c.r =
            effect->initial_colors[color_index].c.r * effect->ticks_left / effect->duration;
        effect->colors[color_index].c.g =
            effect->initial_colors[color_index].c.g * effect->ticks_left / effect->duration;
        effect->colors[color_index].c.b =
            effect->initial_colors[color_index].c.b * effect->ticks_left / effect->duration;
    }
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Fades and rotates a sprite while moving its first part one unit left a tick, then removes it when its
   countdown ends. */
void fade_and_rotate_effect_sprite(EntityEffectSequenceBody *effect, s32 unused, SpriteFrameState *sprite) {
    s32 intensity;
    s16 ticks_left;

    ticks_left = effect->prefix.ticks_left - 1;
    intensity = (ticks_left * COLOR_NEUTRAL_LEVEL) / effect->prefix.duration;
    linked_effect_update_flag[0] = 1;
    effect->prefix.ticks_left = ticks_left;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    effect->sprite_source[0].offset_x -= 1;
    sprite->angle_z += effect->prefix.spin_step;
    if (effect->prefix.ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Rotates the sprite and fades its grayscale color in proportion to the countdown, then removes it. */
void rotate_and_fade_timed_sprite(EntityEffectSequencePrefix *effect, ObjectPosition *unused_position,
                                  SpriteFrameState *sprite) {
    s32 scaled_count;
    s16 count;
    u16 angle;

    count = effect->ticks_left - 1;
    scaled_count = (count * COLOR_NEUTRAL_LEVEL) / effect->duration;
    effect->ticks_left = count;
    angle = sprite->angle_z;
    linked_effect_update_flag[0] = 1;
    sprite->angle_z = angle + 0x190;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = scaled_count;
    if (effect->ticks_left > 0) {
        return;
    }
    NODE_MARK_REMOVE(effect);
}

/* Offset the sprite from the saved origin and give it the selected direction step. */
void create_rotating_directional_sprite(LinkedTrailSpellBody *trail, ObjectPosition *unused_position,
                                        SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z) {
    SpriteDirectionSteps direction_table;
    ObjectNodeHeader *node;
    SpriteFrameState *part;
    ObjectPosition *coords;
    EntityEffectSequencePrefix *setup;

    direction_table = rotating_sprite_direction_steps;
    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        setup = NODE_BODY(node);
        setup->ticks_left = 5;
        setup->duration = 5;
        node->update_callback = fade_moving_effect;
        register_node(node, project_sprite_chain);

        part = node->sprite;
        part->tpage_abr = BLEND_ADD;
        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        part->angle_z = (rand() & DIRECTION_MASK) << DIRECTION_SHIFT;
        part->depth_bias = 0;

        coords = node->position;
        coords->x.w.i = offset_x;
        coords->y.w.i = offset_y;
        coords->z.w.i = offset_z;
        coords->x.w.i += trail->base.x;
        coords->y.w.i += trail->base.y;
        coords->z.w.i += trail->base.z;

        coords->velocity_x.v =
            direction_table.entries[trail->direction].x * WORLD_UNITS(16);
        coords->velocity_y.v =
            direction_table.entries[trail->direction].y * WORLD_UNITS(16);

        part = node->sprite;
        part->scale_x = part->scale_y = ONE / 2;
        part->color.c.r = part->color.c.g = part->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(part, directional_sprite_entries, 0);
    }
}

/* spell.phase of the spell. */
enum LinkedTrailSpellPhase {
    LINKED_TRAIL_BEGIN = 0,
    LINKED_TRAIL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    LINKED_TRAIL_CAST = 2, /* create the parts of the effect in 33 ticks */
    LINKED_TRAIL_HOLD = 3, /* wait up to 17 ticks, none with the player off screen; with no part left the spell is removed here */
    LINKED_TRAIL_WAIT_PARTS = 4, /* wait until no part is left, then remove */
};

/* Cast cues are ticks remaining, after the decrement. */
enum LinkedTrailCue {
    TRAIL_BURST_AT = 24,
    TRAIL_SOUND_AT = 18,
    TRAIL_WINDOW_LIMIT = 10, /* The inner test already limits sampling to 5 ticks left or fewer. */
    TRAIL_FIRST_SAMPLE_AT = 5,
    TRAIL_FIRST_STRIP_AT = 4,
    TRAIL_SKIP_AT = 3,
    TRAIL_SECOND_STRIP_AT = 2,
    TRAIL_FINISH_AT = 1
};

enum {
    TRAIL_ACTION_TICKS = 20,
    TRAIL_PLAYER_BIAS = 6,
    TRAIL_CAST_TICKS = 33,
    TRAIL_HOLD_START = 16,
    TRAIL_PART_FLAGS = NODE_WITH_SPRITE | NODE_EVICTABLE,
    TRAIL_PART_TICKS = 20,
    TRAIL_BURST_COUNT = 10,
    TRAIL_MIN_SPIN = 200,
    TRAIL_ANGLE_STEPS = 16,
    TRAIL_SWEEP_TICKS = 2,
    TRAIL_SWEEP_SCALE = 8,
    TRAIL_SPARK_COUNT = 16,
    TRAIL_TARGET_TICKS = 13,
    TRAIL_TARGET_BIAS = 6
};

enum {
    TRAIL_BRIGHT = 0x804020,
    TRAIL_DIM = 0x201008,
    TRAIL_DARK = 0x010000
};

/* Attachment zero supplies both the initial burst and the moving end of the trail. */
static __inline__ SpritePartCommand *read_trail_attachment(LinkedTrailSpellBody *trail) {
    return get_sprite_attachment_vector(reference_tile_object.source, &reference_tile_object,
                                        (SVECTOR *)&trail->attachment, 0);
}

static __inline__ void place_at_trail_attachment(ObjectPosition *pos, const LinkedTrailSpellBody *trail) {
    pos->x.w.i = trail->attachment.x + view_reference_entity.x.w.i;
    pos->y.w.i = trail->attachment.y + view_reference_entity.y.w.i;
    pos->z.w.i = trail->attachment.z + view_reference_entity.z.w.i;
}

static __inline__ void place_at_trail_origin(ObjectPosition *pos, const LinkedTrailSpellBody *trail) {
    pos->x.w.i = trail->base.x;
    pos->y.w.i = trail->base.y;
    pos->z.w.i = trail->base.z;
}

static __inline__ void set_trail_lifetime(EntityEffectSequencePrefix *part, s16 ticks) {
    part->ticks_left = ticks;
    part->duration = ticks;
}

static __inline__ void set_trail_blend(SpriteFrameState *sprite, u16 blend) {
    sprite->tpage_abr = blend;
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
}

static __inline__ void set_trail_scale_and_tint(SpriteFrameState *sprite) {
    sprite->scale_x = sprite->scale_y = ONE;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
}

static __inline__ void set_trail_appearance(EntityEffectSequenceBody *part, SpriteFrameState *sprite) {
    set_trail_scale_and_tint(sprite);
    part->sprite_source[0] = linked_effect_sprite_command[0];
    sprite->source = part->sprite_source;
}

static __inline__ SpriteFrameState *register_trail_sprite(ObjectNodeHeader *node, void (*update)()) {
    node->update_callback = update;
    register_node(node, project_sprite_chain);
    return node->sprite;
}

static __inline__ u16 trail_particle_angle(void) {
    return (rand() & (TRAIL_ANGLE_STEPS - 1)) * (ANGLE_FULL_TURN / TRAIL_ANGLE_STEPS);
}

static __inline__ void set_burst_particle_appearance(EntityEffectSequenceBody *part, SpriteFrameState *sprite) {
    set_trail_scale_and_tint(sprite);
    sprite->angle_x = trail_particle_angle();
    sprite->angle_y = trail_particle_angle();
    sprite->angle_z = trail_particle_angle();
    part->sprite_source[0] = *linked_effect_rotating_particle_command;
    sprite->source = part->sprite_source;
}

/* Sample zero anchors the trail. Each strip is numbered for the sample where it ends. */
static __inline__ s32 trail_pair_index(s16 timer) {
    s32 pair = 0;

    if (timer == TRAIL_FIRST_STRIP_AT) {
        pair = 1;
    }
    if (timer == TRAIL_SECOND_STRIP_AT) {
        pair = 2;
    }
    if (timer == TRAIL_FINISH_AT) {
        pair = 3;
    }
    return pair;
}

/* The projector doubles these offsets from the saved origin. Even rows trace the attachment,
 * odd rows the midpoint between the player and the attachment. Each division rounds separately. */
static __inline__ void sample_trail_pair(LinkedTrailSpellBody *trail, s32 pair) {
    trail->path[pair * 2][0] = trail->attachment.x / 2 + (view_reference_entity.x.w.i - trail->base.x) / 2;
    trail->path[pair * 2][1] = trail->attachment.y / 2 + (view_reference_entity.y.w.i - trail->base.y) / 2;
    trail->path[pair * 2][2] = trail->attachment.z / 2 + (view_reference_entity.z.w.i - trail->base.z) / 2;
    trail->path[pair * 2 + 1][0] = trail->attachment.x / 4 + (view_reference_entity.x.w.i - trail->base.x) / 2;
    trail->path[pair * 2 + 1][1] = trail->attachment.y / 4 + (view_reference_entity.y.w.i - trail->base.y) / 2;
    trail->path[pair * 2 + 1][2] = trail->attachment.z / 4 + (view_reference_entity.z.w.i - trail->base.z) / 2;
}

static __inline__ s16 trail_coordinate(const LinkedTrailSpellBody *trail, s32 row, s32 axis) {
    /* BYTES: Reading the path in place compiles to other code. */
    return trail->path[row][axis];
}

/* Both edges run from the newer sample back to the preceding sample. */
static __inline__ void set_trail_edges(EntityEffectSequencePrefix *quad, const LinkedTrailSpellBody *trail,
                                       s32 outer, s32 inner) {
    quad->vertices[0].x = trail_coordinate(trail, outer, 0);
    quad->vertices[0].y = trail_coordinate(trail, outer, 1);
    quad->vertices[0].z = trail_coordinate(trail, outer, 2);
    quad->vertices[1].x = trail_coordinate(trail, outer - 2, 0);
    quad->vertices[1].y = trail_coordinate(trail, outer - 2, 1);
    quad->vertices[1].z = trail_coordinate(trail, outer - 2, 2);

    quad->vertices[2].x = trail_coordinate(trail, inner, 0);
    quad->vertices[2].y = trail_coordinate(trail, inner, 1);
    quad->vertices[2].z = trail_coordinate(trail, inner, 2);
    quad->vertices[3].x = trail_coordinate(trail, inner - 2, 0);
    quad->vertices[3].y = trail_coordinate(trail, inner - 2, 1);
    quad->vertices[3].z = trail_coordinate(trail, inner - 2, 2);
}

static __inline__ void copy_trail_colors(EntityEffectSequencePrefix *quad) {
    quad->colors[0].word = quad->initial_colors[0].word;
    quad->colors[1].word = quad->initial_colors[1].word;
    quad->colors[2].word = quad->initial_colors[2].word;
    quad->colors[3].word = quad->initial_colors[3].word;
}

static __inline__ SpriteFrameState *register_trail_strip(ObjectNodeHeader *node,
                                                         EntityEffectSequenceBody *part) {
    set_trail_lifetime(&part->prefix, TRAIL_PART_TICKS);
    node->update_callback = fade_quad_vertex_colors;
    register_node(node, draw_linked_effect_chain);
    return node->sprite;
}

static __inline__ SpriteFrameState *register_shaded_strip(ObjectNodeHeader *node,
                                                          EntityEffectSequenceBody *part,
                                                          u32 bright_color, u32 dim_color) {
    EntityEffectSequencePrefix *quad = &part->prefix;

    quad->initial_colors[0].word = bright_color;
    quad->initial_colors[2].word = dim_color;
    quad->initial_colors[3].word = dim_color;
    quad->initial_colors[1].word = bright_color;
    copy_trail_colors(quad);
    return register_trail_strip(node, part);
}

static __inline__ void configure_trail_strip(EntityEffectSequenceBody *part, SpriteFrameState *sprite,
                                             const LinkedTrailSpellBody *trail, s32 pair) {
    set_trail_blend(sprite, BLEND_ADD);
    set_trail_edges(&part->prefix, trail, pair * 2, pair * 2 + 1);
}

static __inline__ SpriteFrameState *register_trail_sweep(ObjectNodeHeader *node,
                                                         EntityEffectSequenceBody *part) {
    EntityEffectSequencePrefix *quad = &part->prefix;

    set_trail_lifetime(quad, TRAIL_PART_TICKS);
    quad->initial_colors[0].word = TRAIL_DARK;
    quad->initial_colors[2].word = TRAIL_BRIGHT;
    quad->initial_colors[3].word = TRAIL_BRIGHT;
    quad->initial_colors[1].word = TRAIL_DARK;
    quad->sweep_ticks = TRAIL_SWEEP_TICKS;
    copy_trail_colors(quad);
    node->update_callback = interpolate_quad_geometry_and_fade_colors;
    register_node(node, draw_linked_effect_chain);
    return node->sprite;
}

/* Start both edges on the outer span. The update moves only vertices 0 and 1. */
static __inline__ void configure_trail_sweep(EntityEffectSequenceBody *part, SpriteFrameState *sprite,
                                             const LinkedTrailSpellBody *trail, s32 pair,
                                             const SpriteDirectionSteps *offsets) {
    EntityEffectSequencePrefix *quad = &part->prefix;

    set_trail_blend(sprite, BLEND_ADD);
    set_trail_edges(quad, trail, pair * 2, pair * 2);
    quad->sweep[0].x = offsets->entries[trail->direction].x * TRAIL_SWEEP_SCALE;
    quad->sweep[0].y = offsets->entries[trail->direction].y * TRAIL_SWEEP_SCALE;
    quad->sweep[0].z = 0;
    quad->sweep[1].x = offsets->entries[trail->direction].x * TRAIL_SWEEP_SCALE;
    quad->sweep[1].y = offsets->entries[trail->direction].y * TRAIL_SWEEP_SCALE;
    quad->sweep[1].z = 0;
}

static __inline__ s32 trail_spark_offset(s32 start, s32 end, s32 fraction) {
    return start * 2 + (end - start) * fraction / TRAIL_SPARK_COUNT;
}

/* Row 6 is the last outer point, row 2 the second. Convert back to world scale. */
static __inline__ void spawn_trail_spark(LinkedTrailSpellBody *trail, ObjectPosition *position,
                                         SpriteFrameState *effect_sprite, s32 sample_index) {
    s32 fraction;
    s32 trail_x;
    s32 trail_y;
    s32 trail_z;

    fraction = sample_index << 1;
    trail_x = trail_spark_offset(trail->path[6][0], trail->path[2][0], fraction);
    trail_y = trail_spark_offset(trail->path[6][1], trail->path[2][1], fraction);
    trail_z = trail_spark_offset(trail->path[6][2], trail->path[2][2], fraction);
    create_rotating_directional_sprite(trail, position, effect_sprite, trail_x, trail_y, trail_z);
}

/* Trace the player's swing with up to three fading strips, of which the first has no color
 * and adds nothing to the picture. At one tick left, sweep
 * the last two spans in the release direction, scatter sparks and mark the player's target. */
void update_wind_cutter_spell(LinkedTrailSpellBody *trail, ObjectPosition *effect_pos,
                              SpriteFrameState *effect_sprite) {
    SpriteDirectionSteps sweep_offsets = *linked_effect_octant_offsets;

    trail->age++;

    switch (trail->spell.phase) {
    case LINKED_TRAIL_BEGIN: {
        ActorRecord *player = primary_actor_record;

        /* Save the player's position now. The sweep direction comes from the facing at release. */
        ((PlayerRecord *)player)->trail_sprite_source = NULL;
        player->action_timer = TRAIL_ACTION_TICKS;
        reference_tile_object.depth_bias = TRAIL_PLAYER_BIAS;
        trail->spell.phase++;
        trail->base.x = view_reference_entity.x.w.i;
        trail->base.y = view_reference_entity.y.w.i;
        linked_effect_update_flag[0] = 1;
        trail->base.z = view_reference_entity.z.w.i;
    }
    /* fallthrough */

    case LINKED_TRAIL_WAIT_RELEASE:
        if ((*trail->spell.context & ACTION_SPELL_RELEASED) != 0) {
            u16 angle;

            trail->timer = TRAIL_CAST_TICKS;
            /* The player's attack waits for this count to reach zero. */
            primary_actor_record->action_data.halves.high--;
            primary_actor_record->tail.player.attack_spell_id = trail->spell.spell_id;
            angle = primary_actor_record->creature.facing;
            trail->spell.phase++;
            trail->age = 0;
            trail->direction = FACING_DIRECTION(angle);
        }
        break;

    case LINKED_TRAIL_CAST: {
        ObjectNodeHeader *node;
        EntityEffectSequenceBody *part;
        SpriteFrameState *sprite;
        ObjectPosition *pos;
        ActorRecord *target;
        s32 spawn_index;

        /* The countdown reaches the burst first, then the sound, then the four samples. */
        if (--trail->timer <= 0) {
            trail->timer = TRAIL_HOLD_START;
            trail->spell.phase++;
            break;
        }

        if (trail->timer == TRAIL_SOUND_AT) {
            s32 sound_status = read_sound_mode_blocking_status(SOUND_KIND_STREAM);

            play_sound_if_enabled(sound_status != SOUND_STATUS_PAUSED ? AUDIO_PLAY_CD_CUE : AUDIO_RESUME_CD);
        }

        /* Query the attachment separately for the spinning particles and the quarter-additive sprite. */
        if (trail->timer == TRAIL_BURST_AT && read_trail_attachment(trail) != NULL) {
            for (spawn_index = 0; spawn_index < TRAIL_BURST_COUNT; spawn_index++) {
                node = alloc_flagged_object_node(TRAIL_PART_FLAGS);
                if (node == NULL) {
                    continue;
                }
                part = NODE_BODY(node);
                set_trail_lifetime(&part->prefix, TRAIL_PART_TICKS);
                part->prefix.spin_step = (rand() & 0xFF) + TRAIL_MIN_SPIN;
                sprite = register_trail_sprite(node, fade_and_rotate_effect_sprite);
                set_trail_blend(sprite, BLEND_ADD);
                pos = node->position;
                place_at_trail_attachment(pos, trail);
                sprite = node->sprite;
                set_burst_particle_appearance(part, sprite);
            }
        }

        if (trail->timer == TRAIL_BURST_AT && read_trail_attachment(trail) != NULL) {
            node = alloc_flagged_object_node(TRAIL_PART_FLAGS);
            if (node != NULL) {
                part = NODE_BODY(node);
                set_trail_lifetime(&part->prefix, TRAIL_PART_TICKS);
                sprite = register_trail_sprite(node, rotate_and_fade_timed_sprite);
                set_trail_blend(sprite, BLEND_ADD_QUARTER);
                pos = node->position;
                place_at_trail_attachment(pos, trail);
                sprite = node->sprite;
                set_trail_appearance(part, sprite);
            }
        }

        /* Sample at 5, 4, 2 and 1 ticks left. Each strip connects two consecutive samples. */
        /* BYTES: The outer test preserves both comparisons for the same four ticks. */
        if (trail->timer < TRAIL_WINDOW_LIMIT &&
            (trail->timer <= TRAIL_FIRST_SAMPLE_AT && trail->timer != TRAIL_SKIP_AT)) {
            s32 pair = trail_pair_index(trail->timer);

            if (read_trail_attachment(trail) != NULL) {
                /* BYTES: Local color words give the same gradient with the original load order. */
                u32 dim_color;

                sample_trail_pair(trail, pair);

                /* The first strip keeps the zero colors it was created with. Only the next two get a gradient. */
                if (trail->timer == TRAIL_FIRST_STRIP_AT &&
                    (node = alloc_flagged_object_node(TRAIL_PART_FLAGS)) != NULL) {
                    part = NODE_BODY(node);
                    sprite = register_trail_strip(node, part);
                    configure_trail_strip(part, sprite, trail, 1);
                    pos = node->position;
                    place_at_trail_origin(pos, trail);
                    sprite = node->sprite;
                    set_trail_appearance(part, sprite);
                }

                if (trail->timer == TRAIL_SECOND_STRIP_AT &&
                    (node = alloc_flagged_object_node(TRAIL_PART_FLAGS)) != NULL) {
                    u32 bright_color;

                    part = NODE_BODY(node);
                    bright_color = TRAIL_BRIGHT;
                    dim_color = TRAIL_DIM;
                    sprite = register_shaded_strip(node, part, bright_color, dim_color);
                    configure_trail_strip(part, sprite, trail, 2);
                    pos = node->position;
                    place_at_trail_origin(pos, trail);
                    sprite = node->sprite;
                    set_trail_appearance(part, sprite);
                }

                /* The four steps of the last tick are independent: a failed allocation skips only its own part. */
                if (trail->timer == TRAIL_FINISH_AT &&
                    (node = alloc_flagged_object_node(TRAIL_PART_FLAGS)) != NULL) {
                    u32 bright_color;

                    part = NODE_BODY(node);
                    bright_color = TRAIL_BRIGHT;
                    dim_color = TRAIL_DIM;
                    sprite = register_shaded_strip(node, part, bright_color, dim_color);
                    configure_trail_strip(part, sprite, trail, 3);
                    pos = node->position;
                    place_at_trail_origin(pos, trail);
                    sprite = node->sprite;
                    set_trail_appearance(part, sprite);
                }

                /* Each of the last two outer spans can produce a separate moving quad. */
                if (trail->timer == TRAIL_FINISH_AT &&
                    (node = alloc_flagged_object_node(TRAIL_PART_FLAGS)) != NULL) {
                    part = NODE_BODY(node);
                    sprite = register_trail_sweep(node, part);
                    configure_trail_sweep(part, sprite, trail, 2, &sweep_offsets);
                    pos = node->position;
                    place_at_trail_origin(pos, trail);
                    sprite = node->sprite;
                    set_trail_appearance(part, sprite);
                }

                if (trail->timer == TRAIL_FINISH_AT &&
                    (node = alloc_flagged_object_node(TRAIL_PART_FLAGS)) != NULL) {
                    part = NODE_BODY(node);
                    sprite = register_trail_sweep(node, part);
                    configure_trail_sweep(part, sprite, trail, 3, &sweep_offsets);
                    pos = node->position;
                    place_at_trail_origin(pos, trail);
                    sprite = node->sprite;
                    set_trail_appearance(part, sprite);
                }

                /* Spread sparks from the last outer point toward the second, stopping one step short. */
                if (trail->timer == TRAIL_FINISH_AT) {
                    for (spawn_index = 0; spawn_index < TRAIL_SPARK_COUNT; spawn_index++) {
                        spawn_trail_spark(trail, effect_pos, effect_sprite, spawn_index);
                    }
                }
            }
        }

        /* A missing attachment still allows the two-part sprite on the target. */
        target = primary_actor_record->creature.target;
        if (target == NULL || trail->timer != TRAIL_FINISH_AT) {
            break;
        }

        node = alloc_flagged_object_node(TRAIL_PART_FLAGS);
        if (node != NULL) {
            ObjectPosition *target_pos;

            part = NODE_BODY(node);
            set_trail_lifetime(&part->prefix, TRAIL_TARGET_TICKS);
            sprite = register_trail_sprite(node, animate_paired_sprites_by_timer);
            sprite->depth_bias = TRAIL_TARGET_BIAS;
            sprite->flags &= ~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            target_pos = NODE_HEADER(target)->position;
            pos = node->position;
            pos->x.w.i = target_pos->x.w.i;
            pos->y.w.i = target_pos->y.w.i;
            pos->z.w.i = target_pos->z.w.i - (entity_height_offsets[target->creature.species] >> 1);
            sprite = node->sprite;
            set_trail_scale_and_tint(sprite);
            part->sprite_source[0] = linked_effect_target_sprite_commands[0];
            part->sprite_source[1] = linked_effect_target_sprite_commands[1];
            sprite->source = part->sprite_source;
        }
        break;
    }

    case LINKED_TRAIL_HOLD:
        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) != 0 || --trail->timer < 0) {
            trail->spell.phase = LINKED_TRAIL_WAIT_PARTS;
        }
        /* Check for updates even while the hold timer is running. */
        /* fallthrough */

    case LINKED_TRAIL_WAIT_PARTS:
        /* Fade callbacks signal even on their last tick. A tick without a signal releases the action. */
        if (linked_effect_update_flag[0] == 0) {
            g_dungeon_status.active_actor = NULL;
            reference_tile_object.depth_bias = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(trail);
            break;
        }
        linked_effect_update_flag[0] = 0;
        break;
    }
}
