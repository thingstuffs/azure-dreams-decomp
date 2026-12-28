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
void update_golem_punch_line_and_damage(RandomizedOffsetObjectBody *motion, ObjectPosition *position, SpriteFrameState *context)
{
    SpriteFrameState *owner_sprite;
    LocalWork work;
#define base work.base

    motion->phase_ticks++;
    advance_sprite_animation_and_textures(context);

    base = *motion->owner_position;
    work.offset.vx = work.offset.vy = work.offset.vz = 0;
    owner_sprite = motion->owner_sprite;
    if ((owner_sprite->flags & ~SPRITE_ANIM_DONE) == 0 &&
        get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &work.offset, 3) != 0) {
        base.x.w.i += work.offset.vx;
        base.y.w.i += work.offset.vy;
        base.z.w.i += work.offset.vz;
        motion->attach_offset_x = work.offset.vx;
        motion->attach_offset_y = work.offset.vy;
        motion->attach_offset_z = work.offset.vz;
    } else {
        base.x.w.i += motion->attach_offset_x;
        base.y.w.i += motion->attach_offset_y;
        base.z.w.i += motion->attach_offset_z;
    }

    switch (motion->phase) {
    case GOLEM_LINE_BEGIN:
    {
        ActorRecord *actor = motion->owner;
        u32 direction_offset;

        motion->target_x.v = motion->target_y.v = motion->target_z.v = 0;
        motion->unk_34 = motion->unk_38 = motion->unk_3C = 0;
        switch (actor->tail.scratch.golem.action.parts.effect_state) {
        case 1:
            direction_offset = FACING_DIRECTION(motion->source_actor->creature.facing);
            motion->target_x.w.i =
                actor->tail.scratch.golem.tile_x * TILE_SIZE + (1 + dir_step_x[direction_offset]) * (64 / 2);
            motion->target_y.w.i =
                motion->owner->tail.scratch.golem.tile_y * TILE_SIZE + (1 + dir_step_y[direction_offset]) * (64 / 2);
            motion->target_z.w.i = base.z.w.i;

            work.offset.vx = abs(motion->target_x.w.i - base.x.w.i);
            work.offset.vy = abs(motion->target_y.w.i - base.y.w.i);
            motion->travel_steps = work.offset.vx;
            if (motion->travel_steps < work.offset.vy) {
                motion->travel_steps = work.offset.vy;
            }
            motion->travel_steps = motion->travel_steps >> 5;
            if (motion->travel_steps == 0) {
                motion->travel_steps = 1;
            }
            position->velocity_x.v = motion->target_x.v - base.x.v;
            position->velocity_y.v = motion->target_y.v - base.y.v;
            position->velocity_z.v = 0;
            break;

        case 2:
        {
            ObjectPosition *target_position;
            s32 axis;

            target_position = NODE_HEADER(motion->source_actor->creature.target)->position;
            motion->target_x.v = target_position->x.v;
            motion->target_y.v = target_position->y.v;
            motion->target_z.v = target_position->z.v - (entity_height_offsets[motion->source_actor->creature.target->creature.species] << 15);

            work.offset.vx = abs(motion->target_x.w.i - base.x.w.i);
            work.offset.vy = abs(motion->target_y.w.i - base.y.w.i);
            work.offset.vz = abs(motion->target_z.w.i - base.z.w.i);

            motion->travel_steps = work.offset.vx;
            for (axis = 1; axis < 3; axis++) {
                if ((&work.offset.vx)[axis] > motion->travel_steps) {
                    motion->travel_steps = (&work.offset.vx)[axis];
                }
            }
            motion->travel_steps = motion->travel_steps >> 5;
            if (motion->travel_steps == 0) {
                motion->travel_steps = 1;
            }
            position->velocity_x.v = motion->target_x.v - base.x.v;
            position->velocity_y.v = motion->target_y.v - base.y.v;
            position->velocity_z.v = motion->target_z.v - base.z.v;
            break;
        }
        case 0:
        default:
            break;
        }

        position->x.v = base.x.v;
        position->y.v = base.y.v;
        position->z.v = base.z.v;
        motion->phase++;
        motion->phase_ticks = 0;
        break;
    }

    case GOLEM_LINE_FLY_OUT:
    {
        ActorRecord *actor;

        position->velocity_x.v /= 2;
        position->velocity_y.v /= 2;
        position->velocity_z.v /= 2;
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        if (motion->phase_ticks < motion->travel_steps) {
            draw_randomized_shaded_polylines(&base, position);
            break;
        }

        position->x.v = motion->target_x.v;
        position->y.v = motion->target_y.v;
        position->z.v = motion->target_z.v;
        motion->phase_ticks = 0;
        actor = motion->owner;
        if (actor->tail.scratch.golem.action.parts.effect_state != 2) {
            s32 return_dz;

            position->velocity_x.v = (base.x.v - position->x.v) >> (motion->travel_steps + 1);
            position->velocity_y.v = (base.y.v - position->y.v) >> (motion->travel_steps + 1);
            return_dz = (base.z.v - position->z.v) >> (motion->travel_steps + 1);

            position->velocity_z.v = return_dz;
            motion->phase = GOLEM_LINE_RETURN;
        } else {
            motion->phase++;
        }
        draw_randomized_shaded_polylines(&base, position);
        break;
    }

    case GOLEM_LINE_WHIRL:
    {
        s32 random_angle;

        random_angle = rand();
        motion->elevation_angle += 0x400 + random_angle % 2048;
        random_angle = rand();
        motion->azimuth_angle += 0x400 + random_angle % 2048;

        position->x.v = motion->target_x.v + (((rsin(motion->elevation_angle) >> 4) *
            (rsin(motion->azimuth_angle) >> 4)) << 5);
        position->y.v = motion->target_y.v + (((rsin(motion->elevation_angle) >> 4) *
            (rcos(motion->azimuth_angle) >> 4)) << 5);
        position->z.v = motion->target_z.v + ((rcos(motion->elevation_angle) >> 4) << 13);

        if (motion->phase_ticks >= 8) {
            ActorRecord *actor = motion->owner;
            if (actor->tail.scratch.golem.action.parts.effect_state == 2) {
                ActorRecord *source = motion->source_actor;
                resolve_attack_damage_and_effects(source, motion->owner_sprite,
                              source->creature.facing, actor->tail.scratch.golem.action.halves.low);
            }
            position->velocity_x.v = (base.x.v - position->x.v) >> (motion->travel_steps + 1);
            position->velocity_y.v = (base.y.v - position->y.v) >> (motion->travel_steps + 1);
            position->velocity_z.v = (base.z.v - position->z.v) >> (motion->travel_steps + 1);
            motion->phase_ticks = 0;

            motion->phase++;
        }
        draw_randomized_shaded_polylines(&base, position);
        break;
    }

    case GOLEM_LINE_RETURN:
    {
        SpriteFrameState *sprite;
        u16 flags;

        if (motion->phase_ticks < motion->travel_steps) {
            position->velocity_x.v *= 2;
            position->velocity_y.v *= 2;
            position->velocity_z.v *= 2;
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            position->z.v += position->velocity_z.v;
            draw_randomized_shaded_polylines(&base, position);
            break;
        }
        position->x.v = base.x.v;
        position->y.v = base.y.v;
        position->z.v = base.z.v;
        sprite = motion->owner_sprite;
        flags = sprite->flags;
        if (!(flags & SPRITE_ANIM_PAUSED)) {
            break;
        }
        sprite->flags = flags & ~SPRITE_ANIM_PAUSED;
        motion->phase++;
        motion->phase_ticks = 0;
    }

    /* fallthrough */
    case GOLEM_LINE_WAIT:
    {
        SpriteFrameState *sprite = motion->owner_sprite;
        if (sprite->frameTable != golem_charged_punch_hold_direction_frames) {
            NODE_MARK_REMOVE(motion);
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        position->x.v = base.x.v;
        position->y.v = base.y.v;
        position->z.v = base.z.v;
    }
    }

    if (motion->phase != GOLEM_LINE_BEGIN) {
        start_camera_tracking_if_near(NODE_HEADER(motion), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    }
#undef base
}
