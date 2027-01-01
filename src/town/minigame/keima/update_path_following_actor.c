#include "common.h"
#include "town/scene/resource_request_data.h"
#include "town/person/init/horses.h"
#include "town/minigame/keima.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "engine/graphics.h"
#include "slus.h"
#include "sdk/libgte.h"
#include "town/minigame/entry_state.h"
#include "town/person/position.h"
#include "town/person/effects.h"
#include "town/minigame.h"
#include "town/player/position.h"
#include "sdk/rand.h"
#include "sdk/abs.h"

/* Test the travel axis for arrival and sign the steering limit for this direction. */
#define CHECK_KEIMA_POINT(axis, runner, pos, point, limit, reached) {           \
    if ((point)->flags & KEIMA_POINT_FORWARD) {                                \
        (limit) = town_minigame_path_records[(runner)->path_index].turn_limit; \
        if ((pos)->axis.w.i >= (point)->axis) {                               \
            (reached) = 1;                                                     \
        }                                                                      \
    } else {                                                                   \
        (limit) = -town_minigame_path_records[(runner)->path_index].turn_limit;\
        if ((pos)->axis.w.i <= (point)->axis) {                               \
            (reached) = 1;                                                     \
        }                                                                      \
    }                                                                          \
}

/* Updates path following, turning, sprite state, and ground movement. */
void update_path_following_actor(KeimaPathActor *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectPosition ground_probe;
    s16 ground_height;
    s32 state;
    s16 turn_bias;
    s32 damped_bias;
    s32 runner_zone;
    s32 turn_limit;
    s32 abs_bias;
    KeimaState *game;
    s32 path_speed;
    s32 speed;
    s32 offset_x;
    s32 offset_y;
    s32 final_state;
    struct SpriteBundle **sprite_config;
    s32 angle_delta;
    s32 turn_step;
    s32 reached_point;
    u16 old_state;
    s16 path_ticks;
    KeimaPath *paths;
    MinigameProgressPair16 *progress;
    KeimaPathPoint *waypoint;
    KeimaPathActor *actor_ref;
    u8 *directions;

    actor_ref = actor;
    paths = town_minigame_path_records;
    game = actor->owner;
    waypoint = paths[actor->path_index].points + actor->waypoint_index;
    advance_sprite_animation_and_textures(sprite);
    progress = &actor->progress;
    advance_path_waypoint(position, progress);
    record_race_track_finisher_after_four_laps(game, progress, actor->lane);
    add_motion_deltas_to_position(position);
    reached_point = 0;
    position->x.v += actor->impulse_x;
    position->y.v += actor->impulse_y;
    offset_x = actor->impulse_x;
    offset_y = actor->impulse_y;
    old_state = actor->state;
    actor->impulse_x = offset_x >> 1;
    actor->impulse_y = offset_y >> 1;
    state = actor->state;
    switch (state) {
    case KEIMA_RUNNER_BEGIN:
        actor->state = old_state + 1;
        return;
    case KEIMA_RUNNER_SET_FRAMES:
        actor->facing = ANGLE_HALF_TURN;
        sprite_config = loaded_town_sprite_bundle_slots[0];
        directions = path_actor_direction_frames;
        sprite->frameTable = directions;
        sprite->animation_resource = sprite_config;
        select_sprite_entry(sprite, path_actor_direction_frames[VIEW_DIRECTION(actor->facing)],
                            0);
        actor->state++;
        break;
    case KEIMA_RUNNER_SET_VIEW:
        SELECT_VIEW_FRAMES(sprite, path_actor_direction_frames - DIRECTION_COUNT, actor->facing);
        actor->state = KEIMA_RUNNER_STAND;
        break;
    case KEIMA_RUNNER_RUN:
        path_ticks = ++actor->path_ticks;
        if ((actor->speed <= KEIMA_SPURT_LIMIT) && (waypoint->flags & KEIMA_POINT_SPURT)) {
            if ((path_ticks % paths[actor->path_index].effect_period) == 0) {
                spawn_person_radial_effects(position);
                actor->speed += WORLD_UNITS(8);
            }
        }
        path_speed = actor->speed;
        if ((path_speed <= KEIMA_FASTER_LIMIT - 1) && (waypoint->flags & KEIMA_POINT_FASTER)) {
            actor->speed = path_speed + WORLD_UNITS(2);
        }
        angle_delta = actor_ref->facing - waypoint->heading;
        turn_step = 0;
        while (angle_delta > ANGLE_HALF_TURN) {
            angle_delta -= ANGLE_FULL_TURN;
        }
        while (angle_delta < -ANGLE_HALF_TURN) {
            angle_delta += ANGLE_FULL_TURN;
        }
        if (waypoint->flags & KEIMA_POINT_ALONG_X) {
            CHECK_KEIMA_POINT(x, actor, position, waypoint, turn_limit, reached_point);
            if (abs(waypoint->y - position->y.w.i) >= KEIMA_STEER_DISTANCE) {
                if (position->y.w.i >= waypoint->y) {
                    turn_step = -turn_limit < angle_delta ? -KEIMA_TURN_STEP : KEIMA_TURN_STEP;
                } else {
                    turn_step = turn_limit < angle_delta ? -KEIMA_TURN_STEP : KEIMA_TURN_STEP;
                }
            }
        } else {
            CHECK_KEIMA_POINT(y, actor, position, waypoint, turn_limit, reached_point);
            if (abs(waypoint->x - position->x.w.i) >= KEIMA_STEER_DISTANCE) {
                if (position->x.w.i < waypoint->x) {
                    turn_step = -turn_limit < angle_delta ? -KEIMA_TURN_STEP : KEIMA_TURN_STEP;
                } else {
                    turn_step = turn_limit < angle_delta ? -KEIMA_TURN_STEP : KEIMA_TURN_STEP;
                }
            }
        }
        if ((waypoint->flags & KEIMA_POINT_JUMP) && reached_point != 0) {
            position->velocity_z.v = WORLD_UNITS(-20);
        }
        actor_ref->facing += turn_step;
        actor->turn_bias += turn_step >> 4;
        actor->waypoint_index += reached_point;
        /* The chance roll acts on the next point, before the route wraps. */
        if (reached_point != 0 && (waypoint->flags & KEIMA_POINT_CHANCE)) {
            if (rand() & 1) {
                waypoint[1].flags |= KEIMA_POINT_SPURT;
            } else {
                waypoint[1].flags &= 0xFFFF & ~KEIMA_POINT_SPURT;
            }
        }
        if (actor->waypoint_index >= KEIMA_PATH_POINTS) {
            actor->path_ticks = 0;
            actor->waypoint_index = 0;
        }
        break;
    case KEIMA_RUNNER_STAND:
    case KEIMA_RUNNER_FINISHED: /* states with no per-frame setup */
        break;
    }
    turn_bias = actor->turn_bias;
    if (turn_bias > 0) {
        actor->turn_bias--;
    } else if (turn_bias < 0) {
        actor->turn_bias++;
    }
    damped_bias = actor->turn_bias;
    if (damped_bias < -KEIMA_MAX_TURN_BIAS) {
        actor->turn_bias = -KEIMA_MAX_TURN_BIAS;
    } else if (damped_bias > KEIMA_MAX_TURN_BIAS) {
        actor->turn_bias = KEIMA_MAX_TURN_BIAS;
    }
    abs_bias = actor->turn_bias;
    if (abs_bias < 0) {
        abs_bias = 0 - abs_bias;
    }
    if ((abs_bias >= KEIMA_DUST_BIAS) && ((actor->path_ticks >> 1) & 1)) {
        spawn_person_radial_effects(position);
    }
    ground_probe = *position;
    runner_zone = game->runner_zone[actor->lane];
    /* Zones 2 and 6 start the ground test high above the track. */
    if ((runner_zone == 2) || (runner_zone == 6)) {
        ground_probe.z.v = KEIMA_HIGH_PROBE_Z;
    }
    ground_height = query_ground_height(&ground_probe);
    position->velocity_x.v =
        rcos(actor_ref->facing) * (actor->speed >> 12);
    position->velocity_y.v =
        rsin(actor_ref->facing) * (actor->speed >> 12);
    if (ground_height < position->z.w.i) {
        position->z.w.i = ground_height;
        if (position->velocity_z.v >= 0) {
            position->velocity_z.v = 0;
        }
        if (actor->landing_effect_flags & KEIMA_LANDING_DUST) {
            spawn_person_radial_effects(position);
        }
        actor->landing_effect_flags &= ~KEIMA_LANDING_DUST;
    } else {
        actor->landing_effect_flags |= KEIMA_LANDING_DUST;
    }
    speed = actor->speed;
    if (speed < -WORLD_UNITS(1)) {
        actor->speed = speed + WORLD_UNITS(1);
    } else if (speed > WORLD_UNITS(1)) {
        actor->speed = speed - WORLD_UNITS(1);
    } else {
        actor->speed = 0;
    }
    position->velocity_z.v += WORLD_UNITS(2);
    final_state = actor->state;
    if (final_state != KEIMA_RUNNER_BEGIN) {
        update_racer_sprite_direction(actor_ref, actor, sprite);
    }
}
