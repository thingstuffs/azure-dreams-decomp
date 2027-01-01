#include "shared/vector.h"
#include "engine/scene.h"

struct ObjectPosition;
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/golem.h"
#include "shared/object_flags.h"
#include "shared/dir_step.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/effect/camera_follow.h"
#include "shared/direction.h"
#include "dungeon/level/movement_limits.h"

typedef struct LocalWork {
    ObjectPosition base;
    SVECTOR offset;
} LocalWork;

/*
 * Moves a line effect to a tile or actor, applies damage at an actor target, then draws its
 * accelerating return.
 */
void update_golem_punch_line_and_damage(RandomizedOffsetObjectBody *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    SpriteFrameState *owner_sprite;
    LocalWork line_geometry;

    effect->phase_ticks++;
    advance_sprite_animation_and_textures(sprite);

    line_geometry.base = *effect->owner_position;
    line_geometry.offset.vx = line_geometry.offset.vy = line_geometry.offset.vz = 0;
    owner_sprite = effect->owner_sprite;
    if ((owner_sprite->flags & ~SPRITE_ANIM_DONE) == 0 &&
        get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &line_geometry.offset,
                                     GOLEM_LINE_ATTACHMENT) != NULL) {
        line_geometry.base.x.w.i += line_geometry.offset.vx;
        line_geometry.base.y.w.i += line_geometry.offset.vy;
        line_geometry.base.z.w.i += line_geometry.offset.vz;
        effect->attach_offset_x = line_geometry.offset.vx;
        effect->attach_offset_y = line_geometry.offset.vy;
        effect->attach_offset_z = line_geometry.offset.vz;
    } else {
        line_geometry.base.x.w.i += effect->attach_offset_x;
        line_geometry.base.y.w.i += effect->attach_offset_y;
        line_geometry.base.z.w.i += effect->attach_offset_z;
    }

    switch (effect->phase) {
    case GOLEM_LINE_BEGIN: {
        ActorRecord *actor = effect->owner;
        u32 punch_direction;

        effect->target_x.v = effect->target_y.v = effect->target_z.v = 0;
        effect->unk_34 = effect->unk_38 = effect->unk_3C = 0;
        switch (actor->tail.scratch.golem.charge_state) {
        case GOLEM_PUNCH_CHARGED:
            punch_direction = FACING_DIRECTION(effect->source_actor->creature.facing);
            effect->target_x.w.i =
                actor->tail.scratch.golem.tile_x * TILE_SIZE + (1 + dir_step_x[punch_direction]) * (TILE_SIZE / 2);
            effect->target_y.w.i = effect->owner->tail.scratch.golem.tile_y * TILE_SIZE +
                                   (1 + dir_step_y[punch_direction]) * (TILE_SIZE / 2);
            effect->target_z.w.i = line_geometry.base.z.w.i;

            line_geometry.offset.vx = abs(effect->target_x.w.i - line_geometry.base.x.w.i);
            line_geometry.offset.vy = abs(effect->target_y.w.i - line_geometry.base.y.w.i);
            effect->travel_steps = line_geometry.offset.vx;
            if (effect->travel_steps < line_geometry.offset.vy) {
                effect->travel_steps = line_geometry.offset.vy;
            }
            effect->travel_steps >>= 5;
            if (effect->travel_steps == 0) {
                effect->travel_steps = 1;
            }
            position->velocity_x.v = effect->target_x.v - line_geometry.base.x.v;
            position->velocity_y.v = effect->target_y.v - line_geometry.base.y.v;
            position->velocity_z.v = 0;
            break;

        case GOLEM_PUNCH_TARGET_LOCKED: {
            ObjectPosition *target_position;
            s32 axis;

            target_position = NODE_HEADER(effect->source_actor->creature.target)->position;
            effect->target_x.v = target_position->x.v;
            effect->target_y.v = target_position->y.v;
            effect->target_z.v = target_position->z.v -
                                 (entity_height_offsets[effect->source_actor->creature.target->creature.species] << 15);

            line_geometry.offset.vx = abs(effect->target_x.w.i - line_geometry.base.x.w.i);
            line_geometry.offset.vy = abs(effect->target_y.w.i - line_geometry.base.y.w.i);
            line_geometry.offset.vz = abs(effect->target_z.w.i - line_geometry.base.z.w.i);

            effect->travel_steps = line_geometry.offset.vx;
            for (axis = 1; axis < 3; axis++) {
                s16 distance = (&line_geometry.offset.vx)[axis];

                if (distance > effect->travel_steps) {
                    effect->travel_steps = distance;
                }
            }
            effect->travel_steps >>= 5;
            if (effect->travel_steps == 0) {
                effect->travel_steps = 1;
            }
            position->velocity_x.v = effect->target_x.v - line_geometry.base.x.v;
            position->velocity_y.v = effect->target_y.v - line_geometry.base.y.v;
            position->velocity_z.v = effect->target_z.v - line_geometry.base.z.v;
            break;
        }
        case GOLEM_PUNCH_UNCHARGED:
        default:
            break;
        }

        position->x.v = line_geometry.base.x.v;
        position->y.v = line_geometry.base.y.v;
        position->z.v = line_geometry.base.z.v;
        effect->phase++;
        effect->phase_ticks = 0;
        break;
    }

    case GOLEM_LINE_FLY_OUT: {
        ActorRecord *actor;

        position->velocity_x.v /= 2;
        position->velocity_y.v /= 2;
        position->velocity_z.v /= 2;
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (effect->phase_ticks < effect->travel_steps) {
            draw_randomized_shaded_polylines(&line_geometry.base, position);
            break;
        }

        position->x.v = effect->target_x.v;
        position->y.v = effect->target_y.v;
        position->z.v = effect->target_z.v;
        effect->phase_ticks = 0;
        actor = effect->owner;
        if (actor->tail.scratch.golem.charge_state != GOLEM_PUNCH_TARGET_LOCKED) {
            s32 return_dz;

            position->velocity_x.v = (line_geometry.base.x.v - position->x.v) >> (effect->travel_steps + 1);
            position->velocity_y.v = (line_geometry.base.y.v - position->y.v) >> (effect->travel_steps + 1);
            return_dz = (line_geometry.base.z.v - position->z.v) >> (effect->travel_steps + 1);

            position->velocity_z.v = return_dz;
            effect->phase = GOLEM_LINE_RETURN;
        } else {
            effect->phase++;
        }
        draw_randomized_shaded_polylines(&line_geometry.base, position);
        break;
    }

    case GOLEM_LINE_WHIRL: {
        s32 angle_roll;

        angle_roll = rand();
        effect->elevation_angle += ANGLE_QUARTER_TURN + angle_roll % ANGLE_HALF_TURN;
        angle_roll = rand();
        effect->azimuth_angle += ANGLE_QUARTER_TURN + angle_roll % ANGLE_HALF_TURN;

        position->x.v =
            effect->target_x.v + (((rsin(effect->elevation_angle) >> 4) * (rsin(effect->azimuth_angle) >> 4)) << 5);
        position->y.v =
            effect->target_y.v + (((rsin(effect->elevation_angle) >> 4) * (rcos(effect->azimuth_angle) >> 4)) << 5);
        position->z.v = effect->target_z.v + ((rcos(effect->elevation_angle) >> 4) << 13);

        if (effect->phase_ticks >= 8) {
            ActorRecord *actor = effect->owner;
            if (actor->tail.scratch.golem.charge_state == GOLEM_PUNCH_TARGET_LOCKED) {
                ActorRecord *source = effect->source_actor;
                resolve_attack_damage_and_effects(source, effect->owner_sprite,
                                                  source->creature.facing, actor->tail.scratch.golem.punch_distance);
            }
            position->velocity_x.v = (line_geometry.base.x.v - position->x.v) >> (effect->travel_steps + 1);
            position->velocity_y.v = (line_geometry.base.y.v - position->y.v) >> (effect->travel_steps + 1);
            position->velocity_z.v = (line_geometry.base.z.v - position->z.v) >> (effect->travel_steps + 1);
            effect->phase_ticks = 0;

            effect->phase++;
        }
        draw_randomized_shaded_polylines(&line_geometry.base, position);
        break;
    }

    case GOLEM_LINE_RETURN: {
        SpriteFrameState *return_owner_sprite;
        u16 owner_sprite_flags;

        if (effect->phase_ticks < effect->travel_steps) {
            position->velocity_x.v *= 2;
            position->velocity_y.v *= 2;
            position->velocity_z.v *= 2;
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            position->z.v += position->velocity_z.v;
            draw_randomized_shaded_polylines(&line_geometry.base, position);
            break;
        }
        position->x.v = line_geometry.base.x.v;
        position->y.v = line_geometry.base.y.v;
        position->z.v = line_geometry.base.z.v;
        return_owner_sprite = effect->owner_sprite;
        owner_sprite_flags = return_owner_sprite->flags;
        if (!(owner_sprite_flags & SPRITE_ANIM_PAUSED)) {
            break;
        }
        return_owner_sprite->flags = owner_sprite_flags & ~SPRITE_ANIM_PAUSED;
        effect->phase++;
        effect->phase_ticks = 0;
    }

    /* fallthrough */
    case GOLEM_LINE_WAIT: {
        SpriteFrameState *hold_sprite = effect->owner_sprite;
        if (hold_sprite->frameTable != golem_charged_punch_hold_direction_frames) {
            NODE_MARK_REMOVE(effect);
            return;
        }
        hold_sprite->flags &= ~SPRITE_ANIM_PAUSED;
        position->x.v = line_geometry.base.x.v;
        position->y.v = line_geometry.base.y.v;
        position->z.v = line_geometry.base.z.v;
    }
    }

    if (effect->phase != GOLEM_LINE_BEGIN) {
        start_camera_tracking_if_near(NODE_HEADER(effect), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    }
}
