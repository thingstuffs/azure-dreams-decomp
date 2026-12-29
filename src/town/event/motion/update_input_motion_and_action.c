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
#include "town/map/surface_queries.h"
struct TownObj;
struct SVECTOR;

/* Turn the player as the orbit and mesh grow and adjust the motion steps with directional input. Cross can switch
 * actions once the radius reaches 0x800. */
void update_player_with_orbit_effect_input(TownPlayerRecord *controller, ObjectPosition *position, struct SpriteFrameState *sprite) {
    GameWork *game_work;
    Fixed1616 *rotation;
    s16 surface_height;
    s32 wave;
    s32 orbit_radius;

    game_work = &g_game_work;
    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    surface_height = query_capped_surface_height(position, &position_query_scratch);
    if (surface_height - position->z.w.i >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            initialize_action_object(controller, position, sprite);
            town_saved_motion_pointer = 0;
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity(position, surface_height, &position_query_scratch);
    }

    if ((game_work->controller.pressed & PAD_CROSS) && town_orbit_radius >= 0x800) {
        initialize_record_with_pointer_and_code(controller, position, sprite);
        town_saved_motion_pointer = 0;
        return;
    }

    if (game_work->controller.held & PAD_RIGHT) {
        if (town_motion_x_step < 0x100) {
            town_motion_x_step += 8;
        } else {
            town_motion_x_step = 0x100;
        }
    }
    if (game_work->controller.held & PAD_LEFT) {
        if (town_motion_x_step < -0xFF) {
            town_motion_x_step = -0x100;
        } else {
            town_motion_x_step -= 8;
        }
    }
    if (game_work->controller.held & PAD_DOWN) {
        if (town_motion_y_step < 0x100) {
            town_motion_y_step += 8;
        } else {
            town_motion_y_step = 0x100;
        }
    }
    if (game_work->controller.held & PAD_UP) {
        if (town_motion_y_step < -0xFF) {
            town_motion_y_step = -0x100;
        } else {
            town_motion_y_step -= 8;
        }
    }

    rotation = &town_motion_orbit_angle;
    wave = rcos(rotation->w.i - ANGLE_QUARTER_TURN);
    rotation->v += 0x500000 - (wave << 10);
    orbit_radius = town_orbit_radius;
    controller->facing = rotation->w.i;

    if (orbit_radius < 0x800) {
        town_orbit_radius = orbit_radius + 0x80;
    } else {
        town_orbit_radius = 0x800;
    }
    if (town_mesh_scale < ONE) {
        town_mesh_scale += 0x100;
    } else {
        town_mesh_scale = ONE;
    }
    update_orbit_and_draw_effects(position);
}
