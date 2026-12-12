#include "sdk/libc.h"
#include "shared/game_state.h"
#include "common.h"
#include "town/minigame/keima.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "m2c_compat.h"
#include "records/Rec_D_80100D98.h"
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

typedef struct {
    s32 w[5];
} Blk20;

typedef struct InputRecord InputRecord;
#include "engine/texture.h"
#include "town/player.h"
#include "town/map/object.h"
struct IntVector3;                       /* extern */
#include "town/player/clear_global_slot_n_5_copy_source_slot_n_2_global_slot_n_2_api.h"                      /* extern */
#include "town/scene/secondary_object_list_g00528.h"
extern Rec_D_80100D98 town_position_reference_state;
extern u8 dir_sprite_flag[];
extern M2C_UNK race_track_exit_map_change;
#include "records/Rec_D_800FE490.h"
#include "shared/minigame_body.h"
#include "town/scene/collision.h"

/* Updates movement, jumping, course progress, and sprite orientation from player input. */
void update_player_minigame_motion(TownPlayerRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    ObjectPosition ground_probe;
    Blk20 event_params;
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
    s32 state;
    s32 held_buttons;
    s32 angle_delta;
    s32 heading_or_speed;
    s32 view_error;
    s32 turn_size;
    s32 motion_flags;
    u16 elapsed_time;
    GameWork *controls;
    MinigameProgressPair16 *progress;
    KeimaState *course;

    controls = &g_game_work;
    course = actor->course;
    progress = &actor->progress;
    apply_actor_control_offsets(motion);
    update_record_overlap_node(&town_motion_list);
    add_motion_deltas_to_position(motion);
    motion->x.v = (s32) (motion->x.v + actor->impulse_x);
    motion->y.v = (s32) (motion->y.v + actor->impulse_y);
    actor->impulse_x = (s32) (actor->impulse_x >> 1);
    actor->impulse_y = (s32) (actor->impulse_y >> 1);
    ground_probe = *motion;
    course_type = course->runner_zone[0];
    if ((course_type == 2) || (course_type == 6)) {
        ground_probe.z.v = 0xFE000000;
    }
    ground_height = query_lowered_transform_position(&ground_probe);
    if ((ground_height << 0x10) > 0) {
        ground_height = 0;
    }
    if ((controls->pressed_buttons & 0x20) && (actor->speed <= 0x200000)) {
        spawn_person_radial_effects(motion);
        actor->speed = (s32) (actor->speed + 0x80000);
    }
    if (controls->pressed_buttons & 0x40) {
        motion_adjustment = actor->speed;
        if (motion_adjustment >= (s32) 0xFFE00000) {
            actor->speed = (s32) (motion_adjustment + 0xFFF80000);
        }
    }
    held_buttons = controls->buttons;
    if (held_buttons & 0x20) {
        speed = actor->speed;
        if (speed < 0) {
            actor->speed = (s32) (speed + 0x20000);
        } else if (speed <= 0xFFFFF) {
            actor->speed = (s32) (speed + 0x18000);
        }
    } else if (held_buttons & 0x40) {
        speed = actor->speed;
        if (speed > 0) {
            actor->speed = (s32) (speed + 0xFFFE0000);
        } else if (speed > (s32) 0xFFF00000) {
            actor->speed = (s32) (speed + 0xFFFE8000);
        }
    }
    speed = actor->speed;
    if (speed < (s32) 0xFFFF0000) {
        actor->speed = (s32) (speed + 0x10000);
    } else if (speed > 0x10000) {
        actor->speed = (s32) (speed - 0x10000);
    } else {
        actor->speed = 0;
    }
    held_buttons = controls->buttons;
    if (held_buttons & 0x8000) {
        heading_or_speed = (u16)actor->facing + 0x20;
        actor->facing = heading_or_speed & 0xFFF;
    } else if (held_buttons & 0x2000) {
        heading_or_speed = (u16)actor->facing + 0xFE0;
        actor->facing = heading_or_speed & 0xFFF;
    }
    motion->velocity_x.v =
        (rsin(actor->facing) * ((s32) actor->speed >> 0xC));
    motion->velocity_y.v =
        (rcos(actor->facing) * ((s32) actor->speed >> 0xC));
    angle_base = controls->view.camera_rotation.parts.viewAngle - 0x800;
    angle_value = actor->facing;
    angle_delta = angle_value - angle_base;
    for (;;) {
        if (angle_delta >= 0x801) {
            angle_delta -= 0x1000;
            continue;
        }
        if (angle_delta < -0x800) {
            angle_delta += 0x1000;
            continue;
        }
        break;
    }
    motion_adjustment = 0x30000;
    heading_or_speed = actor->speed;
    motion_adjustment |= 0xFFFF;
    heading_or_speed = abs(heading_or_speed);
    motion_adjustment = motion_adjustment < heading_or_speed;
    if (motion_adjustment && (controls->buttons & 0xA000)) {
        if (angle_delta < -0x180) {
            view_angle = actor->facing + 0x980;
        } else if (angle_delta >= 0x181) {
            view_angle = actor->facing + 0x680;
        } else if (angle_delta < 0) {
            view_angle = (u16) controls->view.camera_rotation.parts.viewAngle - 0x10;
        } else if (angle_delta > 0) {
            view_angle = (u16) controls->view.camera_rotation.parts.viewAngle + 0x10;
        } else {
            view_angle = actor->facing + 0x800;
        }
    } else {
        view_error = abs(angle_delta);
        if (view_error >= 8) {
            motion_adjustment = angle_delta >> 3;
            view_angle = (u16) controls->view.camera_rotation.parts.viewAngle + motion_adjustment;
        } else {
            view_angle = actor->facing + 0x800;
        }
    }
    controls->view.camera_rotation.parts.viewAngle = view_angle;
    {
    s32 view_mask;
    view_mask = (u16)controls->view.camera_rotation.parts.viewAngle;
    controls->view.camera_rotation.parts.viewAngle = (s16) ((view_mask + 0x1000) & 0xFFF);
    }
    turn_size = abs(angle_delta);
    if (turn_size >= 0xA0) {
        if (ground_height <= (motion->z.w.i + 2)) {
            if (actor->speed > 0xC0000) {
                spawn_person_radial_effects(motion);
            }
        }
    }
    if (town_actor_control.collider.pending_flags[0] != 0) {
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
    if ((controls->pressed_buttons & 0x10) && (ground_height == motion->z.w.i)) {
        motion->velocity_z.v = -0x140000;
    }
    motion->velocity_z.v = (motion->velocity_z.v + 0x20000);
    state = actor->state;
    switch (state) {
    case 0:
        actor->facing = 0xC00;
        motion->z.v = 0;
        progress->checkpoint_index = 0;
        progress->lap_count = 0;
        controls->view.camera_rotation.parts.viewAngle = 0xC00;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        break;
    case 1:
        controls->view.camera_rotation.parts.viewAngle = (s16) (((0x20 - course->timer) << 5) + 0xC00);
        actor->facing = 0xC00;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        break;
    case 2:
        controls->view.camera_rotation.parts.viewAngle = (s16) ((0x10 - course->timer) << 5);
        wait_stage = progress->lap_count;
        if (wait_stage < 4) {
            course->times[wait_stage] = course->times[wait_stage] + 1;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        break;
    case 3:
        prev_stage = progress->lap_count;
        advance_path_waypoint(motion, progress);
        fill_eligible_negative_slots(course, progress, 0);
        if (progress->lap_count != prev_stage) {
            s32 *best_time;

            best_time = &GAME_STATE->keima_best_time;
            stage_time = course->times[prev_stage];
            if (stage_time < *best_time) {
                *best_time = (s32) stage_time;
                course->times[4] = stage_time;
                set_resident_bit(0x596);
            }
        }
        active_stage = progress->lap_count;
        if (active_stage < 4) {
            elapsed_time = course->times[active_stage];
            course->times[active_stage] = elapsed_time + 1;
            if ((s16) elapsed_time >= 0x7530) {
                course->times[progress->lap_count] = 0x7530;
            }
        }
        break;
    case 4:
        event_params = *(Blk20 *) &race_track_exit_map_change;
        reserve_tw_mon_load(2);
        change_map(&event_params);
        actor->state = (s16) ((u16) actor->state + 1);
    }
    {
        s32 sprite_angle;
        angle_base = (s32) actor->facing - 0x1500;
        angle_value = controls->view.camera_rotation.parts.viewAngle;
        sprite_angle = angle_value - angle_base;
        angle_delta = (sprite_angle & 0xFFF) >> 9;
    }
    actor->facing = (actor->facing + 0x2000) & 0xFFF;
    if (actor->facing_sector != angle_delta) {
        if (sprite->frameTable != 0) {
            texture_handle_installs_selected_animation_frame_secondary_pointer_updates_animation_flags(sprite, actor->direction_frames[angle_delta], sprite->frame_index, 0);
        }
        actor->facing_sector = (s16) angle_delta;
    }
    if (dir_sprite_flag[angle_delta] != 0) {
        sprite->flags |= 1;
    } else {
        sprite->flags &= 0xFFFE;
    }
    step_actor_animation(sprite, 0);
    copy_object_position_and_velocity((struct ObjectPosition *)(&town_position_reference_state), motion);
    ((&town_position_reference_state))->unk_08 = 0;
}
