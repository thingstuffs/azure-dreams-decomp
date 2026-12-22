#include "shared/position_query.h"
struct TownPlayerRecord;
#include "common.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "town/player/coordinates.h"
#include "town/event.h"
#include "town/event/object.h"
#include "town/player/motion.h"
#include "town/player/position.h"
#include "town/player/ground_input_fallback_g00532.h"
#include "town/player.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"
#include "shared/pad_state.h"

struct TownObj;
struct TownVec;



/* Update the object and dispatch actions based on its value, timer, and state flags. */
void update_object_and_dispatch_actions(TownPlayerRecord *timer_obj, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *state = &g_game_work;
    s16 next_value;
    u16 timer;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    next_value = query_capped_surface_height(position, &position_query_scratch);

    if ((next_value - position->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(timer_obj, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity(position, next_value, &position_query_scratch);
    }

    timer_obj->timer--;
    if ((s16)timer_obj->timer < 0) {
        initialize_scene_action_record(timer_obj, position, sprite);
        return;
    }

    if (((u32)state->buttons) & PAD_DIRECTIONS) {
        initialize_motion_action(timer_obj, position, sprite);
        return;
    }

    if (((u32)state->pressed_buttons) & PAD_TRIANGLE) {
        initialize_actor_action_state(timer_obj, position, sprite);
        return;
    }

    update_positions_from_origin(position);
}
