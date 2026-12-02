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

struct TownObj;
struct TownVec;


extern void initialize_actor_action_state(struct TownPlayerRecord *, ObjectPosition *, struct SpriteFrameState *);
extern void apply_velocity_friction(ObjectPosition *);
extern void set_height_and_slope_velocity(ObjectPosition *obj, s32 base_value, struct TownVec **vec_ptr);

/* Update the object and dispatch actions based on its value, timer, and state flags. */
void update_object_and_dispatch_actions(TownPlayerRecord *timer_obj, ObjectPosition *object, SpriteFrameState *sprite) {
    GameWork *state = &g_game_work;
    s16 next_value;
    u16 timer;

    resolve_collision_axis_order(object);
    apply_velocity_friction(object);
    next_value = query_capped_surface_height(object, &position_query_scratch);

    if ((next_value - object->z.w.i) >= 4) {
        if (town_actor_control.collider.pending_flags[1] == 0) {
            initialize_action_object(timer_obj, object, sprite);
            return;
        }
    } else if (town_actor_control.collider.pending_flags[1] == 0) {
        set_height_and_slope_velocity(object, next_value, &position_query_scratch);
    }

    timer = timer_obj->timer - 1;
    timer_obj->timer = timer;
    if ((s16)timer < 0) {
        initialize_scene_action_record(timer_obj, object, sprite);
        return;
    }

    if (((u32)state->buttons) & 0xF000) {
        initialize_motion_action(timer_obj, object, sprite);
        return;
    }

    if (((u32)state->pressed_buttons) & 0x10) {
        initialize_actor_action_state(timer_obj, object, sprite);
        return;
    }

    update_positions_from_origin(object);
}
