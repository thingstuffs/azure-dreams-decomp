#include "engine/graphics/sprite_list.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect.h"
#include "shared/dungeon_effect_views.h"
#include "slus/imports.h"
#include "slus.h"
#include "sdk/libc.h"
#include "shared/object_node_flags.h"
#include "shared/audio_commands.h"
#include "engine/graphics.h"
/* Shaded particle rendering, scattered sprite motion, and projectile burst and impact effects. */
#include "dungeon/spell/neabreath.h"
#include "dungeon/effect/particle.h"
#include "common.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/object_node.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "sdk/libgpu.h"
#include "dungeon/system.h"
#include "shared/actor_status_flags.h"
#include "dungeon/data.h"

void (*const neabreath_entry)(ProjectileBurstImpactBody *, ObjectPosition *,
                              SpriteFrameState *) = update_neabreath_spell;
const SpriteDirectionSteps textured_particle_direction_offsets = { { { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, -32 }, { 0, -32 }, { 32, -32 } } };

/* textured_effect_update_flag records activity since the last Neabreath cleanup check. */
enum NeabreathActivity {
    NEABREATH_NO_UPDATE = 0, /* Remove the spell if no part reports an update between checks */
    NEABREATH_UPDATED = 1, /* Keep the spell alive until a cleanup check finds no updates */
};

/* Advances the sprite animation and removes the sprite when its countdown runs out. */
void animate_sprite_until_countdown_expires(OffsetPalettedSpriteBody *body, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite) {
    s16 remaining;

    (&textured_effect_update_flag)[0] = NEABREATH_UPDATED;
    remaining = --body->remaining;
    advance_sprite_animation_and_textures(sprite);
    if (body->remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Creates and initializes an object at an offset from the supplied origin. */
void create_offset_paletted_sprite(ProjectileBurstImpactBody *unused_context, ObjectPosition *origin,
                                   SpriteFrameState *unused_sprite, s16 offset_x, s16 offset_y, s16 offset_z) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *object;
    s32 blend_mode;
    s32 entry_index;
    OffsetPalettedSpriteBody *body;
    ObjectPosition *position;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        body->remaining = 1;
        body->unk_04 = 1;
        object->update_callback = &animate_sprite_until_countdown_expires;
        register_node(object, project_sprite_chain);
        blend_mode = BLEND_ADD_QUARTER;
        entry_index = EFFECT_SPRITE_NEABREATH;
        sprite = object->sprite;
        sprite->tpage_abr = blend_mode;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = object->position;
        position->x.w.i = offset_x;
        position->y.w.i = offset_y;
        position->z.w.i = offset_z;
        position->x.w.i += origin->x.w.i;
        position->y.w.i += origin->y.w.i;
        position->z.w.i += origin->z.w.i;
        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, effect_sprite_sources, entry_index);
    }
}

/*
 * Projects linked points and queues brightness-scaled shaded tiles and draw-mode packets for
 * depths below 0x1E0, then saves the packet cursor.
 */
s32 draw_shaded_point_chain(PointRecord *first_point, ObjectPosition *first_position, SpriteFrameState *unused_sprite) {
    PointRecord *point = first_point;
    ObjectPosition *position = first_position;
    GameWork *render_state = &g_game_work;
    GpuContext *render_ctx = g_game_work.draw_buffer;
    void *packet_start;
    SpriteQuadScratch *scratch = SPRITE_SCRATCH;
    PointPacket *tile;
    DR_MODE *draw_mode;
    GpuContext *final_render_ctx;
    s32 draw_page;
    ObjectNodeHeader *next_node;

    packet_start = render_ctx->packetCursor;
    scratch->ordering_table = &render_ctx->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = packet_start;

    for (;;) {
        tile = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = tile + 1;
        scratch->sort_depth = RotTransPers(&scratch->position, &tile->xy,
                                           &scratch->depth_cue, &scratch->gte_flag);

        if (scratch->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
            tile->color.word = point->color;

            tile->color.c.r = tile->color.c.r * point->brightness / 256;

            tile->color.c.g = tile->color.c.g * point->brightness / 256;

            tile->color.c.b = tile->color.c.b * point->brightness / 256;

            setlen(tile, GPU_TILE_1_LENGTH);
            tile->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->sort_depth], tile);

            draw_mode = scratch->packet_cursor;
            scratch->packet_cursor = draw_mode + 1;
            draw_page = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0);
            SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, draw_page, NULL);

            addPrim(&scratch->ordering_table[scratch->sort_depth], draw_mode);
        }

        next_node = NODE_HEADER(point)->chain_next;
        if (next_node != NULL) {
            point = NODE_BODY(next_node);
            position = next_node->position;
            continue;
        }

        break;
    }

    final_render_ctx = render_state->draw_buffer;
    final_render_ctx->packetCursor = scratch->packet_cursor;
    return 0;
}

/* SparkMotionBody.anim_mode selects how the moving sprite steps its animation. */
enum MotionAnimationMode {
    MOTION_ANIMATE_EACH_TICK = 0, /* Advance the animation once every tick */
    MOTION_ANIMATE_MULTIPLE_STEPS = 1, /* Run as many animation steps per tick as the positive period specifies */
    MOTION_ANIMATE_PERIODIC = 2, /* Advance once when the tick counter reaches the period, then reset it */
};

/*
 * Accumulate motion, process the update mode, and mark expired or flagged state.
 *
 * Effect record: the object header precedes it; velocity is added to position every frame.
 */
void move_and_animate_sprite_until_expired(SparkMotionBody *motion, ObjectPosition *position,
                                           SpriteFrameState *sprite) {
    s32 update_count;
    s32 more_updates;

    motion->remaining_ticks--;
    motion->velocity_x += motion->accel_x;
    motion->velocity_y += motion->accel_y;
    motion->velocity_z += motion->accel_z;
    position->x.v += motion->velocity_x;
    position->y.v += motion->velocity_y;
    textured_effect_update_flag = NEABREATH_UPDATED;
    position->z.v += motion->velocity_z;

    switch (motion->anim_mode) {
    case MOTION_ANIMATE_EACH_TICK:
        advance_sprite_animation_and_textures(sprite);
        break;
    case MOTION_ANIMATE_MULTIPLE_STEPS:
        if (motion->anim_count > 0) {
            update_count = 0;
            do {
                advance_sprite_animation_and_textures(sprite);
                update_count++;
                more_updates = update_count < motion->anim_count;
            } while (more_updates);
        }
        break;
    case MOTION_ANIMATE_PERIODIC:
        motion->anim_tick++;
        if (motion->anim_tick >= motion->anim_count) {
            advance_sprite_animation_and_textures(sprite);
            motion->anim_tick = 0;
        }
        break;
    default:
        break;
    }

    if (motion->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(motion);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(motion);
    }
}

/* Drifts along its direction, slower as it dims, and sinks. The terrain is looked up from two units further down, so
 * it can sink through a floor. It dims by 8 a tick and is removed at zero or below. */
void update_scattered_directional_particle(PointRecord *point, ObjectPosition *position) {
    s32 delta_x;
    s32 delta_y;

    textured_effect_update_flag = NEABREATH_UPDATED;
    if (position->z.w.i < sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                        position->z.w.i + 2)) {
        delta_x = ((dir_step_x[point->direction] * point->brightness) << 10) +
                  (rand() & 0xFFFF);
        position->x.v += delta_x;

        delta_y = ((dir_step_y[point->direction] * point->brightness) << 10) +
                  (rand() & 0xFFFF);
        position->y.v += delta_y;
        position->z.v += 0x20000 + (rand() & 0xFFF);
    }

    point->brightness -= 8;
    if (point->brightness <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Spawns an effect under its parent with random offsets of up to 31 per axis. The supplied offsets subtract half the jitter range. */
void spawn_scattered_point_particle(ObjectNodeHeader *parent, s16 direction, s32 point_color, s16 brightness,
                                    s16 offset_x, s16 offset_y, s16 offset_z) {
    u32 color = point_color;
    ObjectNodeHeader *spawned;
    PointRecord *point;
    s32 jitter_x;
    s32 jitter_y;
    s32 jitter_z;
    s16 bias_x;
    s16 bias_y;
    s16 bias_z;
    s16 position_x;
    s16 position_y;
    s16 position_z;
    ObjectPosition *dest_x;
    ObjectPosition *dest_y;
    ObjectPosition *dest_z;

    /* the parent's next slot is the list head the new node links behind */
    spawned = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (spawned != NULL) {
        spawned->update_callback = update_scattered_directional_particle;
        jitter_x = rand() & 0x1F;
        position_x = parent->position->x.w.i;
        dest_x = spawned->position;
        position_x += jitter_x;
        bias_x = offset_x - 16;
        position_x += bias_x;
        dest_x->x.w.i = position_x;

        jitter_y = rand() & 0x1F;
        position_y = parent->position->y.w.i;
        dest_y = spawned->position;
        position_y += jitter_y;
        bias_y = offset_y - 16;
        position_y += bias_y;
        dest_y->y.w.i = position_y;

        jitter_z = rand();
        jitter_z &= 0x1F;
        position_z = parent->position->z.w.i;
        point = NODE_BODY(spawned);
        dest_z = spawned->position;
        position_z += jitter_z;
        bias_z = offset_z - 16;
        position_z += bias_z;
        dest_z->z.w.i = position_z;
        point->direction = direction;
        point->brightness = brightness;
        register_node(spawned, draw_shaded_point_chain);
        point->color = color;
    }
}

/* CyclingOffsetParticleBody.phase selects the horizontal texture cell. */
enum CyclingOffsetPhase {
    CYCLING_OFFSET_LEFT = 0, /* Show the original cell before moving one cell to the right */
    CYCLING_OFFSET_MIDDLE = 1, /* Show the middle cell before advancing to the rightmost cell */
    CYCLING_OFFSET_RIGHT = 2, /* Show the rightmost cell before returning to the original U */
};

/* Cycles three texture cells, moves in z, and removes the sprite when its time ends or it is off screen. */
void cycle_moving_effect_phase(CyclingOffsetParticleBody *object, ObjectPosition *position, SpriteFrameState *sprite) {
    textured_effect_update_flag = NEABREATH_UPDATED;
    object->frames_left--;

    if (++object->phase_ticks >= 2) {
        object->phase_ticks = 0;

        switch (object->phase) {
        case CYCLING_OFFSET_LEFT:
            object->phase = CYCLING_OFFSET_MIDDLE;
            object->part.rect.u0 += 8;
            break;
        case CYCLING_OFFSET_MIDDLE:
            object->phase = CYCLING_OFFSET_RIGHT;
            object->part.rect.u0 += 8;
            break;
        case CYCLING_OFFSET_RIGHT:
            object->phase = CYCLING_OFFSET_LEFT;
            object->part.rect.u0 -= 16;
            break;
        }
    }

    position->z.v += object->velocity_z;

    if (object->frames_left <= 0) {
        NODE_MARK_REMOVE(object);
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(object);
    }
}

/* Creates an effect at an offset from the source and initializes its state and appearance. */
void create_cycling_offset_particle(ObjectNodeHeader *source, s16 offset_x, s16 offset_y, s16 offset_z,
                                    s16 frames_left) {
    SpriteFrameState *render;
    SpritePartTexture *part;
    CyclingOffsetParticleBody *body;
    ObjectNodeHeader *effect;
    ObjectPosition *position;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        body = NODE_BODY(effect);
        body->frames_left = frames_left;
        body->velocity_z = (rand() & 0x1FFFF) + 0x10000;
        effect->update_callback = &cycle_moving_effect_phase;
        register_node(effect, project_sprite_chain);
        render = effect->sprite;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = effect->position;
        position->x.w.i = source->position->x.w.i + offset_x;
        position->y.w.i = source->position->y.w.i + offset_y;
        position->z.w.i = source->position->z.w.i + offset_z;
        render = effect->sprite;
        render->scale_x = render->scale_y = ONE;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        part = &body->part;
        memcpy(part, &cycling_offset_particle_sprite_source, sizeof(*part));
        render->source = part;
    }
}

/* Grows the sprite while its timer is below 40 and removes it at 120 or when off screen. */
void grow_timed_sprite_effect(TimedSpriteImpactBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 timer;

    timer = body->timer + 2;
    textured_effect_update_flag = NEABREATH_UPDATED;
    body->timer = timer;
    if (timer < 40) {
        sprite->scale_x = timer * 204;
        sprite->scale_y = body->timer * 204;
    }
    if (body->timer >= 120) {
        NODE_MARK_REMOVE(body);
    }
    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(body);
    }
}

/* spell.phase of the spell with the burst. */
enum TexturedBurstSpellPhase {
    TEXTURED_BURST_BEGIN = 0,
    TEXTURED_BURST_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    TEXTURED_BURST_FLY = 2, /* fly to the target; at a wall or without a target go to the end */
    TEXTURED_BURST_TINT_TARGET = 3, /* turn the target blue: its red and green fall, its blue rises */
    TEXTURED_BURST_GROW = 4, /* let the burst grow */
    TEXTURED_BURST_HIT = 5, /* throw two particles a tick while the count runs down, then do the damage */
    TEXTURED_BURST_WAIT = 6, /* wait about 31 ticks: phase_ticks goes up twice a tick here */
    TEXTURED_BURST_FINISH = 8, /* wait until no part was updated, then remove */
};

/* The sides of the impact, particle_index in update_neabreath_spell. */
enum NeabreathSide {
    /* Offset the burst sprite eight units along positive Y and give it a depth bias of seven */
    NEABREATH_SIDE_POSITIVE_Y = 0,
    NEABREATH_SIDE_NEGATIVE_X = 1, /* Offset the sprite along negative X and use positive depth bias */
    /* Offset the burst sprite eight units along positive X and give it a depth bias of seven */
    NEABREATH_SIDE_POSITIVE_X = 2,
    NEABREATH_SIDE_NEGATIVE_Y = 3, /* Offset the sprite along negative Y and use negative depth bias */
};

/* The steps of ProjectileBurstImpactBody.impact_step. */
enum NeabreathImpactStep {
    /* Each update adds two during tint and growth or subtracts two during the hit countdown */
    NEABREATH_IMPACT_STEP = 2,
    NEABREATH_TINT_LIMIT = 0x24, /* At 36 the target stops turning blue and the counter resets for burst growth */
    NEABREATH_HIT_COUNTDOWN = 40, /* The hit countdown starts at 40 and drops by two for 20 updates before damage */
    NEABREATH_GROWTH_LIMIT = 61, /* Growth ends when the counter first passes 60 and the hit countdown begins */
};

/* ProjectileBurstImpactBody.render_flags tracks Neabreath sprite registration. */
#define NEABREATH_DRAW_REGISTERED 4 /* Register the projectile once with quarter additive blending */

/* Updates a projectile effect through travel, impact, particles, and cleanup. */
void update_neabreath_spell(ProjectileBurstImpactBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR offset;
    SpriteDirectionSteps velocity_table;
    ActorRecord *source;
    SpriteFrameState *caster_or_target_sprite;
    ObjectNodeHeader *impact;
    s32 index_or_side;
    ObjectNodeHeader *caster_node;
    ObjectPosition *node_position;
    SpriteFrameState *source_sprite;
    SpriteFrameState *particle_sprite;
    ActorRecord *target;

    source = effect->spell.caster;
    velocity_table = textured_particle_direction_offsets;
    caster_node = NODE_HEADER(source);
    node_position = caster_node->position;
    effect->phase_ticks++;

    switch (effect->spell.phase) {
    case TEXTURED_BURST_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_OWN_CLUT;
        effect->animation_tick = 0;
        select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_NEABREATH);
        textured_effect_update_flag = NEABREATH_UPDATED;
        effect->direction_index = FACING_DIRECTION(source->creature.facing);
        effect->spell.phase++;

    /* fallthrough */
    case TEXTURED_BURST_AT_CASTER:
        source_sprite = caster_node->sprite;
        if ((get_sprite_attachment_vector(source_sprite->source, source_sprite, &offset, 0) != NULL) ||
            (caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i = node_position->x.w.i;
            position->y.w.i = node_position->y.w.i;
            position->z.w.i = node_position->z.w.i;

            if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
                position->x.w.i += offset.vx;
                position->y.w.i += offset.vy;
                position->z.w.i += offset.vz;
            } else {
                position->z.w.i -= 64;
            }

            if (*effect->spell.context & ACTION_SPELL_RELEASED) {
                if (!(effect->render_flags & NEABREATH_DRAW_REGISTERED)) {
                    register_node(NODE_HEADER(effect), project_sprite_chain);
                    sprite->tpage_abr = BLEND_ADD_QUARTER;
                    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    effect->render_flags |= NEABREATH_DRAW_REGISTERED;
                }

                target = source->creature.target;
                if (target != NULL) {
                    effect->target_height = target->creature.ground_height;
                    caster_or_target_sprite = NODE_HEADER(source)->sprite;
                    effect->next_tile_x = caster_or_target_sprite->tile_x + dir_step_x[effect->direction_index];
                    effect->next_tile_y = caster_or_target_sprite->tile_y + dir_step_y[effect->direction_index];
                    effect->steps_left = abs(source->creature.target_tile_x != caster_or_target_sprite->tile_x
                                                 ? source->creature.target_tile_x - caster_or_target_sprite->tile_x
                                                 : source->creature.target_tile_y - caster_or_target_sprite->tile_y) *
                                             2 -
                                         1;
                } else {
                    u16 ground_height;
                    ground_height = source->creature.ground_height;
                    effect->steps_left = 8;
                    effect->target_height = ground_height - 80;
                }

                position->velocity_x.v = velocity_table.entries[effect->direction_index].x << 16;
                position->velocity_y.v = velocity_table.entries[effect->direction_index].y << 16;
                position->velocity_z.v =
                    ((effect->target_height << 16) - position->z.v) /
                    effect->steps_left;
                effect->phase_ticks = 0;
                effect->spell.phase++;
                break;
            }
        }
        break;

    case TEXTURED_BURST_FLY: {
        ObjectPosition *target_position;

        if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i,
                                             position->z.w.i, source->creature.target) != 0) {
            effect->spell.phase = TEXTURED_BURST_FINISH;
            effect->phase_ticks = 0;
            sprite->flags |= SPRITE_HIDDEN;
            break;
        }

        for (index_or_side = 0; index_or_side < 4; index_or_side++) {
            spawn_scattered_point_particle(NODE_HEADER(effect), effect->direction_index, 0xF04040,
                                           (rand() & 0xFF) | 0x80, 0, 0, 0);
        }

        effect->steps_left--;
        if (effect->steps_left <= 0) {
            unlink_node(NODE_HEADER(effect));
            if (source->creature.target != NULL) {
                effect->impact_step = 0;
                effect->spell.phase++;
                target_position = NODE_HEADER(source->creature.target)->position;
                position->x.w.i = target_position->x.w.i;
                position->y.w.i = target_position->y.w.i;
                position->z.w.i = effect->target_height;
                source->creature.target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
                caster_or_target_sprite = NODE_HEADER(source->creature.target)->sprite;
                caster_or_target_sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
                caster_or_target_sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
                caster_or_target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                start_camera_shake(4, 8);
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);

                impact = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                if (impact != NULL) {
                    impact->update_callback = grow_timed_sprite_effect;
                    register_node(impact, draw_linked_sprites_clipped);
                    particle_sprite = impact->sprite;
                    particle_sprite->tpage_abr = 0;
                    particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    node_position = impact->position;
                    node_position->x.w.i = position->x.w.i;
                    node_position->y.w.i = position->y.w.i;
                    node_position->z.v = position->z.v;
                    particle_sprite = impact->sprite;
                    particle_sprite->source = projectile_impact_sprite_source;
                    particle_sprite->color.c.r = particle_sprite->color.c.g = particle_sprite->color.c.b =
                        COLOR_NEUTRAL_LEVEL;
                    particle_sprite->scale_x = particle_sprite->scale_y = 1;
                    particle_sprite->flags ^= (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                    node_position->z.w.i = source->creature.target->creature.ground_height;
                }
                position->z.w.i = source->creature.target->creature.ground_height;
            } else {
                effect->spell.phase = TEXTURED_BURST_FINISH;
                effect->phase_ticks = 0;
                sprite->color.c.b = 0;
                sprite->color.c.g = 0;
                sprite->color.c.r = 0;
            }
            break;
        }
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;

        create_offset_paletted_sprite(effect, position, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                      (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, position, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                      (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, position, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                      (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, position, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                      (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, position, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                      (rand() & 0xF) - 8);
        create_offset_paletted_sprite(effect, position, sprite, (rand() & 0xF) - 8, (rand() & 0xF) - 8,
                                      (rand() & 0xF) - 8);
        break;
    }

    case TEXTURED_BURST_TINT_TARGET:
        effect->impact_step += NEABREATH_IMPACT_STEP;
        caster_or_target_sprite = NODE_HEADER(source->creature.target)->sprite;
        caster_or_target_sprite->color.c.b = effect->impact_step * 3 - 0x70;
        caster_or_target_sprite->color.c.g = 0x70 - effect->impact_step * 3;
        caster_or_target_sprite->color.c.r = 0x70 - effect->impact_step * 3;
        if (effect->impact_step >= NEABREATH_TINT_LIMIT) {
            effect->impact_step = 0;
            effect->phase_ticks = 0;
            effect->spell.phase++;
            break;
        }
        break;

    case TEXTURED_BURST_GROW:
        for (index_or_side = 0; index_or_side < 2; index_or_side++) {
            create_cycling_offset_particle(NODE_HEADER(effect), (rand() & 0x3F) - 0x20, (rand() & 0x3F) - 0x20,
                                           -(effect->impact_step * 2) + 16, 30);
        }

        index_or_side = effect->impact_step & 3;
        impact = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (impact != NULL) {
            SparkMotionBody *particle = NODE_BODY(impact);

            particle->remaining_ticks = 30;
            impact->update_callback = move_and_animate_sprite_until_expired;
            register_node(impact, project_sprite_chain);
            particle_sprite = impact->sprite;
            particle_sprite->tpage_abr = 0;
            particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            node_position = impact->position;
            node_position->x.w.i = position->x.w.i + ((rand() & 0xF) - 8);
            node_position->y.w.i = position->y.w.i + ((rand() & 0xF) - 8);
            if (rand() & 1) {
                particle_sprite->flags |= SPRITE_FLIP_X;
            }

            switch (index_or_side) {
            case NEABREATH_SIDE_POSITIVE_Y:
                node_position->y.w.i = position->y.w.i + 8;
                particle_sprite->depth_bias = 7;
                break;
            case NEABREATH_SIDE_NEGATIVE_X:
                node_position->x.w.i = position->x.w.i - 8;
                particle_sprite->depth_bias = 7;
                break;
            case NEABREATH_SIDE_POSITIVE_X:
                node_position->x.w.i = position->x.w.i + 8;
                particle_sprite->depth_bias = 7;
                break;
            case NEABREATH_SIDE_NEGATIVE_Y:
                node_position->y.w.i = position->y.w.i - 8;
                particle_sprite->depth_bias = -7;
                break;
            }

            node_position->z.v = position->z.v;

            particle_sprite = impact->sprite;
            particle_sprite->scale_x = effect->impact_step * 0xAA;
            particle_sprite->scale_y = effect->impact_step * 0xCC;
            particle_sprite->color.c.r = particle_sprite->color.c.g = particle_sprite->color.c.b =
                COLOR_NEUTRAL_LEVEL;
            select_record_entry_and_value(particle_sprite, countdown_sprite_entries, 0);
        }

        effect->impact_step += NEABREATH_IMPACT_STEP;
        if (effect->impact_step >= NEABREATH_GROWTH_LIMIT) {
            effect->impact_step = NEABREATH_HIT_COUNTDOWN;
            effect->spell.phase++;
            break;
        }
        break;

    case TEXTURED_BURST_HIT:
        for (index_or_side = 0; index_or_side < 2; index_or_side++) {
            create_cycling_offset_particle(NODE_HEADER(effect), (rand() & 0x3F) - 0x20, (rand() & 0x3F) - 0x20,
                                           -0x20 - (rand() & 0x3F), 30);
        }

        effect->impact_step -= NEABREATH_IMPACT_STEP;
        if (effect->impact_step <= 0) {
            effect->impact_step = 0;
            effect->phase_ticks = 0;
            effect->spell.phase++;
            source->creature.target->creature.state_flags ^= ACTOR_NO_STATUS_TINT;
            caster_or_target_sprite = NODE_HEADER(source->creature.target)->sprite;
            caster_or_target_sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
            caster_or_target_sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
            caster_or_target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            apply_attack_power_and_element_effects(source->creature.target, 0x10, effect->spell.variant,
                                                   ACTOR_ELEMENT_WATER, effect->direction_index << DIRECTION_SHIFT,
                                                   source, 2);
        }
        break;

    case TEXTURED_BURST_WAIT:
        effect->phase_ticks++;
        if (effect->phase_ticks >= 61) {
            effect->spell.phase = TEXTURED_BURST_FINISH;
            effect->phase_ticks = 30;
        }
        break;

    case TEXTURED_BURST_FINISH:
        effect->phase_ticks++;
        if (effect->phase_ticks >= 31) {
            effect->phase_ticks--;
            if (textured_effect_update_flag == NEABREATH_NO_UPDATE) {
                g_dungeon_status.active_actor = NULL;
                NODE_HEADER(effect)->flags |= NODE_REMOVE;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            } else {
                textured_effect_update_flag = NEABREATH_NO_UPDATE;
            }
        }
        break;
    }

    advance_sprite_animation_and_textures(sprite);
    if (effect->animation_tick++ >= 5) {
        select_record_entry_and_value(sprite, effect_sprite_sources, EFFECT_SPRITE_NEABREATH);
        effect->animation_tick = 0;
    }
}
