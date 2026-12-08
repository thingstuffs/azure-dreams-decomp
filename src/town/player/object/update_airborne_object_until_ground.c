#include "town/player/position_handlers.h"
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "town/player/coordinates.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/object.h"
struct TownObj;
struct TownVec;

/* Updates a town object based on its computed threshold and the global flag. */
void update_airborne_object_until_ground(TownPlayerRecord *context, ObjectPosition *object, struct SpriteFrameState *sprite)
{
    s16 threshold;
    struct TownVec **threshold_data;

    resolve_collision_axis_order(object);
    store_input_angle(context);
    accelerate_toward_input_keep_speed(object);
    threshold_data = &position_query_scratch;
    threshold = query_capped_surface_height(object, threshold_data);

    if (object->z.w.i >= threshold) {
        set_height_and_slope_velocity(object, threshold, threshold_data);
        initialize_scene_action_record(context, object, sprite);
        return;
    }

    if (town_actor_control.collider.pending_flags[1] != 0) {
        object->velocity_z.v = 0;
        copy_z_to_collision_motion(object);
        initialize_scene_action_record(context, object, sprite);
    } else {
        add_vertical_gravity(object);
    }
}
