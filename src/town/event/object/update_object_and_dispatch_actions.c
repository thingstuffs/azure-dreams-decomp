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
struct SVECTOR;



/* Update the player in a timed ground action: fall off a drop or follow the slope, and leave it on time-out, a
 * direction input or Triangle. */
void update_player_slide_until_timer_or_input(TownPlayerRecord *timer_obj, ObjectPosition *position, SpriteFrameState *sprite) {
    GameWork *state = &g_game_work;
    s16 next_value;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    next_value = query_capped_surface_height(position, &position_query_scratch);

    if ((next_value - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[1] == 0) {
            initialize_action_object(timer_obj, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[1] == 0) {
        set_height_and_slope_velocity(position, next_value, &position_query_scratch);
    }

    timer_obj->timer--;
    if (timer_obj->timer < 0) {
        start_player_standing(timer_obj, position, sprite);
        return;
    }

    if (state->buttons & PAD_DIRECTIONS) {
        initialize_motion_action(timer_obj, position, sprite);
        return;
    }

    if (state->pressed_buttons & PAD_TRIANGLE) {
        begin_town_player_jump(timer_obj, position, sprite);
        return;
    }

    update_orbit_and_draw_effects(position);
}
