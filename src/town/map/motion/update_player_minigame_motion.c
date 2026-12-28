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
#include "town/scene/secondary_object_list_g00528.h"
#include "shared/dir_step.h"
#include "shared/minigame_body.h"
#include "town/scene/collision.h"
#include "dungeon/actor.h"
#include "shared/pad_state.h"
#include "script_symbols.h"

/* Updates movement, jumping, course progress, and sprite orientation from player input. */
void update_player_minigame_motion(TownPlayerRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 view_mask;
    s32 sprite_angle;
    ObjectPosition ground_probe;
    struct InputRecord event_params;
    s32 prev_stage;
    s16 course_type;
    s32 wait_stage;
    s32 stage_time;
    s32 active_stage;
    s16 ground_height;
    s16 view_angle;
    s32 speed;
    s32 angle_base;
    s32 angle_value;
    s32 motion_adjustment;
    s32 held_buttons;
    s32 angle_delta;
    s32 heading_or_speed;
    s32 view_error;
    s32 turn_size;
    s32 motion_flags;
    s16 elapsed_time;
    GameWork *controls;
    MinigameProgressPair16 *progress;
    KeimaState *course;

    controls = &g_game_work;
    course = actor->course;
    progress = &actor->progress;
    apply_actor_control_offsets(motion);
    update_record_overlap_node(&town_motion_list);
    add_motion_deltas_to_position(motion);
    motion->x.v += actor->impulse_x;
    motion->y.v += actor->impulse_y;
    actor->impulse_x >>= 1;
    actor->impulse_y >>= 1;
    ground_probe = *motion;
    course_type = course->runner_zone[0];
    if ((course_type == 2) || (course_type == 6)) {
        ground_probe.z.v = WORLD_UNITS(-0x200);
    }
    ground_height = query_ground_height(&ground_probe);
    if (ground_height > 0) {
        ground_height = 0;
    }
    if ((controls->pressed_buttons & PAD_CIRCLE) && (actor->speed <= 0x200000)) {
        spawn_person_radial_effects(motion);
        actor->speed += 0x80000;
    }
    if (controls->pressed_buttons & PAD_CROSS) {
        motion_adjustment = actor->speed;
        if (motion_adjustment >= (s32) 0xFFE00000) {
            actor->speed = motion_adjustment + (-0x80000);
        }
    }
    held_buttons = controls->buttons;
    if (held_buttons & PAD_CIRCLE) {
        speed = actor->speed;
        if (speed < 0) {
            actor->speed = speed + 0x20000;
        } else if (speed <= 0xFFFFF) {
            actor->speed = speed + 0x18000;
        }
    } else if (held_buttons & PAD_CROSS) {
        speed = actor->speed;
        if (speed > 0) {
            actor->speed = speed + (-0x20000);
        } else if (speed > (s32) 0xFFF00000) {
            actor->speed = speed + (-0x18000);
        }
    }
    speed = actor->speed;
    if (speed < (s32) 0xFFFF0000) {
        actor->speed = speed + 0x10000;
    } else if (speed > 0x10000) {
        actor->speed = speed - 0x10000;
    } else {
        actor->speed = 0;
    }
    held_buttons = controls->buttons;
    if (held_buttons & PAD_LEFT) {
        heading_or_speed = (u16)actor->facing + 0x20;
        actor->facing = heading_or_speed & ANGLE_MASK;
    } else if (held_buttons & PAD_RIGHT) {
        heading_or_speed = (u16)actor->facing + (ANGLE_FULL_TURN - 0x20);
        actor->facing = heading_or_speed & ANGLE_MASK;
    }
    motion->velocity_x.v =
        rsin(actor->facing) * (actor->speed >> 0xC);
    motion->velocity_y.v =
        rcos(actor->facing) * (actor->speed >> 0xC);
    angle_base = controls->view.camera_rotation.parts.viewAngle - ANGLE_HALF_TURN;
    angle_value = actor->facing;
    angle_delta = angle_value - angle_base;
    for (;;) {
        if (angle_delta >= 0x801) {
            angle_delta -= ANGLE_FULL_TURN;
            continue;
        }
        if (angle_delta < -ANGLE_HALF_TURN) {
            angle_delta += ANGLE_FULL_TURN;
            continue;
        }
        break;
    }
    motion_adjustment = 0x0003FFFF;
    heading_or_speed = actor->speed;
    heading_or_speed = abs(heading_or_speed);
    motion_adjustment = motion_adjustment < heading_or_speed;
    if (motion_adjustment && (controls->buttons & (PAD_RIGHT | PAD_LEFT))) {
        if (angle_delta < -0x180) {
            view_angle = actor->facing + 0x980;
        } else if (angle_delta >= 0x181) {
            view_angle = actor->facing + 0x680;
        } else if (angle_delta < 0) {
            view_angle = controls->view.camera_rotation.parts.viewAngle - 0x10;
        } else if (angle_delta > 0) {
            view_angle = controls->view.camera_rotation.parts.viewAngle + 0x10;
        } else {
            view_angle = actor->facing + ANGLE_HALF_TURN;
        }
    } else {
        view_error = abs(angle_delta);
        if (view_error >= 8) {
            motion_adjustment = angle_delta >> 3;
            view_angle = controls->view.camera_rotation.parts.viewAngle + motion_adjustment;
        } else {
            view_angle = actor->facing + ANGLE_HALF_TURN;
        }
    }
    controls->view.camera_rotation.parts.viewAngle = view_angle;
    view_mask = (u16)controls->view.camera_rotation.parts.viewAngle;
    controls->view.camera_rotation.parts.viewAngle = (view_mask + ANGLE_FULL_TURN) & ANGLE_MASK;
    turn_size = abs(angle_delta);
    if (turn_size >= 0xA0) {
        if (ground_height <= (motion->z.w.i + 2)) {
            if (actor->speed > 0xC0000) {
                spawn_person_radial_effects(motion);
            }
        }
    }
    if (town_actor_control.collider.contact_counts[0] != 0) {
        motion->velocity_z.v = 0;
        copy_z_to_collision_motion((motion));
    }
    if (motion->z.w.i > ground_height) {
        motion->z.w.i = ground_height;
        if (motion->velocity_z.v >= 0) {
            motion->velocity_z.v = 0;
        }
        if (actor->flags & 1) {
            spawn_person_radial_effects(motion);
        }
        motion_adjustment = -2;
        motion_flags = actor->flags & motion_adjustment;
    } else {
        motion_flags = actor->flags | 1;
    }
    actor->flags = motion_flags;
    if ((controls->pressed_buttons & PAD_TRIANGLE) && (ground_height == motion->z.w.i)) {
        motion->velocity_z.v = WORLD_UNITS(-20);
    }
    motion->velocity_z.v += WORLD_UNITS(2);
    switch (actor->state) {
    case KEIMA_PLAYER_STANDS:
        actor->facing = 3 * ANGLE_QUARTER_TURN;
        motion->z.v = 0;
        progress->checkpoint_index = 0;
        progress->lap_count = 0;
        controls->view.camera_rotation.parts.viewAngle = 3 * ANGLE_QUARTER_TURN;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        break;
    case KEIMA_PLAYER_SETS_OFF:
        controls->view.camera_rotation.parts.viewAngle = ((0x20 - course->timer) << 5) + 0xC00;
        actor->facing = 3 * ANGLE_QUARTER_TURN;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        break;
    case KEIMA_PLAYER_GALLOPS:
        controls->view.camera_rotation.parts.viewAngle = (0x10 - course->timer) << 5;
        wait_stage = progress->lap_count;
        if (wait_stage < 4) {
            course->times[wait_stage]++;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        break;
    case KEIMA_PLAYER_RACES:
        prev_stage = progress->lap_count;
        advance_path_waypoint(motion, progress);
        record_race_track_finisher_after_four_laps(course, progress, 0);
        if (progress->lap_count != prev_stage) {
            s32 *best_time;

            best_time = &GAME_STATE->keima_best_time;
            stage_time = course->times[prev_stage];
            if (stage_time < *best_time) {
                *best_time = stage_time;
                course->times[4] = stage_time;
                set_resident_bit(F_sbs10_pad30); /* a new best time for one lap */
            }
        }
        active_stage = progress->lap_count;
        if (active_stage < 4) {
            elapsed_time = course->times[active_stage]++;
            if (elapsed_time >= 0x7530) {
                course->times[progress->lap_count] = 0x7530;
            }
        }
        break;
    case KEIMA_PLAYER_LEAVES:
        event_params = race_track_exit_map_change;
        reserve_tw_mon_load(2);
        change_map(&event_params);
        actor->state++;
    }
    angle_base = actor->facing - 0x1500;
    angle_value = controls->view.camera_rotation.parts.viewAngle;
    sprite_angle = angle_value - angle_base;
    angle_delta = (sprite_angle & ANGLE_MASK) >> DIRECTION_SHIFT;
    actor->facing = (actor->facing + 0x2000) & ANGLE_MASK;
    if (actor->facing_sector != angle_delta) {
        if (sprite->frameTable != 0) {
            texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(sprite, actor->direction_frames[angle_delta], sprite->frame_index, 0);
        }
        actor->facing_sector = angle_delta;
    }
    if (dir_sprite_flag[angle_delta] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }
    step_actor_animation(sprite, 0);
    copy_object_position_and_velocity(&town_position_reference_state, motion);
    town_position_reference_state.z.v = 0;
}
