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
void update_golem_punch_line_and_damage(RandomizedOffsetObjectBody *effect, ObjectPosition *position, SpriteFrameState *effect_sprite)
{
    SpriteFrameState *owner_sprite;
    LocalWork work;

    effect->phase_ticks++;
    advance_sprite_animation_and_textures(effect_sprite);

    work.base = *effect->owner_position;
    work.offset.vx = work.offset.vy = work.offset.vz = 0;
    owner_sprite = effect->owner_sprite;
    if ((owner_sprite->flags & ~SPRITE_ANIM_DONE) == 0 &&
        get_sprite_attachment_offset(owner_sprite->source, owner_sprite, &work.offset, 3) != 0) {
        work.base.x.w.i += work.offset.vx;
        work.base.y.w.i += work.offset.vy;
        work.base.z.w.i += work.offset.vz;
        effect->attach_offset_x = work.offset.vx;
        effect->attach_offset_y = work.offset.vy;
        effect->attach_offset_z = work.offset.vz;
    } else {
        work.base.x.w.i += effect->attach_offset_x;
        work.base.y.w.i += effect->attach_offset_y;
        work.base.z.w.i += effect->attach_offset_z;
    }

    switch (effect->phase) {
    case GOLEM_LINE_BEGIN:
    {
        ActorRecord *actor = effect->owner;
        u32 direction_offset;

        effect->target_x.v = effect->target_y.v = effect->target_z.v = 0;
        effect->unk_34 = effect->unk_38 = effect->unk_3C = 0;
        switch (actor->tail.scratch.golem.charge_state) {
        case 1:
            direction_offset = FACING_DIRECTION(effect->source_actor->creature.facing);
            effect->target_x.w.i =
                actor->tail.scratch.golem.tile_x * TILE_SIZE + (1 + dir_step_x[direction_offset]) * (TILE_SIZE / 2);
            effect->target_y.w.i =
                effect->owner->tail.scratch.golem.tile_y * TILE_SIZE + (1 + dir_step_y[direction_offset]) * (TILE_SIZE / 2);
            effect->target_z.w.i = work.base.z.w.i;

            work.offset.vx = abs(effect->target_x.w.i - work.base.x.w.i);
            work.offset.vy = abs(effect->target_y.w.i - work.base.y.w.i);
            effect->travel_steps = work.offset.vx;
            if (effect->travel_steps < work.offset.vy) {
                effect->travel_steps = work.offset.vy;
            }
            effect->travel_steps = effect->travel_steps >> 5;
            if (effect->travel_steps == 0) {
                effect->travel_steps = 1;
            }
            position->velocity_x.v = effect->target_x.v - work.base.x.v;
            position->velocity_y.v = effect->target_y.v - work.base.y.v;
            position->velocity_z.v = 0;
            break;

        case 2:
        {
            ObjectPosition *target_position;
            s32 axis;

            target_position = NODE_HEADER(effect->source_actor->creature.target)->position;
            effect->target_x.v = target_position->x.v;
            effect->target_y.v = target_position->y.v;
            effect->target_z.v = target_position->z.v - (entity_height_offsets[effect->source_actor->creature.target->creature.species] << 15);

            work.offset.vx = abs(effect->target_x.w.i - work.base.x.w.i);
            work.offset.vy = abs(effect->target_y.w.i - work.base.y.w.i);
            work.offset.vz = abs(effect->target_z.w.i - work.base.z.w.i);

            effect->travel_steps = work.offset.vx;
            for (axis = 1; axis < 3; axis++) {
                s16 distance = (&work.offset.vx)[axis];

                if (distance > effect->travel_steps) {
                    effect->travel_steps = distance;
                }
            }
            effect->travel_steps = effect->travel_steps >> 5;
            if (effect->travel_steps == 0) {
                effect->travel_steps = 1;
            }
            position->velocity_x.v = effect->target_x.v - work.base.x.v;
            position->velocity_y.v = effect->target_y.v - work.base.y.v;
            position->velocity_z.v = effect->target_z.v - work.base.z.v;
            break;
        }
        case 0:
        default:
            break;
        }

        position->x.v = work.base.x.v;
        position->y.v = work.base.y.v;
        position->z.v = work.base.z.v;
        effect->phase++;
        effect->phase_ticks = 0;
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
        if (effect->phase_ticks < effect->travel_steps) {
            draw_randomized_shaded_polylines(&work.base, position);
            break;
        }

        position->x.v = effect->target_x.v;
        position->y.v = effect->target_y.v;
        position->z.v = effect->target_z.v;
        effect->phase_ticks = 0;
        actor = effect->owner;
        if (actor->tail.scratch.golem.charge_state != 2) {
            s32 return_dz;

            position->velocity_x.v = (work.base.x.v - position->x.v) >> (effect->travel_steps + 1);
            position->velocity_y.v = (work.base.y.v - position->y.v) >> (effect->travel_steps + 1);
            return_dz = (work.base.z.v - position->z.v) >> (effect->travel_steps + 1);

            position->velocity_z.v = return_dz;
            effect->phase = GOLEM_LINE_RETURN;
        } else {
            effect->phase++;
        }
        draw_randomized_shaded_polylines(&work.base, position);
        break;
    }

    case GOLEM_LINE_WHIRL:
    {
        s32 random_angle;

        random_angle = rand();
        effect->elevation_angle += ANGLE_QUARTER_TURN + random_angle % ANGLE_HALF_TURN;
        random_angle = rand();
        effect->azimuth_angle += ANGLE_QUARTER_TURN + random_angle % ANGLE_HALF_TURN;

        position->x.v = effect->target_x.v + (((rsin(effect->elevation_angle) >> 4) *
            (rsin(effect->azimuth_angle) >> 4)) << 5);
        position->y.v = effect->target_y.v + (((rsin(effect->elevation_angle) >> 4) *
            (rcos(effect->azimuth_angle) >> 4)) << 5);
        position->z.v = effect->target_z.v + ((rcos(effect->elevation_angle) >> 4) << 13);

        if (effect->phase_ticks >= 8) {
            ActorRecord *actor = effect->owner;
            if (actor->tail.scratch.golem.charge_state == 2) {
                ActorRecord *source = effect->source_actor;
                resolve_attack_damage_and_effects(source, effect->owner_sprite,
                              source->creature.facing, actor->tail.scratch.golem.punch_distance);
            }
            position->velocity_x.v = (work.base.x.v - position->x.v) >> (effect->travel_steps + 1);
            position->velocity_y.v = (work.base.y.v - position->y.v) >> (effect->travel_steps + 1);
            position->velocity_z.v = (work.base.z.v - position->z.v) >> (effect->travel_steps + 1);
            effect->phase_ticks = 0;

            effect->phase++;
        }
        draw_randomized_shaded_polylines(&work.base, position);
        break;
    }

    case GOLEM_LINE_RETURN:
    {
        SpriteFrameState *sprite;
        u16 flags;

        if (effect->phase_ticks < effect->travel_steps) {
            position->velocity_x.v *= 2;
            position->velocity_y.v *= 2;
            position->velocity_z.v *= 2;
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            position->z.v += position->velocity_z.v;
            draw_randomized_shaded_polylines(&work.base, position);
            break;
        }
        position->x.v = work.base.x.v;
        position->y.v = work.base.y.v;
        position->z.v = work.base.z.v;
        sprite = effect->owner_sprite;
        flags = sprite->flags;
        if (!(flags & SPRITE_ANIM_PAUSED)) {
            break;
        }
        sprite->flags = flags & ~SPRITE_ANIM_PAUSED;
        effect->phase++;
        effect->phase_ticks = 0;
    }

    /* fallthrough */
    case GOLEM_LINE_WAIT:
    {
        SpriteFrameState *sprite = effect->owner_sprite;
        if (sprite->frameTable != golem_charged_punch_hold_direction_frames) {
            NODE_MARK_REMOVE(effect);
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        position->x.v = work.base.x.v;
        position->y.v = work.base.y.v;
        position->z.v = work.base.z.v;
    }
    }

    if (effect->phase != GOLEM_LINE_BEGIN) {
        start_camera_tracking_if_near(NODE_HEADER(effect), position, CAMERA_FOLLOW_FRAMES, CAMERA_FOLLOW_DEPTH);
    }
}
