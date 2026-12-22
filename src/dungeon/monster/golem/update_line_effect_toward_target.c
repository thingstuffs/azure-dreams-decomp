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

typedef struct LocalWork {
    ObjectPosition base;
    GteOffset offset;
} LocalWork;

/*
 * Moves a line effect to a tile or actor, applies damage at an actor target, then draws its
 * accelerating return.
 */
void update_line_effect_toward_target(RandomizedOffsetObjectBody *motion, ObjectPosition *position, SpriteFrameState *context)
{
    SpriteFrameState *owner_sprite;
    LocalWork work;
#define base work.base

    motion->phase_ticks++;
    advance_sprite_animation_and_textures(context);

    base = *motion->owner_position;
    work.offset.distance[0] = work.offset.distance[1] = work.offset.distance[2] = 0;
    owner_sprite = motion->owner_sprite;
    if ((owner_sprite->flags & ~SPRITE_ANIM_DONE) == 0 &&
        resolve_record_orientation_or_fallback(owner_sprite->source, owner_sprite, &work.offset.orientation, 3) != 0) {
        base.x.w.i += work.offset.distance[0];
        base.y.w.i += work.offset.distance[1];
        base.z.w.i += work.offset.distance[2];
        motion->attach_offset_x = work.offset.distance[0];
        motion->attach_offset_y = work.offset.distance[1];
        motion->attach_offset_z = work.offset.distance[2];
    } else {
        base.x.w.i += motion->attach_offset_x;
        base.y.w.i += motion->attach_offset_y;
        base.z.w.i += motion->attach_offset_z;
    }

    switch ((u32)motion->phase) {
    case 0:
    {
        ActorRecord *actor = motion->owner;
        ActorRecord *source;
                s32 base_y;
        s32 distance_x;
        u32 direction_offset;
        s16 *direction_table;
        s32 tile_x;

        motion->unk_28.v = motion->unk_2C.v = motion->unk_30.v = 0;
        motion->unk_34 = motion->unk_38 = motion->unk_3C = 0;
        switch (actor->tail.scratch.golem.action.parts.effect_state) {
        case 1:
            source = motion->source_actor;
            tile_x = actor->tail.scratch.golem.tile_x;
            direction_offset = (source->facing >> 9) & 7;
            direction_table = dir_step_x;
            motion->unk_28.w.i =
                (tile_x * 64) +
                ((direction_table[direction_offset] + 1) * 32);
            motion->unk_2C.w.i =
                (motion->owner->tail.scratch.golem.tile_y * 64) +
                ((dir_step_y[direction_offset] + 1) * 32);
            distance_x = (u16)base.z.w.i;
            motion->unk_30.w.i = distance_x;

            base_y = base.y.w.i;
            work.offset.distance[0] = abs(motion->unk_28.w.i - base.x.w.i);
            tile_x = motion->unk_2C.w.i - base_y;
            tile_x = abs(tile_x);
            work.offset.distance[1] = tile_x;
            motion->travel_steps = work.offset.distance[0];
            if (motion->travel_steps < (s16)work.offset.distance[1]) {
                motion->travel_steps = work.offset.distance[1];
            }
            motion->travel_steps = motion->travel_steps >> 5;
            if (motion->travel_steps == 0) {
                motion->travel_steps = 1;
            }
            position->velocity_x.v = motion->unk_28.v - base.x.v;
            position->velocity_y.v = motion->unk_2C.v - base.y.v;
            position->velocity_z.v = 0;
            break;

        case 2:
        {
            ActorRecord *node;
            s32 axis = 1;
            s32 x_distance;
            s32 distance_y;
            s32 distance_z;
            s32 origin_x;
            s32 origin_y;
            s32 origin_z;
            s32 height;
            s32 position_z;

            node = motion->source_actor->target;
            x_distance = (s32)NODE_HEADER(node)->position;
            motion->unk_28.v = ((s32 *)x_distance)[0];
            motion->unk_2C.v = ((s32 *)x_distance)[1];
            height = entity_height_offsets[motion->source_actor->target->species];
            position_z = ((s32 *)x_distance)[2];
            x_distance = motion->unk_28.w.i;
            motion->unk_30.v = position_z - (height << 15);

            origin_x = base.x.w.i;
            origin_y = base.y.w.i;
            x_distance -= origin_x;
            x_distance = abs(x_distance);
            work.offset.distance[0] = x_distance;
            distance_y = motion->unk_2C.w.i - origin_y;
            distance_y = abs(distance_y);
            work.offset.distance[1] = distance_y;
            distance_z = motion->unk_30.w.i;
            origin_z = base.z.w.i;
            distance_z -= origin_z;
            distance_z = abs(distance_z);
            work.offset.distance[2] = distance_z;

            motion->travel_steps = work.offset.distance[0];
            for (axis = 1; axis < 3; axis++) {
                if ((s16)work.offset.distance[axis] > motion->travel_steps) {
                    motion->travel_steps = work.offset.distance[axis];
                }
            }
            motion->travel_steps = motion->travel_steps >> 5;
            if (motion->travel_steps == 0) {
                motion->travel_steps = 1;
            }
            position->velocity_x.v = motion->unk_28.v - base.x.v;
            position->velocity_y.v = motion->unk_2C.v - base.y.v;
            position->velocity_z.v = motion->unk_30.v - base.z.v;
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

    case 1:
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

        position->x.v = motion->unk_28.v;
        position->y.v = motion->unk_2C.v;
        position->z.v = motion->unk_30.v;
        motion->phase_ticks = 0;
        actor = motion->owner;
        if (actor->tail.scratch.golem.action.parts.effect_state != 2) {
            s32 return_dz;

            position->velocity_x.v = (base.x.v - position->x.v) >> (motion->travel_steps + 1);
            position->velocity_y.v = (base.y.v - position->y.v) >> (motion->travel_steps + 1);
            return_dz = (base.z.v - position->z.v) >> (motion->travel_steps + 1);

            position->velocity_z.v = return_dz;
            motion->phase = 3;
        } else {
            motion->phase++;
        }
        draw_randomized_shaded_polylines(&base, position);
        break;
    }

    case 2:
    {
        s32 random_angle;
        s32 elevation_base;
        s32 quotient;
        s32 elevation_remainder;
        s32 azimuth_base;
        s32 quotient_2;
        s32 azimuth_remainder;
        s32 azimuth_factor;
        random_angle = rand();
        elevation_base = (u16)motion->elevation_angle + 0x400;

        quotient = random_angle / 2048;
        elevation_remainder = random_angle - (quotient << 11);
        motion->elevation_angle = elevation_base + elevation_remainder;
        random_angle = rand();
        azimuth_base = (u16)motion->azimuth_angle + 0x400;

        quotient_2 = random_angle / 2048;
        azimuth_remainder = random_angle - (quotient_2 << 11);
        motion->azimuth_angle = azimuth_base + azimuth_remainder;

        position->x.v = motion->unk_28.v + (((rsin(motion->elevation_angle) >> 4) *
            (rsin(motion->azimuth_angle) >> 4)) << 5);
        position->y.v = motion->unk_2C.v + (((rsin(motion->elevation_angle) >> 4) *
            (rcos(motion->azimuth_angle) >> 4)) << 5);
        position->z.v = motion->unk_30.v + ((rcos(motion->elevation_angle) >> 4) << 13);

        if (motion->phase_ticks >= 8) {
            ActorRecord *actor = motion->owner;
            if (actor->tail.scratch.golem.action.parts.effect_state == 2) {
                ActorRecord *source = motion->source_actor;
                resolve_attack_damage_and_effects(source, motion->owner_sprite,
                              source->facing, actor->tail.scratch.golem.action.halves.low);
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

    case 3:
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
    case 4:
    {
        SpriteFrameState *sprite = motion->owner_sprite;
        if (sprite->frameTable != golem_frame_set_1) {
            NODE_MARK_REMOVE(motion);
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        position->x.v = base.x.v;
        position->y.v = base.y.v;
        position->z.v = base.z.v;
    }
    }

    if (motion->phase != 0) {
        select_nearby_target_and_initialize_slot(NODE_HEADER(motion), position, 8, 0x300);
    }
#undef base
}
