#include "shared/position_query.h"
struct TownPlayerRecord;
#include "town/event/mesh_motion.h"
#include "common.h"
#include "town/event/motion_step_data.h"
#include "town/event/saved_motion_data.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "town/player/coordinates.h"
#include "town/event.h"
#include "sdk/libgte.h"
#include "town/event/motion.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/event/target_record_angles_g00590.h"
#include "town/player/ground_input_fallback_g00532.h"
struct TownObj;
struct TownVec;

extern void initialize_record_with_pointer_and_code(void *controller, void *object, struct SpriteFrameState *sprite);


/* Updates input-driven motion and handles object action transitions. */
void update_input_motion_and_action(TownPlayerRecord *controller, ObjectPosition *object, struct SpriteFrameState *sprite) {
    struct SpriteFrameState *saved_arg;
    GameWork *buttons;
    PositionRotationPair *position;
    s16 angle;
    s32 wave;
    s32 rise;

    saved_arg = sprite;
    buttons = &g_game_work;
    resolve_collision_axis_order(object);
    apply_velocity_friction(object);
    angle = query_capped_surface_height(object, &position_query_scratch);
    if (angle - object->z.w.i >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(controller, object, saved_arg);
            town_saved_motion_pointer = 0;
            return;
        }
    } else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity(object, angle, &position_query_scratch);
    }

    if (((buttons->pressed_buttons) & 0x40) && town_orbit_radius >= 0x800) {
        initialize_record_with_pointer_and_code(controller, object, saved_arg);
        town_saved_motion_pointer = 0;
        return;
    }

    if (buttons->buttons & 0x2000) {
        if (town_motion_x_step < 0x100) {
            town_motion_x_step = (u16)town_motion_x_step + 8;
        } else {
            town_motion_x_step = 0x100;
        }
    }
    if (buttons->buttons & 0x8000) {
        if (town_motion_x_step < -0xFF) {
            town_motion_x_step = -0x100;
        } else {
            town_motion_x_step = (u16)town_motion_x_step - 8;
        }
    }
    if (buttons->buttons & 0x4000) {
        if (town_motion_y_step < 0x100) {
            town_motion_y_step = (u16)town_motion_y_step + 8;
        } else {
            town_motion_y_step = 0x100;
        }
    }
    if (buttons->buttons & 0x1000) {
        if (town_motion_y_step < -0xFF) {
            town_motion_y_step = -0x100;
        } else {
            town_motion_y_step = (u16)town_motion_y_step - 8;
        }
    }

    position = &town_event_motion_pair;
    wave = rcos(position->angle - 0x400);
    *(s32 *)position += 0x500000 - (wave << 10);
    rise = town_orbit_radius;
    controller->facing = position->angle;

    if (rise < 0x800) {
        town_orbit_radius = rise + 0x80;
    } else {
        town_orbit_radius = 0x800;
    }
    if (town_mesh_scale < 0x1000) {
        town_mesh_scale = (u16)town_mesh_scale + 0x100;
    } else {
        town_mesh_scale = 0x1000;
    }
    update_positions_from_origin(object);
}
