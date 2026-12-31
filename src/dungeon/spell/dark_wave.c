#include "common.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/rand.h"
#include "shared/actor_status_ids.h"
#include "shared/audio_commands.h"
#include "shared/dir_step.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "shared/sprite_source.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "engine/graphics/sprite_animation.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"
#include "dungeon/data.h"
#include "dungeon/effect.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/effect/sprite/shaded_effect_update_flag.h"
#include "dungeon/item.h"
#include "dungeon/item/effect.h"
#include "dungeon/item/message.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/spell/dark_wave.h"
#include "dungeon/system.h"
#include "dungeon/system/random.h"
#include "slus/imports.h"

/* The spell Dark Wave: a copy of the user's sprite flies to the target and bursts into sparks there; the target gets
 * a damage guard, and a message ends the spell. The other routines are that copy, its trail, the sparks and the
 * flash. The bank's message and what stands before it are data of the disc. */

/* One radial spark, shared by the fade update and the linked quad renderer. */
typedef struct RadialSparkBody {
    SpriteColor colors[4];
    SpriteColor original[4];
    s16 vertices[4][3];
    u8 pad_38[0x22];
    s16 remaining;
    s16 duration;
} RadialSparkBody;

/* Body of the grey sprite that create_positioned_render_effect places at an item projectile's impact:
 * it sets both counts to 60 and keeps the projectile's target, and installs
 * spin_scale_and_flicker_sprite, which counts ticks_left down to removal. */
typedef struct PositionedRenderEffectBody {
    /* PAD: Bytes 0x00-0x59, 0x5E-0x75, 0x82-0x87 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x5A];
    s16 ticks_left;
    s16 tick_total;
    u8 pad_5E[0x18];
    SpritePartTexture part; /* the sprite's one part command (the sprite source points here) */
    u8 pad_82[0x6];
    struct ActorRecord *target;
} PositionedRenderEffectBody;

/* Body of the sprite effect that grows and fades: create_random_offset_effect sets the two counts and
 * installs grow_and_fade_trail_sprite. */
typedef struct FadingSpriteEffectBody {
    /* PAD: Bytes 0x00-0x59 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x5A];
    s16 ticks_left;
    s16 tick_total;
} FadingSpriteEffectBody;

/* ResolvedItemProjectile.phase */
enum ItemProjectilePhase {
    ITEM_PROJECTILE_BEGIN = 0,
    ITEM_PROJECTILE_FLY = 1, /* to the target, or straight on when there is none */
    ITEM_PROJECTILE_HIT = 2, /* at the target: shrinks, the sparks grow */
    ITEM_PROJECTILE_BURST = 3, /* hidden, the last sparks */
};

#define RADIAL_SPARK_CORNERS 4

/* The chosen channels of RadialSparkBody.original share one bright intensity. */
/* Brighten each color channel selected by the random bits before fading the spark */
#define RADIAL_SPARK_BRIGHT_LEVEL 0x90

enum DarkWaveTint {
    WAVE_DIM = 60,
    WAVE_RED = 1,
    WAVE_GREEN = 2,
    WAVE_BLUE = 4,
    WAVE_RGB = WAVE_RED | WAVE_GREEN | WAVE_BLUE
};

enum DarkWaveFlight {
    WAVE_LAUNCH_DELAY = 6,
    WAVE_LAUNCH_LIFT = 90,
    WAVE_TARGET_DEPTH_BIAS = 8,
    WAVE_TICKS_PER_TILE = 2,
    WAVE_BASE_FLIGHT_TICKS = 11,
    WAVE_STRAIGHT_TIMER = 10,
    WAVE_TRAIL_MIN_TICKS = 5,
    WAVE_TRAIL_COUNT = 4,

    /* Far, mid and near refer to the time left before taking a step. */
    WAVE_FAR_MIN_TICKS = 14, WAVE_FAR_RESERVE = 11,
    WAVE_MID_MIN_TICKS = 11, WAVE_MID_RESERVE = 9,
    WAVE_NEAR_MIN_TICKS = 5, WAVE_NEAR_RESERVE = 4
};

enum DarkWaveParticle {
    WAVE_TRAIL_SPRITE,
    WAVE_RADIAL_SPARK
};

enum DarkWaveImpact {
    WAVE_IMPACT_DELAY = 6, /* No reader of impact_delay found. Purpose unknown. */
    WAVE_INITIAL_RADIUS = 30,
    WAVE_RADIUS_STEP = 3,
    WAVE_FLASH_TICK = 2,
    WAVE_SHRINK_FROM = 10,
    WAVE_SHRINK_STEP = 200,
    WAVE_ONE_SPARK_FROM = 30,
    WAVE_TWO_SPARKS_FROM = 40,
    WAVE_THREE_SPARKS_FROM = 45,
    WAVE_HIDE_TICK = 50
};

enum DarkWaveBurst {
    WAVE_ATTACH_TICK = 1,
    WAVE_EXTRA_PAIR_TICK = 16,
    WAVE_EXTRA_TRIPLE_TICK = 17,
    WAVE_LAST_SPARK_TICK = 18,
    WAVE_END_TICK = 27
};

enum ResolvedEffectPhase {
    RESOLVED_EFFECT_INIT = 0,
    RESOLVED_EFFECT_FOLLOW_OWNER = 1,
    RESOLVED_EFFECT_SPAWN_COPY = 2,
    RESOLVED_EFFECT_FOLLOW_COPY = 3,
    RESOLVED_EFFECT_WAIT_SPRITES = 4,
};

/* ResolvedItemEffect.follow_spawned controls whether the spell copies the projectile position. */
enum DarkWaveFollow {
    DARK_WAVE_DETACHED = 0, /* Stop copying the position when the spawned node is removed */
    DARK_WAVE_TRACK_COPY = 0x63, /* Copy the live projectile coordinates into the spell each update */
};

/* Draws random bit fields until the value is below the positive limit; returns 0 for a nonpositive limit. */
static s32 rand_below_clamped_limit(s32 limit) {
    s32 sample;

    if (limit < 0) {
        limit = 0;
    }

    sample = 0;
    if (limit != 0) {
        if (limit < 5) {
            do {
                sample = (rand() & 0xC) >> 2;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x11) {
            do {
                sample = (rand() & 0xF0) >> 4;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x41) {
            do {
                sample = (rand() & 0xFC) >> 2;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x101) {
            do {
                sample = (rand() & 0xFF0) >> 4;
            } while (sample >= limit);
            return sample;
        }
        if (limit < 0x1001) {
            do {
                sample = rand() & 0xFFF;
            } while (sample >= limit);
            return sample;
        }
        do {
            sample = rand() & 0xFFFF;
        } while (sample >= limit);
    }
    return sample;
}

/* Transforms four colored vertices and queues a visible shaded quad with the requested depth bias. */
static void project_and_queue_shaded_quad(RadialSparkBody *quad, ObjectPosition *position,
                                          SpriteFrameState *render_state, s16 depth_bias) {
    GpuContext *render_context;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *mode;
    POLY_G4 *packet;
    u8 *texture;
    s32 ot_index;
    u16 render_flags;
    u8 prim_code;
    GameWork *game_work = &g_game_work;
    MATRIX current_matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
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
    ReadRotMatrix(&current_matrix);
    CompMatrix(&current_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = render_state->source;
    scratch->render_flags = render_state->flags;

    mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = mode + 1;
    SetDrawMode(mode, 0, GPU_DITHER_ON, GetTPage(TEXTURE_4BIT, BLEND_RATE_HALF, 0, 0) & 0xFFFF, NULL);
    addPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE], mode);

    render_context = g_game_work.draw_buffer;
    packet = render_context->packetCursor;
    render_context->packetCursor = packet + 1;

    scratch->vertices[0].vx = quad->vertices[0][0];
    scratch->vertices[1].vx = quad->vertices[1][0];
    scratch->vertices[2].vx = quad->vertices[2][0];
    scratch->vertices[3].vx = quad->vertices[3][0];
    scratch->vertices[0].vy = quad->vertices[0][1];
    scratch->vertices[1].vy = quad->vertices[1][1];
    scratch->vertices[2].vy = quad->vertices[2][1];
    scratch->vertices[3].vy = quad->vertices[3][1];
    scratch->vertices[0].vz = quad->vertices[0][2];
    scratch->vertices[1].vz = quad->vertices[1][2];
    scratch->vertices[2].vz = quad->vertices[2][2];
    scratch->vertices[3].vz = quad->vertices[3][2];

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2], &scratch->vertices[3],
                           (s32 *)&packet->x0, (s32 *)&packet->x1, (s32 *)&packet->x2, (s32 *)&packet->x3,
                           &scratch->depth_cue, &scratch->gte_flag) -
               depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT) {
        if (SPRITE_ON_SCREEN(packet->x0, packet->y0) |
            SPRITE_ON_SCREEN(packet->x1, packet->y1) |
            SPRITE_ON_SCREEN(packet->x2, packet->y2) |
            SPRITE_ON_SCREEN(packet->x3, packet->y3)) {
            render_state->flags &= ~SPRITE_OFFSCREEN;
            prim_code = texture[SPRITE_PART_CODE_OFFSET];
            render_state->color.c.cd = prim_code;
            render_flags = scratch->render_flags;
            if (render_flags & SPRITE_SET_SEMI_TRANS) {
                render_state->color.c.cd = (render_flags & SPRITE_SEMI_TRANS) ? (prim_code | GPU_CODE_SEMI_TRANS)
                                                                              : (prim_code & GPU_CODE_CLEAR_SEMI_TRANS);
            }

            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red0 = quad->colors[0].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red1 = quad->colors[1].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red2 = quad->colors[2].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red3 = quad->colors[3].word;
            setlen(packet, GPU_POLY_G4_LENGTH);
            packet->code = GPU_POLY_G4 | GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode = game_work->draw_buffer->packetCursor;
            game_work->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, GPU_DITHER_ON, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, NULL);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode);
        }
    }

    PopMatrix();
}

/* Draws a shaded quad for each linked effect node using that node's position and appearance. */
static s32 draw_linked_shaded_quads(RadialSparkBody *quad, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;
    for (;;) {
        project_and_queue_shaded_quad(quad, position, sprite, 0);
        node = NODE_HEADER(quad)->chain_next;
        quad = NODE_BODY(node);
        if (node == NULL) break;
        position = node->position;
        sprite = node->sprite;
    }
    return 0;
}

/* Fades four saved vertex colors in proportion to the remaining lifetime and removes the effect at zero. */
static void fade_four_colors_to_black(RadialSparkBody *body) {
    s16 color_index;

    shaded_effect_update_flag = SHADED_PARTS_UPDATED;
    body->remaining--;

    for (color_index = 0; color_index < RADIAL_SPARK_CORNERS; color_index++) {
        body->colors[color_index].c.r =
            (body->original[color_index].c.r * body->remaining) / body->duration;
        body->colors[color_index].c.g =
            (body->original[color_index].c.g * body->remaining) / body->duration;
        body->colors[color_index].c.b =
            (body->original[color_index].c.b * body->remaining) / body->duration;
    }

    if (body->remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates a short-lived shaded effect with random color channels and endpoints around the source radius. */
static void create_randomized_radial_effect(ResolvedItemProjectile *projectile, ObjectPosition *origin,
                                            SpriteFrameState *unused_sprite) {
    s32 elevation;
    s16 planar_radius;
    s32 azimuth;
    s32 random_value;
    ObjectNodeHeader *effect;
    RadialSparkBody *spark;
    SpriteFrameState *sprite;
    ObjectPosition *position;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        spark = NODE_BODY(effect);
        spark->remaining = 10;
        spark->duration = 10;
        random_value = rand_below_clamped_limit(8);
        spark->original[2].word = 0x303030;
        if (random_value & 1) {
            spark->original[2].c.r = RADIAL_SPARK_BRIGHT_LEVEL;
        }
        if (random_value & 2) {
            spark->original[2].c.g = RADIAL_SPARK_BRIGHT_LEVEL;
        }
        if (random_value & 4) {
            spark->original[2].c.b = RADIAL_SPARK_BRIGHT_LEVEL;
        }
        spark->original[0].word = 0;
        spark->original[1].word = 0;
        spark->original[3].word = spark->original[2].word;
        spark->colors[0].word = spark->original[0].word;
        spark->colors[1].word = spark->original[1].word;
        spark->colors[2].word = spark->original[2].word;
        spark->colors[3].word = spark->original[3].word;
        effect->update_callback = fade_four_colors_to_black;
        register_node(effect, draw_linked_shaded_quads);

        sprite = effect->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        elevation = rand() & ANGLE_MASK;
        planar_radius = (projectile->burst_scale * rcos(elevation)) >> 12;
        spark->vertices[0][2] = (projectile->burst_scale * rsin(elevation)) >> 12;
        azimuth = rand() & ANGLE_MASK;
        spark->vertices[0][0] = (planar_radius * rcos(azimuth)) >> 12;
        spark->vertices[0][1] = (planar_radius * rsin(azimuth)) >> 12;

        spark->vertices[1][0] = spark->vertices[0][0] + rand_below_clamped_limit(0x10) - 8;
        spark->vertices[1][1] = spark->vertices[0][1] + rand_below_clamped_limit(0x10) - 8;
        random_value = rand_below_clamped_limit(0x10);
        spark->vertices[3][2] = 0;
        spark->vertices[3][1] = 0;
        spark->vertices[3][0] = 0;
        spark->vertices[2][2] = 0;
        spark->vertices[2][1] = 0;
        spark->vertices[2][0] = 0;
        spark->vertices[1][2] = spark->vertices[0][2] + random_value - 8;

        position = effect->position;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        position->z.w.i = origin->z.w.i;

        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
    }
}

/* Rotates, grows, and shrinks a sprite, updates its visibility flag, and removes it when the countdown
   ends. */
static void spin_scale_and_flicker_sprite(PositionedRenderEffectBody *effect, ObjectPosition *unused_position,
                                          SpriteFrameState *sprite) {
    s32 ticks_left;
    s16 roll;
    u16 flags;
    u16 scale;

    sprite->angle_z += 0x2BC;
    ticks_left = effect->ticks_left;
    shaded_effect_update_flag = SHADED_PARTS_UPDATED;

    if (ticks_left >= 41) {
        scale = sprite->scale_y + 0xC8;
        sprite->scale_x = sprite->scale_y = scale;
    } else {
        if (ticks_left < 21) {
            scale = sprite->scale_y - 0xBE;
            sprite->scale_x = sprite->scale_y = scale;
        }
    }

    roll = rand_below_clamped_limit(3);
    flags = sprite->flags;
    if ((flags & SPRITE_HIDDEN) || roll != 0) {
        sprite->flags = flags & ~SPRITE_HIDDEN;
    } else {
        sprite->flags = flags | SPRITE_HIDDEN;
    }

    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates an initially zero-scale gray effect at the supplied position with copied sprite data and a
   60-step counter. */
static void create_positioned_render_effect(ResolvedItemProjectile *projectile, ObjectPosition *position,
                                            SpriteFrameState *unused_sprite) {
    SpriteFrameState *render_state;
    ObjectNodeHeader *effect;
    PositionedRenderEffectBody *effect_state;
    ObjectPosition *effect_position;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE);
    effect_state = NODE_BODY(effect);
    if (effect != NULL) {
        effect_state->ticks_left = 60;
        effect_state->tick_total = 60;
        effect_state->target = projectile->target;
        effect->update_callback = &spin_scale_and_flicker_sprite;
        register_node(effect, project_sprite_chain);
        render_state = effect->sprite;
        render_state->tpage_abr = BLEND_SUBTRACT;
        render_state->depth_bias = 10;
        render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_position = effect->position;
        effect_position->x.w.i = position->x.w.i;
        effect_position->y.w.i = position->y.w.i;
        effect_position->z.w.i = position->z.w.i;
        render_state = effect->sprite;
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = 0x50;
        render_state->scale_x = render_state->scale_y = 0;
        effect_state->part = positioned_effect_sprite_commands_template;
        render_state->source = &effect_state->part;
    }
}

/* Grows a sprite toward twice normal scale, advances animation every fourth update, and fades it to
   removal. */
static void grow_and_fade_trail_sprite(FadingSpriteEffectBody *effect_body, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite) {
    u16 ticks_left;
    u16 next_ticks;
    s32 fade_level;

    ticks_left = effect_body->ticks_left;
    shaded_effect_update_flag = SHADED_PARTS_UPDATED;
    if (!(ticks_left & 3)) {
        advance_sprite_animation_and_textures(sprite);
    }

    sprite->scale_x += 0x32;
    if (sprite->scale_x >= 0x2001) {
        sprite->scale_x = ONE * 2;
    }

    sprite->scale_y += 0x32;
    if (sprite->scale_y >= 0x2001) {
        sprite->scale_y = ONE * 2;
    }

    next_ticks = effect_body->ticks_left - 1;
    fade_level = ((next_ticks << 16) >> 9) / effect_body->tick_total;
    effect_body->ticks_left = next_ticks;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = fade_level;

    if (effect_body->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect_body);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(effect_body);
    }
}

/* Creates a gray animated sprite at the origin plus a random -16 to 15 units on each axis, with a 14-update
 * lifetime. */
static void create_random_offset_effect(ResolvedItemProjectile *projectile, ObjectPosition *origin,
                                        SpriteFrameState *unused_sprite) {
    SpriteFrameState *render_control;
    SpriteFrameState *render_style;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    FadingSpriteEffectBody *effect_data;
    s32 random_value;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_data = NODE_BODY(effect);
        effect_data->ticks_left = 14;
        effect_data->tick_total = 14;
        effect->update_callback = grow_and_fade_trail_sprite;
        register_node(effect, project_sprite_chain);

        render_control = effect->sprite;
        render_control->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_control->tpage_abr = BLEND_ADD_QUARTER;
        render_control->flags |= SPRITE_FLIP_Y;

        position = effect->position;
        random_value = rand();
        position->x.w.i = origin->x.w.i + ((random_value & 0x1F) - 0x10);
        random_value = rand();
        position->y.w.i = origin->y.w.i + ((random_value & 0x1F) - 0x10);
        random_value = rand();
        position->z.w.i = origin->z.w.i + ((random_value & 0x1F) - 0x10);

        render_style = effect->sprite;
        render_style->scale_x = render_style->scale_y = ONE * 3 / 4;
        render_style->color.c.r = render_style->color.c.g = render_style->color.c.b = COLOR_NEUTRAL_LEVEL;
        render_style->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        render_style->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render_style, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
    }
}

/* Cycle through the seven tints with at least one channel at neutral. */
static __inline__ void cycle_dark_wave_tint(ResolvedItemProjectile *effect,
                                            SpriteFrameState *sprite) {
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = WAVE_DIM;
    effect->color_cycle++;
    if ((effect->color_cycle & WAVE_RGB) == 0) {
        effect->color_cycle++;
    }

    if (effect->color_cycle & WAVE_RED) {
        sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
    }
    if (effect->color_cycle & WAVE_GREEN) {
        sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
    }
    if (effect->color_cycle & WAVE_BLUE) {
        sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
    }
}

static __inline__ void aim_dark_wave(s32 reserved_ticks, const ResolvedItemProjectile *effect,
                                     ObjectPosition *motion, s32 target_x, s32 target_y, s32 target_z) {
    motion->velocity_x.v = (target_x - motion->x.v) / (effect->phase_timer - reserved_ticks);
    motion->velocity_y.v = (target_y - motion->y.v) / (effect->phase_timer - reserved_ticks);
    motion->velocity_z.v = (target_z - motion->z.v) / (effect->phase_timer - reserved_ticks);
}

/* Set the flight time once, then follow the target's current position.
 * Return the number of flight ticks left after the move. */
static __inline__ s16 advance_dark_wave_to_target(ResolvedItemProjectile *effect,
                                                  ObjectPosition *position,
                                                  SpriteFrameState *sprite) {
    const ObjectPosition *target_position = NODE_HEADER(effect->target)->position;
    s32 target_x, target_y, target_z;

    sprite->depth_bias = WAVE_TARGET_DEPTH_BIAS;
    if (effect->phase_timer == 0) {
        /* Discard partial tiles on each axis before adding the distances. */
        s16 tiles = abs(target_position->x.w.i - position->x.w.i) / TILE_SIZE +
                    abs(target_position->y.w.i - position->y.w.i) / TILE_SIZE;

        effect->phase_timer = tiles * WAVE_TICKS_PER_TILE + WAVE_BASE_FLIGHT_TICKS;
    }

    /* Z grows downward. Halve the height offset in whole units before converting to 16.16. */
    target_x = target_position->x.v;
    target_y = target_position->y.v;
    target_z = target_position->z.v -
               WORLD_UNITS(entity_height_offsets[effect->target->creature.species] / 2);

    /* Aim to cover the gap in fewer ticks than remain. For the last four moves,
     * divide by the full countdown. */
    if (effect->phase_timer >= WAVE_FAR_MIN_TICKS) {
        aim_dark_wave(WAVE_FAR_RESERVE, effect, position, target_x, target_y, target_z);
    } else if (effect->phase_timer >= WAVE_MID_MIN_TICKS) {
        aim_dark_wave(WAVE_MID_RESERVE, effect, position, target_x, target_y, target_z);
    } else if (effect->phase_timer >= WAVE_NEAR_MIN_TICKS) {
        aim_dark_wave(WAVE_NEAR_RESERVE, effect, position, target_x, target_y, target_z);
    } else {
        aim_dark_wave(0, effect, position, target_x, target_y, target_z);
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    return --effect->phase_timer;
}

/* The fixed timer keeps the trail active. Return the range left after moving. */
static __inline__ s16 advance_dark_wave_straight(ResolvedItemProjectile *effect,
                                                 ObjectPosition *motion) {
    effect->phase_timer = WAVE_STRAIGHT_TIMER;
    effect->range--;
    motion->x.v += effect->velocity_x;
    motion->y.v += effect->velocity_y;
    motion->z.v += effect->velocity_z;
    return effect->range;
}

static __inline__ void emit_dark_wave_group(enum DarkWaveParticle kind, s16 count,
                                            ResolvedItemProjectile *effect, ObjectPosition *motion,
                                            SpriteFrameState *sprite) {
    s16 i;

    for (i = 0; i < count; i++) {
        if (kind == WAVE_TRAIL_SPRITE) {
            create_random_offset_effect(effect, motion, sprite);
        } else {
            create_randomized_radial_effect(effect, motion, sprite);
        }
    }
}

static __inline__ void add_impact_spark_from(s16 first_tick, ResolvedItemProjectile *effect,
                                             ObjectPosition *motion, SpriteFrameState *sprite) {
    if (effect->phase_timer >= first_tick) {
        create_randomized_radial_effect(effect, motion, sprite);
    }
}

/* Request the flash and audio cue first, then shrink the sprite and expand the spark radius. */
static __inline__ void update_dark_wave_impact(ResolvedItemProjectile *effect,
                                               ObjectPosition *position,
                                               SpriteFrameState *sprite) {
    if (effect->phase_timer == WAVE_FLASH_TICK) {
        create_positioned_render_effect(effect, position, sprite);
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
    }

    if (effect->phase_timer >= WAVE_SHRINK_FROM && sprite->scale_x != 0) {
        s16 reduced_scale = sprite->scale_x - WAVE_SHRINK_STEP;

        sprite->scale_x = reduced_scale < 0 ? 0 : reduced_scale;
        sprite->scale_y = sprite->scale_x;
    }

    if (effect->phase_timer < WAVE_ONE_SPARK_FROM) {
        return;
    }

    /* Grow the radius once even when two or three sparks share it. */
    effect->burst_scale += WAVE_RADIUS_STEP;
    create_randomized_radial_effect(effect, position, sprite);
    add_impact_spark_from(WAVE_TWO_SPARKS_FROM, effect, position, sprite);
    add_impact_spark_from(WAVE_THREE_SPARKS_FROM, effect, position, sprite);
}

/* The pair and triple add to the usual five for totals of seven and eight.
 * The last four sparks use the preceding tick's radius. */
static __inline__ void emit_dark_wave_burst(ResolvedItemProjectile *effect, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    if (effect->phase_timer < WAVE_LAST_SPARK_TICK) {
        effect->burst_scale -= WAVE_RADIUS_STEP;
        emit_dark_wave_group(WAVE_RADIAL_SPARK, 5, effect, position, sprite);
    }
    if (effect->phase_timer == WAVE_EXTRA_PAIR_TICK) {
        emit_dark_wave_group(WAVE_RADIAL_SPARK, 2, effect, position, sprite);
    }
    if (effect->phase_timer == WAVE_EXTRA_TRIPLE_TICK) {
        emit_dark_wave_group(WAVE_RADIAL_SPARK, 3, effect, position, sprite);
    }
    if (effect->phase_timer == WAVE_LAST_SPARK_TICK) {
        emit_dark_wave_group(WAVE_RADIAL_SPARK, 4, effect, position, sprite);
    }
}

/* Signal the controller now. The trail and sparks have their own lifetimes. */
static __inline__ void finish_dark_wave_projectile(ResolvedItemProjectile *effect) {
    effect->controller->complete = 1;
    NODE_MARK_REMOVE(effect);
}

/* Cycle the projectile's colour as it flies to its target and bursts there. Without a target it flies on until its
 * range runs out or it comes over a gap in the floor. */
static void update_item_projectile_and_bursts(ResolvedItemProjectile *effect, ObjectPosition *position,
                                              SpriteFrameState *sprite) {
    /* The spell controller checks this flag while waiting for the last effects. */
    shaded_effect_update_flag = SHADED_PARTS_UPDATED;
    if (effect->phase >= ITEM_PROJECTILE_BEGIN && effect->phase <= ITEM_PROJECTILE_HIT) {
        cycle_dark_wave_tint(effect, sprite);
    }

    /* Keep the tests independent. Launch, arrival and hiding each run the
     * first tick of the next phase immediately. */
    if (effect->phase == ITEM_PROJECTILE_BEGIN &&
        effect->phase_timer++ >= WAVE_LAUNCH_DELAY) {
        u8 table_index = item_projectile_frames[0];

        sprite->frameTable = item_projectile_frames;
        select_sprite_entry(sprite, table_index, 0);
        effect->phase_timer = 0;
        effect->phase++;
        position->z.w.i -= WAVE_LAUNCH_LIFT;
    }

    if (effect->phase == ITEM_PROJECTILE_FLY) {
        /* The terrain check only probes when there is no target. */
        if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i,
                                             position->z.w.i, effect->target) != 0) {
            finish_dark_wave_projectile(effect);
            return;
        }

        if (effect->has_target != 0) {
            if (advance_dark_wave_to_target(effect, position, sprite) == 0) {
                effect->phase = ITEM_PROJECTILE_HIT;
                effect->impact_delay = WAVE_IMPACT_DELAY;
                /* BYTES: The timer is already zero. Omitting this reset drops a store. */
                effect->phase_timer = 0;
                position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
                effect->burst_scale = WAVE_INITIAL_RADIUS;
            }
        } else if (advance_dark_wave_straight(effect, position) <= 0) {
            finish_dark_wave_projectile(effect);
            return;
        }

        /* A targeted shot needs at least five ticks left after the move to leave a trail. */
        if (effect->phase_timer >= WAVE_TRAIL_MIN_TICKS) {
            emit_dark_wave_group(WAVE_TRAIL_SPRITE, WAVE_TRAIL_COUNT, effect, position, sprite);
        }
    }

    if (effect->phase == ITEM_PROJECTILE_HIT) {
        effect->phase_timer++;
        update_dark_wave_impact(effect, position, sprite);

        if (effect->phase_timer >= WAVE_HIDE_TICK) {
            /* Burst tick one requests five more sparks on this same update. */
            effect->phase = ITEM_PROJECTILE_BURST;
            effect->phase_timer = 0;
            sprite->flags |= SPRITE_HIDDEN;
        }
    }

    if (effect->phase == ITEM_PROJECTILE_BURST) {
        effect->phase_timer++;
        emit_dark_wave_burst(effect, position, sprite);

        /* The new sprite follows the target. Sparks originate at the impact point. */
        if (effect->phase_timer == WAVE_ATTACH_TICK) {
            create_attached_effect(effect, position, sprite);
        }
        if (effect->phase_timer >= WAVE_END_TICK) {
            finish_dark_wave_projectile(effect);
            return;
        }
    }

    /* Hiding the projectile does not suspend its animation and texture update. */
    advance_sprite_animation_and_textures(sprite);
}

/* Runs the Dark Wave spell: shoots a copy of the user's sprite, gives the target damage guard as the shot starts and
 * shows a message when it ends. */
void update_dark_wave_spell(ResolvedItemEffect *effect_state, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *owner = effect_state->spell.caster;
    EffectDirectionOffsets directions = resolved_item_direction_table;
    ObjectNodeHeader *owner_header = NODE_HEADER(owner);
    ObjectPosition *owner_position = owner_header->position;
    SpriteFrameState *owner_sprite = owner_header->sprite;
    ObjectNodeHeader *node;
    ResolvedItemProjectile *projectile;
    SpriteFrameState *node_sprite;
    ObjectPosition *node_position;
    SpriteFrameState *tile_sprite;
    s8 *message;
    s8 *cursor;

    switch (effect_state->spell.phase) {
    case RESOLVED_EFFECT_INIT:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        select_record_entry_and_value(sprite, directional_sprite_entries, 0);
        shaded_effect_update_flag = SHADED_PARTS_UPDATED;
        effect_state->direction = FACING_DIRECTION(owner->creature.facing);
        effect_state->spell.phase++;
        /* fallthrough */
    case RESOLVED_EFFECT_FOLLOW_OWNER:
        position->x.w.i = owner_position->x.w.i;
        position->y.w.i = owner_position->y.w.i;
        position->z.w.i = owner_position->z.w.i;
        if (*effect_state->spell.context & ACTION_SPELL_RELEASED) {
            effect_state->frame = 0;
            effect_state->spell.phase++;
        }
        break;
    case RESOLVED_EFFECT_SPAWN_COPY:
        node = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
        if (node != NULL) {
            projectile = NODE_BODY(node);
            projectile->velocity_x = directions.entries[effect_state->direction].x << 16;
            projectile->velocity_y = directions.entries[effect_state->direction].y << 16;
            projectile->phase = ITEM_PROJECTILE_BEGIN;
            projectile->owner = owner;
            projectile->target = owner->creature.target;
            projectile->controller = effect_state;
            projectile->kind = effect_state->spell.variant;
            projectile->direction = effect_state->direction;
            tile_sprite = NODE_HEADER(owner)->sprite;
            effect_state->tile_x = tile_sprite->tile_x + dir_step_x[effect_state->direction];
            effect_state->tile_y = tile_sprite->tile_y + dir_step_y[effect_state->direction];
            if (owner->creature.target != NULL) {
                projectile->target_x = owner->creature.target_tile_x;
                projectile->target_y = owner->creature.target_tile_y;
                projectile->origin_x = tile_sprite->tile_x;
                projectile->origin_y = tile_sprite->tile_y;
                projectile->has_target = 1;
                projectile->phase_timer = 0;
                set_or_clear_actor_status_slot(owner->creature.target, STATUS_DAMAGE_GUARD,
                                               (effect_state->spell.variant >> 2) + 3 + (generate_random_value() & 3));
            } else {
                projectile->range = 0x20;
                projectile->phase_timer = 0;
                projectile->has_target = 0;
            }
            effect_state->complete = 0;
            node_sprite = node->sprite;
            node_sprite->color.c.r = node_sprite->color.c.g = node_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            node_sprite->scale_x = node_sprite->scale_y = ONE;
            *node_sprite = *owner_sprite;
            node_sprite->tpage_abr = BLEND_ADD;
            node_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            node->update_callback = update_item_projectile_and_bursts;
            register_node(node, project_sprite_chain);
            SELECT_VIEW_FRAMES(node_sprite, directional_projectile_frame_indices, owner->creature.facing);
            node_position = node->position;
            node_position->x.v = position->x.v;
            node_position->y.v = position->y.v;
            node_position->z.v = position->z.v;
            effect_state->spawned = node;
            effect_state->motion = node_position;
            effect_state->follow_spawned = DARK_WAVE_TRACK_COPY;
        }
        effect_state->spell.phase++;
        break;
    case RESOLVED_EFFECT_FOLLOW_COPY:
        if (effect_state->follow_spawned == DARK_WAVE_TRACK_COPY) {
            node = effect_state->spawned;
            node_position = effect_state->motion;
            if (node->flags & NODE_REMOVE) {
                effect_state->follow_spawned = DARK_WAVE_DETACHED;
            } else {
                position->x.v = node_position->x.v;
                position->y.v = node_position->y.v;
                position->z.v = node_position->z.v;
            }
        }
        if (effect_state->complete != 0) {
            effect_state->frame = 0;
            effect_state->spell.phase++;
            if (owner->creature.target != NULL) {
                cursor = get_unused_text_buffer();
                message = cursor;
                cursor = append_entity_display_text(owner->creature.target, cursor);
                cursor = expand_text_control_codes(resolved_item_effect_message, cursor);
                clear_byte_and_advance(cursor);
                display_text_with_fullwidth_adjustment(message);
            }
        }
        break;
    case RESOLVED_EFFECT_WAIT_SPRITES:
        effect_state->frame++;
        if (effect_state->frame > 10) {
            effect_state->frame--;
            if (shaded_effect_update_flag == SHADED_PARTS_IDLE) {
                g_dungeon_status.active_actor = NULL;
                NODE_MARK_REMOVE(effect_state);
            } else {
                shaded_effect_update_flag = SHADED_PARTS_IDLE;
            }
        }
        break;
    }
}
