#include "town.h"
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
#include "shared/pad_state.h"
struct TownObj;
struct SVECTOR;

/* Updates input-driven motion and handles object action transitions. */
void update_player_with_orbit_effect_input(TownPlayerRecord *controller, ObjectPosition *position, struct SpriteFrameState *sprite) {
    GameWork *buttons;
    Fixed1616 *rotation;
    s16 angle;
    s32 wave;
    s32 rise;

    buttons = &g_game_work;
    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    angle = query_capped_surface_height(position, &position_query_scratch);
    if (angle - position->z.w.i >= 4) {
        if (town_actor_control.collider.contact_counts[1] == 0) {
            initialize_action_object(controller, position, sprite);
            town_saved_motion_pointer = 0;
            return;
        }
    } else if (town_actor_control.collider.contact_counts[1] == 0) {
        set_height_and_slope_velocity(position, angle, &position_query_scratch);
    }

    if ((buttons->pressed_buttons & PAD_CROSS) && town_orbit_radius >= 0x800) {
        initialize_record_with_pointer_and_code(controller, position, sprite);
        town_saved_motion_pointer = 0;
        return;
    }

    if (buttons->buttons & PAD_RIGHT) {
        if (town_motion_x_step < 0x100) {
            town_motion_x_step += 8;
        } else {
            town_motion_x_step = 0x100;
        }
    }
    if (buttons->buttons & PAD_LEFT) {
        if (town_motion_x_step < -0xFF) {
            town_motion_x_step = -0x100;
        } else {
            town_motion_x_step -= 8;
        }
    }
    if (buttons->buttons & PAD_DOWN) {
        if (town_motion_y_step < 0x100) {
            town_motion_y_step += 8;
        } else {
            town_motion_y_step = 0x100;
        }
    }
    if (buttons->buttons & PAD_UP) {
        if (town_motion_y_step < -0xFF) {
            town_motion_y_step = -0x100;
        } else {
            town_motion_y_step -= 8;
        }
    }

    rotation = &town_motion_orbit_angle;
    wave = rcos(rotation->w.i - 0x400);
    rotation->v += 0x500000 - (wave << 10);
    rise = town_orbit_radius;
    controller->facing = rotation->w.i;

    if (rise < 0x800) {
        town_orbit_radius = rise + 0x80;
    } else {
        town_orbit_radius = 0x800;
    }
    if (town_mesh_scale < 0x1000) {
        town_mesh_scale += 0x100;
    } else {
        town_mesh_scale = 0x1000;
    }
    update_orbit_and_draw_effects(position);
}
