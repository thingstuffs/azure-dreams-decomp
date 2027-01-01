/* LoGrave sends spinning sprites ahead, lifts and drops the target, then creates two bursts of yellow sprites. */
#include "dungeon/level/tile_flags.h"
#include "engine/graphics/sprite_list.h"
#include "engine/node/registration.h"
#include "slus.h"
#include "shared/entity.h"
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "dungeon/spell/lograve.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/motion.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/system.h"
#include "dungeon/effect.h"

enum {
    ROTATING_LIFT_TRAVEL = 0,
    ROTATING_LIFT_WAIT = 1,
    ROTATING_LIFT_RISE = 2,
    ROTATING_LIFT_REMOVE = 3
};

#define ADVANCE_LIFT_ON_CUE(effect) { \
    if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) == SOUND_STATUS_PLAYING) { \
        (effect)->spell.phase++; \
        (effect)->timer = 0; \
    } \
}

#define SET_LIFT_TRAVEL_FRAMES(effect, delta, axis) { \
    (effect)->travel_frames = (delta).vx; \
    for (axis = 1; axis < 3; axis++) { \
        if ((&(delta).vx)[axis] > (effect)->travel_frames) { \
            (effect)->travel_frames = (&(delta).vx)[axis]; \
        } \
    } \
    (effect)->travel_frames >>= 4; \
    if ((effect)->travel_frames == 0) { \
        (effect)->travel_frames = 1; \
    } \
}

/* Moves an animated sprite outward along its saved angle with a fixed vertical step and removes it
   when animation ends. */
void move_sprite_in_radial_direction(RandomizedSourceEffectBody *motion, ObjectPosition *position,
                                     SpriteFrameState *sprite) {
    s32 y_step_scaled;
    motion->parent->child_updates++;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(motion);
    }
    position->x.w.i += ((rsin(motion->heading) >> 4) * motion->radial_step) >> 8;
    y_step_scaled = (rcos(motion->heading) >> 4) * motion->radial_step;
    position->z.w.i -= 4;
    position->y.w.i += y_step_scaled >> 8;
}

/* Creates a yellow sprite with a random radial angle, copied source motion, and an overridden height. */
void *create_random_heading_sprite_at_target(TargetLiftSpellBody *parent) {
    s32 random_value;
    ObjectPosition *object_block;
    RandomizedSourceEffectBody *body;
    SpriteFrameState *render_data;
    ObjectNodeHeader *object;
    ObjectPosition *source_block;
    void *result;
    u16 ground_height;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        body = NODE_BODY(object);
        object->update_callback = D_80024048;
        body->parent = parent;
        body->unk_04 = 0;
        body->unk_06 = 6;
        random_value = rand();
        body->heading = random_value % ANGLE_FULL_TURN;
        body->radial_step = 0x10;
        render_data = object->sprite;
        render_data->color.c.r = render_data->color.c.g = COLOR_NEUTRAL_LEVEL;
        render_data->color.c.b = 0;
        render_data->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        render_data->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_data->tpage_abr |= BLEND_ADD;
        render_data->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(render_data, homing_particle_sprite_entries, 0);
        render_data->scale_x = render_data->scale_y = ONE;
        register_node(object, project_sprite_chain);
        object_block = object->position;
        source_block = parent->target_position;
        *object_block = *source_block;
        ground_height = parent->target_ground_height;
        result = object;
        object_block->z.w.i = ground_height;
        return result;
    }
    result = NULL;
    return result;
}

/* Rotates a sprite through timed movement, a pause, and accelerating vertical motion before removal. */
void update_scaled_rotating_effect(ScaledRotatingEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 state;
    u16 state_unsigned;
    s32 timer;
    u16 old_timer;
    s32 move_timer;
    s32 move_duration;
    s32 signed_timer;
    s32 wait_duration;
    s32 waiting;
    s32 x_position;
    s32 x_velocity;
    s32 y_velocity;
    s32 z_velocity;
    u16 previous_angle_z;

    body->parent->child_updates++;
    previous_angle_z = sprite->angle_z;
    sprite->angle_z += 0x300;
    old_timer = body->timer;
    state = body->phase;
    state_unsigned = body->phase;
    timer = old_timer + 1;
    body->timer = timer;

    switch (state) {
    case ROTATING_LIFT_TRAVEL:
        x_position = position->x.v;
        x_velocity = position->velocity_x.v;
        y_velocity = position->velocity_y.v;
        z_velocity = position->velocity_z.v;
        position->x.v = x_position + x_velocity;
        position->y.v += y_velocity;
        position->z.v += z_velocity;
        move_timer = body->timer;
        move_duration = body->move_frames;
        if (move_timer < move_duration)
            return;
        body->timer = 0;
        body->phase++;
        return;

    case ROTATING_LIFT_WAIT:
        signed_timer = timer << 16;
        wait_duration = body->wait_frames;
        signed_timer >>= 16;
        waiting = signed_timer < wait_duration;
        if (waiting != 0) {
            return;
        }
        body->phase = state_unsigned + 1;
        body->timer = 0;
        return;

    case ROTATING_LIFT_RISE:
        position->z.v -= timer << 16;
        if (body->timer < 24) {
            return;
        }
        body->timer = 0;
        body->phase++;
        return;

    case ROTATING_LIFT_REMOVE:
        NODE_MARK_REMOVE(body);

        return;
    default:
        return;
    }
}

/* Creates a rotating sprite with size and timing from the source, copies its motion, and adjusts
   vertical velocity. */
void *create_scaled_rotating_effect(TargetLiftSpellBody *parent, ObjectPosition *parent_position) {
    s16 move_frames;
    s32 size_fixed;
    s32 variant_random;
    s32 velocity_z;
    SpriteFrameState *render;
    ScaledRotatingEffectBody *body;
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        ObjectPosition *transform;

        body = NODE_BODY(object);
        object->update_callback = &update_scaled_rotating_effect;
        body->parent = parent;
        body->phase = 0;
        body->timer = 0;
        variant_random = rand();
        body->unk_12 = variant_random % 7;
        body->move_frames = parent->travel_frames;
        body->wait_frames = 28 - parent->timer;
        render = object->sprite;
        render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
        render->source = &scaled_rotating_effect_commands;
        render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render->tpage_abr |= BLEND_ADD_QUARTER;
        render->angle_z = rand() % ANGLE_FULL_TURN;
        size_fixed = parent->timer << 8;
        render->scale_x = render->scale_y = size_fixed;
        register_node(object, draw_linked_sprites_clipped);

        transform = object->position;
        *transform = *parent_position;
        move_frames = body->move_frames;
        velocity_z = ((transform->velocity_z.v * move_frames) - (parent->timer << 19)) / move_frames;
        transform->velocity_z.v = velocity_z;
        return object;
    }
    return NULL;
}

/* spell.phase of the spell that lifts its target and lets it drop. The _ASTRAY ones do the same without a target. */
enum TargetLiftSpellPhase {
    TARGET_LIFT_BEGIN = 0,
    TARGET_LIFT_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    TARGET_LIFT_LAUNCH = 2, /* create an effect a tick for 15 ticks */
    TARGET_LIFT_FLY = 3, /* fly to the target */
    TARGET_LIFT_WAIT_CUE = 4, /* wait for the CD cue */
    TARGET_LIFT_PAUSE = 5, /* wait seven ticks */
    TARGET_LIFT_LIFT = 6, /* lift the target for 28 ticks */
    TARGET_LIFT_DROP = 7, /* drop it to the ground, then shake the view and throw parts */
    TARGET_LIFT_IMPACT = 8, /* throw parts on the second tick, go on after twelve ticks */
    TARGET_LIFT_HIT = 9, /* wait four ticks, then let the target go and do the damage */
    TARGET_LIFT_WAIT_PARTS = 10, /* wait until no part is left, then remove */
    TARGET_LIFT_LAUNCH_ASTRAY = 11, /* create an effect a tick for 15 ticks */
    TARGET_LIFT_FLY_ASTRAY = 12, /* fly up to eight tiles ahead */
    TARGET_LIFT_WAIT_CUE_ASTRAY = 13, /* wait for the CD cue */
    TARGET_LIFT_PAUSE_ASTRAY = 14, /* wait seven ticks */
    TARGET_LIFT_HOLD_ASTRAY = 15, /* wait 28 ticks, then go to the end */
};

/* Moves an effect to its target, spins and lifts the target, restores its pose, and applies the attack. */
void update_lograve_spell(TargetLiftSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *actor;
    ActorRecord *target;
    enum { DELTA_OFFSET = sizeof(ObjectPosition) / sizeof(s16) };
    ObjectNodeHeader *actor_node;
    ObjectPosition *destination;
    SpriteFrameState *actor_sprite;
    ObjectPosition *origin_pos;
    s32 index;

    s32 x_base;
    s32 y_base;
    ReachableTileWork flight_work;
    u16 last_tile_y;
    s16 final_floor;

    actor = effect->spell.caster;
    effect->timer++;
    switch (effect->spell.phase) {
    case TARGET_LIFT_BEGIN:
        effect->timer = 0;
        effect->spell.phase++;
        effect->direction = FACING_DIRECTION(actor->creature.facing);
        sprite->color.word = COLOR_NEUTRAL;
    /* fallthrough */
    case TARGET_LIFT_AT_CASTER:
        actor_node = NODE_HEADER(actor);
        if (get_sprite_attachment_offset(actor_node->sprite->source, actor_node->sprite,
                                         &flight_work.offset, 0) == NULL) {
            if ((actor_node->sprite->flags & SPRITE_OFFSCREEN) == 0) {
                break;
            }
        }
        origin_pos = actor_node->position;
        position->x.w.i = origin_pos->x.w.i;
        position->y.w.i = origin_pos->y.w.i;
        position->z.w.i = origin_pos->z.w.i;

        if ((actor_node->sprite->flags & SPRITE_OFFSCREEN) == 0) {
            position->x.w.i += flight_work.offset.vx;
            position->y.w.i += flight_work.offset.vy;
            position->z.w.i += flight_work.offset.vz;
        } else {
            position->z.w.i -= 64;
        }
        if ((*effect->spell.context & ACTION_SPELL_RELEASED) == 0) {
            break;
        }
        if (actor->creature.target != NULL) {
            destination = NODE_HEADER(actor->creature.target)->position;
            effect->target_position = destination;
            effect->target = actor->creature.target;
            effect->target_sprite =
                NODE_HEADER(actor->creature.target)->sprite;
            effect->target_ground_height = effect->target->creature.ground_height;
            effect->saved_facing = effect->target->creature.facing;

            flight_work.offset.vx = abs(destination->x.w.i - position->x.w.i);
            flight_work.offset.vy = abs(destination->y.w.i - position->y.w.i);
            flight_work.offset.vz = abs(actor->creature.target->creature.ground_height - position->z.w.i);
            SET_LIFT_TRAVEL_FRAMES(effect, flight_work.offset, index);
            position->velocity_x.v =
                (destination->x.v - position->x.v) / effect->travel_frames;
            position->velocity_y.v =
                (destination->y.v - position->y.v) / effect->travel_frames;
            position->velocity_z.v =
                ((actor->creature.target->creature.ground_height << 16) - position->z.v) / effect->travel_frames;
            effect->spell.phase++;
        } else {
            s16 tile_x;
            s32 tile_y;
            u16 last_tile_x;
            s32 floor_x;
            s32 floor_y;
            s32 signed_tile_y;
            s32 x_adjust;
            s32 y_adjust;

            index = 0;
            actor_sprite = actor_node->sprite;

            tile_y = actor_sprite->tile_y;
            tile_x = actor_sprite->tile_x;
            last_tile_y = tile_y;
            last_tile_x = tile_x;
            do {
                signed_tile_y = (s16)tile_y;
                if (is_next_tile_blocked_or_without_floor(tile_origin(tile_x), tile_origin(signed_tile_y),
                                                          actor->creature.ground_height,
                                                          effect->direction << DIRECTION_SHIFT) == 0) {
                    s16 floor =
                        sample_terrain_surface_height(tile_center(tile_x + dir_step_x[effect->direction]),
                                                      tile_center(signed_tile_y + dir_step_y[effect->direction]),
                                                      actor->creature.ground_height - HEIGHT_STEP);
                    if ((floor <= TERRAIN_NO_FLOOR) && ((s16)(floor - actor->creature.ground_height) >=
                                                        -SPELL_ASTRAY_MAX_RISE)) {
                        u16 next_tile_x;
                        s32 next_tile_y;

                        index++;
                        next_tile_x = tile_x + dir_step_x[effect->direction];
                        tile_x = next_tile_x;
                        next_tile_y = tile_y + (u16)dir_step_y[effect->direction];
                        last_tile_y = next_tile_y;
                        tile_y = next_tile_y;
                        last_tile_x = next_tile_x;
                        continue;
                    }
                }
                break;
            } while (index < SPELL_ASTRAY_TILE_LIMIT);

            destination = &flight_work.destination;
            x_base = (last_tile_x << 16) >> 10;
            floor_x = (x_base + TILE_SIZE / 2);
            floor_x &= HALF_TILE_COORD_MASK;

            y_base = last_tile_y << 16;
            y_base >>= 10;
            floor_y = y_base + TILE_SIZE / 2;
            x_adjust = dir_step_x[effect->direction];
            destination->x.w.i = x_base + ((x_adjust + 1) << 5);
            y_adjust = dir_step_y[effect->direction];
            floor_y &= HALF_TILE_COORD_MASK;
            destination->y.w.i = y_base + ((y_adjust + 1) << 5);
            final_floor = sample_terrain_surface_height(floor_x, floor_y, TERRAIN_FROM_TOP);

            destination->z.w.i = final_floor;
            flight_work.offset.vx = abs(destination->x.w.i - position->x.w.i);
            flight_work.offset.vy = abs(destination->y.w.i - position->y.w.i);
            flight_work.offset.vz = abs(final_floor - position->z.w.i);
            SET_LIFT_TRAVEL_FRAMES(effect, flight_work.offset, index);
            position->velocity_x.v =
                (destination->x.v - position->x.v) / effect->travel_frames;
            position->velocity_y.v =
                (destination->y.v - position->y.v) / effect->travel_frames;
            position->velocity_z.v =
                (destination->z.v - position->z.v) / effect->travel_frames;

            effect->spell.phase = TARGET_LIFT_LAUNCH_ASTRAY;
        }
        effect->timer = 0;

        create_scaled_rotating_effect(effect, position);
        break;

    case TARGET_LIFT_FLY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (effect->timer < effect->travel_frames) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        drain_audio_commands_and_service_channels();
        target = effect->target;

        effect->added_motion_held = 0;
        if ((target->creature.property_flags & ACTOR_MOTION_HELD) == 0) {
            target->creature.property_flags |= ACTOR_MOTION_HELD;
            effect->added_motion_held = 1;
        }
        effect->spell.phase++;
        effect->timer = 0;
        break;

    case TARGET_LIFT_WAIT_CUE:
        ADVANCE_LIFT_ON_CUE(effect);
        break;

    case TARGET_LIFT_LIFT:
        effect->target_position->z.w.i -= effect->timer;
        effect->target->creature.facing += ANGLE_STEP;
        if (effect->timer >= 28) {
            effect->target_sprite->angle_z += ANGLE_HALF_TURN;
            effect->spell.phase++;
            effect->timer = 0;
            break;
        }
        break;

    case TARGET_LIFT_DROP:
        effect->target_position->z.w.i += effect->timer * 4;
        effect->target->creature.facing += ANGLE_STEP;

        if (effect->target_position->z.w.i >=
            effect->target_ground_height - entity_height_offsets[effect->target->creature.species]) {
            effect->target_position->z.w.i =
                effect->target_ground_height - entity_height_offsets[effect->target->creature.species];
            start_camera_shake(8, 16);
            for (index = 0; index < 8; index++) {
                create_random_heading_sprite_at_target(effect);
            }
            effect->spell.phase++;
            effect->timer = 0;
            break;
        }
        break;

    case TARGET_LIFT_IMPACT:
        effect->target->creature.facing += ANGLE_STEP;
        if (effect->timer == 2) {
            for (index = 0; index < 8; index++) {
                create_random_heading_sprite_at_target(effect);
            }
        }
        if (effect->timer < 12) {
            break;
        }
        effect->spell.phase++;
        effect->timer = 0;
        break;

    case TARGET_LIFT_HIT:
        if (effect->timer < 4) {
            break;
        }
        effect->target_position->z.v = effect->saved_z;
        effect->target->creature.facing = effect->saved_facing;
        if (effect->added_motion_held != 0) {
            effect->target->creature.property_flags &= ~ACTOR_MOTION_HELD;
        }
        effect->target_sprite->angle_z -= ANGLE_HALF_TURN;
        apply_attack_power_and_element_effects(actor->creature.target, 24, effect->spell.variant, ACTOR_ELEMENT_WIND,
                                               (effect->direction << DIRECTION_SHIFT), actor, 1);
        effect->spell.phase++;
        effect->timer = 0;
        break;

    case TARGET_LIFT_WAIT_PARTS:
        if (effect->child_updates != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(effect);
        break;

    case TARGET_LIFT_LAUNCH:
    case TARGET_LIFT_LAUNCH_ASTRAY:
        create_scaled_rotating_effect(effect, position);
        if (effect->timer < 15) {
            break;
        }
        effect->saved_z = effect->target_position->z.v;
        effect->spell.phase++;
        effect->timer = 0;
        break;

    case TARGET_LIFT_FLY_ASTRAY:
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (effect->timer < effect->travel_frames) {
            break;
        }
        play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        drain_audio_commands_and_service_channels();
        effect->spell.phase++;
        effect->timer = 0;
        break;

    case TARGET_LIFT_WAIT_CUE_ASTRAY:
        ADVANCE_LIFT_ON_CUE(effect);
        break;

    case TARGET_LIFT_PAUSE:
    case TARGET_LIFT_PAUSE_ASTRAY:
        if (effect->timer < 7) {
            break;
        }

        effect->spell.phase++;
        effect->timer = 0;
        break;

    case TARGET_LIFT_HOLD_ASTRAY:
        if (effect->timer >= 28) {
            play_sound_if_enabled(AUDIO_STOP_CD);
            effect->spell.phase = TARGET_LIFT_WAIT_PARTS;
            effect->timer = 0;
        }
        break;
    }

    effect->child_updates = 0;
}
