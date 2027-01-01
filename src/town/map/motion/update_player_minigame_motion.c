#include "script_symbols.h"
#include "sdk/libc.h"
#include "shared/game_state.h"
#include "common.h"
#include "town/minigame/keima.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "town/map/camera.h"
#include "sdk/libgte.h"
#include "town/minigame/entry_state.h"
#include "town/person/position.h"
#include "town/person/effects.h"
#include "engine/graphics.h"
#include "engine/object.h"
#include "engine/runtime.h"
#include "town/map/motion.h"
#include "town/player/position.h"
#include "town/scene/resource.h"

#include "slus/map_state.h"
#include "engine/texture.h"
#include "town/player.h"
#include "town/map/object.h"
struct IntVector3;
#include "town/player/clear_global_slot_n_5_copy_source_slot_n_2_global_slot_n_2_api.h"
#include "town/system/collision/motion_list_colliders.h"
#include "shared/dir_step.h"
#include "shared/minigame_body.h"
#include "town/scene/collision.h"
#include "dungeon/actor.h"
#include "shared/pad_state.h"
#include "script_symbols.h"

/* Updates movement, jumping, course progress, and sprite orientation from player input. */
void update_player_minigame_motion(TownPlayerRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 raw_view_angle;
    s32 sprite_angle;
    ObjectPosition ground_probe;
    struct InputRecord exit_map_change;
    s32 previous_lap;
    s16 runner_zone;
    s32 waiting_lap;
    s32 current_lap;
    s16 ground_height;
    s16 view_angle;
    s32 speed;
    s32 angle_base;
    s32 player_heading;
    s32 camera_heading;
    s32 speed_test_step_or_mask;
    s32 heading_delta_or_sector;
    s32 heading_or_speed;
    s32 abs_view_delta;
    s32 motion_flags;
    s16 elapsed_time;
    GameWork *controls;
    MinigameProgressPair16 *progress;
    KeimaState *course;

    controls = &g_game_work;
    course = actor->course;
    progress = &actor->progress;
    apply_actor_control_offsets(position);
    update_record_overlap_node(&town_motion_list);
    add_motion_deltas_to_position(position);
    position->x.v += actor->impulse_x;
    position->y.v += actor->impulse_y;
    actor->impulse_x >>= 1;
    actor->impulse_y >>= 1;
    ground_probe = *position;
    runner_zone = course->runner_zone[KEIMA_PLAYER_LANE];
    if ((runner_zone == 2) || (runner_zone == 6)) {
        ground_probe.z.v = KEIMA_HIGH_PROBE_Z;
    }
    ground_height = query_ground_height(&ground_probe);
    if (ground_height > 0) {
        ground_height = 0;
    }
    if ((controls->controller.pressed & PAD_CIRCLE) && (actor->speed <= KEIMA_SPURT_LIMIT)) {
        spawn_person_radial_effects(position);
        actor->speed += WORLD_UNITS(8);
    }
    if (controls->controller.pressed & PAD_CROSS) {
        speed_test_step_or_mask = actor->speed;
        if (speed_test_step_or_mask >= WORLD_UNITS(-32)) {
            actor->speed = speed_test_step_or_mask - WORLD_UNITS(8);
        }
    }
    if (controls->controller.held & PAD_CIRCLE) {
        speed = actor->speed;
        if (speed < 0) {
            actor->speed = speed + WORLD_UNITS(2);
        } else if (speed < KEIMA_FASTER_LIMIT) {
            actor->speed = speed + WORLD_UNITS(3) / 2;
        }
    } else if (controls->controller.held & PAD_CROSS) {
        speed = actor->speed;
        if (speed > 0) {
            actor->speed = speed - WORLD_UNITS(2);
        } else if (speed > WORLD_UNITS(-16)) {
            actor->speed = speed - WORLD_UNITS(3) / 2;
        }
    }
    speed = actor->speed;
    if (speed < WORLD_UNITS(-1)) {
        actor->speed = speed + WORLD_UNITS(1);
    } else if (speed > WORLD_UNITS(1)) {
        actor->speed = speed - WORLD_UNITS(1);
    } else {
        actor->speed = 0;
    }
    if (controls->controller.held & PAD_LEFT) {
        heading_or_speed = (u16)actor->facing + KEIMA_TURN_STEP;
        actor->facing = heading_or_speed & ANGLE_MASK;
    } else if (controls->controller.held & PAD_RIGHT) {
        heading_or_speed = (u16)actor->facing + (ANGLE_FULL_TURN - KEIMA_TURN_STEP);
        actor->facing = heading_or_speed & ANGLE_MASK;
    }
    position->velocity_x.v =
        rsin(actor->facing) * (actor->speed >> 12);
    position->velocity_y.v =
        rcos(actor->facing) * (actor->speed >> 12);
    angle_base = controls->view.camera_rotation.parts.viewAngle - ANGLE_HALF_TURN;
    player_heading = actor->facing;
    heading_delta_or_sector = player_heading - angle_base;
    for (;;) {
        if (heading_delta_or_sector > ANGLE_HALF_TURN) {
            heading_delta_or_sector -= ANGLE_FULL_TURN;
            continue;
        }
        if (heading_delta_or_sector < -ANGLE_HALF_TURN) {
            heading_delta_or_sector += ANGLE_FULL_TURN;
            continue;
        }
        break;
    }
    speed_test_step_or_mask = 0x0003FFFF;
    heading_or_speed = actor->speed;
    heading_or_speed = abs(heading_or_speed);
    speed_test_step_or_mask = speed_test_step_or_mask < heading_or_speed;
    if (speed_test_step_or_mask && (controls->controller.held & (PAD_RIGHT | PAD_LEFT))) {
        if (heading_delta_or_sector < -0x180) {
            view_angle = actor->facing + 0x980;
        } else if (heading_delta_or_sector >= 0x181) {
            view_angle = actor->facing + 0x680;
        } else if (heading_delta_or_sector < 0) {
            view_angle = controls->view.camera_rotation.parts.viewAngle - 0x10;
        } else if (heading_delta_or_sector > 0) {
            view_angle = controls->view.camera_rotation.parts.viewAngle + 0x10;
        } else {
            view_angle = actor->facing + ANGLE_HALF_TURN;
        }
    } else {
        abs_view_delta = abs(heading_delta_or_sector);
        if (abs_view_delta >= 8) {
            speed_test_step_or_mask = heading_delta_or_sector >> 3;
            view_angle = controls->view.camera_rotation.parts.viewAngle + speed_test_step_or_mask;
        } else {
            view_angle = actor->facing + ANGLE_HALF_TURN;
        }
    }
    controls->view.camera_rotation.parts.viewAngle = view_angle;
    raw_view_angle = (u16)controls->view.camera_rotation.parts.viewAngle;
    controls->view.camera_rotation.parts.viewAngle = (raw_view_angle + ANGLE_FULL_TURN) & ANGLE_MASK;
    if (abs(heading_delta_or_sector) >= 0xA0 && ground_height <= position->z.w.i + 2 &&
        actor->speed > WORLD_UNITS(12)) {
        spawn_person_radial_effects(position);
    }
    if (town_actor_control.collider.contact_counts[CONTACT_MIN_Z] != 0) {
        position->velocity_z.v = 0;
        copy_z_to_collision_motion((position));
    }
    if (position->z.w.i > ground_height) {
        position->z.w.i = ground_height;
        if (position->velocity_z.v >= 0) {
            position->velocity_z.v = 0;
        }
        if (actor->landing_effect_flags & KEIMA_LANDING_DUST) {
            spawn_person_radial_effects(position);
        }
        speed_test_step_or_mask = ~KEIMA_LANDING_DUST;
        motion_flags = actor->landing_effect_flags & speed_test_step_or_mask;
    } else {
        motion_flags = actor->landing_effect_flags | KEIMA_LANDING_DUST;
    }
    actor->landing_effect_flags = motion_flags;
    if ((controls->controller.pressed & PAD_TRIANGLE) && (ground_height == position->z.w.i)) {
        position->velocity_z.v = WORLD_UNITS(-20);
    }
    position->velocity_z.v += WORLD_UNITS(2);
    switch (actor->ride_decision_or_race_phase) {
    case KEIMA_PLAYER_STANDS:
        actor->facing = 3 * ANGLE_QUARTER_TURN;
        position->z.v = 0;
        progress->checkpoint_index = 0;
        progress->lap_count = 0;
        controls->view.camera_rotation.parts.viewAngle = 3 * ANGLE_QUARTER_TURN;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        break;
    case KEIMA_PLAYER_SETS_OFF:
        controls->view.camera_rotation.parts.viewAngle = ((32 - course->timer) << 5) + 3 * ANGLE_QUARTER_TURN;
        actor->facing = 3 * ANGLE_QUARTER_TURN;
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        break;
    case KEIMA_PLAYER_GALLOPS:
        controls->view.camera_rotation.parts.viewAngle = (16 - course->timer) << 5;
        waiting_lap = progress->lap_count;
        if (waiting_lap < KEIMA_LAPS) {
            course->times[waiting_lap]++;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        break;
    case KEIMA_PLAYER_RACES:
        previous_lap = progress->lap_count;
        advance_path_waypoint(position, progress);
        record_race_track_finisher_after_four_laps(course, progress, KEIMA_PLAYER_LANE);
        if (progress->lap_count != previous_lap) {
            s32 *best_time = &GAME_STATE->keima_best_time;
            s32 lap_time = course->times[previous_lap];

            if (lap_time < *best_time) {
                *best_time = lap_time;
                course->times[KEIMA_BEST_LAP_TIME] = lap_time;
                set_resident_bit(F_sbs10_pad30); /* a new best time for one lap */
            }
        }
        current_lap = progress->lap_count;
        if (current_lap < KEIMA_LAPS) {
            elapsed_time = course->times[current_lap]++;
            if (elapsed_time >= KEIMA_LAP_TIME_CAP) {
                course->times[progress->lap_count] = KEIMA_LAP_TIME_CAP;
            }
        }
        break;
    case KEIMA_PLAYER_LEAVES:
        exit_map_change = race_track_exit_map_change;
        reserve_tw_mon_load(TOWN_LOAD_EXTRA_THEN_BASE);
        change_map(&exit_map_change);
        actor->ride_decision_or_race_phase++;
    }
    angle_base = actor->facing - 0x1500;
    camera_heading = controls->view.camera_rotation.parts.viewAngle;
    sprite_angle = camera_heading - angle_base;
    heading_delta_or_sector = (sprite_angle & ANGLE_MASK) >> DIRECTION_SHIFT;
    actor->facing = (actor->facing + 2 * ANGLE_FULL_TURN) & ANGLE_MASK;
    if (actor->facing_sector != heading_delta_or_sector) {
        if (sprite->frameTable != NULL) {
            texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(
                sprite, actor->direction_frames[heading_delta_or_sector], sprite->frame_index, 0);
        }
        actor->facing_sector = heading_delta_or_sector;
    }
    if (dir_sprite_flag[heading_delta_or_sector] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }
    step_actor_animation(sprite, 0);
    copy_object_position_and_velocity(&town_position_reference_state, position);
    town_position_reference_state.z.v = 0;
}
