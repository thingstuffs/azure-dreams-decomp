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
void update_line_effect_toward_target(RandomizedOffsetObjectBody *motion, ObjectPosition *trajectory, SpriteFrameState *context)
{
    SpriteFrameState *sprite_2;
    LocalWork work;
#define base work.base
    u32 state;

    motion->phase_ticks++;
    advance_sprite_animation_and_textures(context);

    base = *motion->owner_position;
    work.offset.distance[0] = work.offset.distance[1] = work.offset.distance[2] = 0;
    sprite_2 = motion->owner_sprite;
    if ((sprite_2->flags & 0x9FFF) == 0 &&
        resolve_record_orientation_or_fallback(sprite_2->source, sprite_2, &work.offset.orientation, 3) != 0) {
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

    state = (u32)motion->phase;
    switch (state) {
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
            trajectory->velocity_x.v = motion->unk_28.v - base.x.v;
            trajectory->velocity_y.v = motion->unk_2C.v - base.y.v;
            trajectory->velocity_z.v = 0;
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
                    motion->travel_steps = (s16)work.offset.distance[axis];
                }
            }
            motion->travel_steps = motion->travel_steps >> 5;
            if (motion->travel_steps == 0) {
                motion->travel_steps = 1;
            }
            trajectory->velocity_x.v = motion->unk_28.v - base.x.v;
            trajectory->velocity_y.v = motion->unk_2C.v - base.y.v;
            trajectory->velocity_z.v = motion->unk_30.v - base.z.v;
            break;
        }
        case 0:
        default:
            break;
        }

        trajectory->x.v = base.x.v;
        trajectory->y.v = base.y.v;
        trajectory->z.v = base.z.v;
        motion->phase++;
        motion->phase_ticks = 0;
        break;
    }

    case 1:
    {
        ActorRecord *actor;

        trajectory->velocity_x.v /= 2;
        trajectory->velocity_y.v /= 2;
        trajectory->velocity_z.v /= 2;
        trajectory->x.v += trajectory->velocity_x.v;
        trajectory->y.v += trajectory->velocity_y.v;
        trajectory->z.v += trajectory->velocity_z.v;
        if (motion->phase_ticks < motion->travel_steps) {
            draw_randomized_shaded_polylines(&base, trajectory);
            break;
        }

        trajectory->x.v = motion->unk_28.v;
        trajectory->y.v = motion->unk_2C.v;
        trajectory->z.v = motion->unk_30.v;
        motion->phase_ticks = 0;
        actor = motion->owner;
        if (actor->tail.scratch.golem.action.parts.effect_state != 2) {
            s32 return_dz;

            trajectory->velocity_x.v = (base.x.v - trajectory->x.v) >> (motion->travel_steps + 1);
            trajectory->velocity_y.v = (base.y.v - trajectory->y.v) >> (motion->travel_steps + 1);
            return_dz = (base.z.v - trajectory->z.v) >> (motion->travel_steps + 1);

            trajectory->velocity_z.v = return_dz;
            motion->phase = 3;
        } else {
            motion->phase++;
        }
        draw_randomized_shaded_polylines(&base, trajectory);
        break;
    }

    case 2:
    {
        s32 random_angle;
        s32 biased_angle;
        s32 base_angle;
        s32 quotient;
        s32 remainder;
        s32 random_angle_2;
        s32 biased_angle_2;
        s32 base_angle_2;
        s32 quotient_2;
        s32 remainder_2;
        s32 elevation_factor;
        s32 azimuth_factor;
        random_angle = rand();
        biased_angle = random_angle;
        base_angle = (u16)motion->elevation_angle + 0x400;

        if (random_angle < 0) {
            biased_angle = random_angle + 0x7FF;
        }
        quotient = biased_angle >> 11;
        remainder = random_angle - (quotient << 11);
        motion->elevation_angle = base_angle + remainder;
        random_angle_2 = rand();
        biased_angle_2 = random_angle_2;
        base_angle_2 = (u16)motion->azimuth_angle + 0x400;

        if (random_angle_2 < 0) {
            biased_angle_2 = random_angle_2 + 0x7FF;
        }
        quotient_2 = biased_angle_2 >> 11;
        remainder_2 = random_angle_2 - (quotient_2 << 11);
        motion->azimuth_angle = base_angle_2 + remainder_2;

        trajectory->x.v = motion->unk_28.v + (((rsin(motion->elevation_angle) >> 4) *
            (rsin(motion->azimuth_angle) >> 4)) << 5);
        trajectory->y.v = motion->unk_2C.v + (((rsin(motion->elevation_angle) >> 4) *
            (rcos(motion->azimuth_angle) >> 4)) << 5);
        trajectory->z.v = motion->unk_30.v + ((rcos(motion->elevation_angle) >> 4) << 13);

        if (motion->phase_ticks >= 8) {
            ActorRecord *actor = motion->owner;
            if (actor->tail.scratch.golem.action.parts.effect_state == 2) {
                ActorRecord *source = motion->source_actor;
                resolve_attack_damage_and_effects(source, motion->owner_sprite,
                              source->facing, actor->tail.scratch.golem.action.halves.low);
            }
            trajectory->velocity_x.v = (base.x.v - trajectory->x.v) >> (motion->travel_steps + 1);
            trajectory->velocity_y.v = (base.y.v - trajectory->y.v) >> (motion->travel_steps + 1);
            trajectory->velocity_z.v = (base.z.v - trajectory->z.v) >> (motion->travel_steps + 1);
            motion->phase_ticks = 0;

            motion->phase++;
        }
        draw_randomized_shaded_polylines(&base, trajectory);
        break;
    }

    case 3:
    {
        SpriteFrameState *sprite;
        u16 flags;

        if (motion->phase_ticks < motion->travel_steps) {
            trajectory->velocity_x.v *= 2;
            trajectory->velocity_y.v *= 2;
            trajectory->velocity_z.v *= 2;
            trajectory->x.v += trajectory->velocity_x.v;
            trajectory->y.v += trajectory->velocity_y.v;
            trajectory->z.v += trajectory->velocity_z.v;
            draw_randomized_shaded_polylines(&base, trajectory);
            break;
        }
        trajectory->x.v = base.x.v;
        trajectory->y.v = base.y.v;
        trajectory->z.v = base.z.v;
        sprite = motion->owner_sprite;
        flags = sprite->flags;
        if (!(flags & 0x800)) {
            break;
        }
        sprite->flags = flags & 0xF7FF;
        motion->phase++;
        motion->phase_ticks = 0;
    }

    case 4:
    {
        SpriteFrameState *sprite = motion->owner_sprite;
        if (sprite->frameTable != golem_frame_set_1) {
            NODE_HEADER(motion)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
        sprite->flags &= 0xF7FF;
        trajectory->x.v = base.x.v;
        trajectory->y.v = base.y.v;
        trajectory->z.v = base.z.v;
    }
    }

    if (motion->phase != 0) {
        select_nearby_target_and_initialize_slot((u8 *)motion - 0x20, trajectory, 8, 0x300);
    }
#undef base
}
