#include "town/player/position_handlers.h"
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "town/player/coordinates.h"
#include "town/player.h"
#include "town/player/position.h"
#include "town/player/object.h"
#include "town/map/surface_queries.h"
struct SVECTOR;

/* Steers the airborne player under gravity and returns to standing on reaching the surface or when contact_counts[1]
 * of the collider is not zero. */
void update_airborne_object_until_ground(TownPlayerRecord *player, ObjectPosition *position,
                                         struct SpriteFrameState *sprite) {
    s16 threshold;
    struct SVECTOR **slope_vector;

    resolve_collision_axis_order(position);
    store_input_angle(player);
    accelerate_toward_input_with_speed_cap(position);
    slope_vector = &position_query_scratch;
    threshold = query_capped_surface_height(position, slope_vector);

    if (position->z.w.i >= threshold) {
        set_height_and_slope_velocity(position, threshold, slope_vector);
        start_player_standing(player, position, sprite);
        return;
    }

    if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
        position->velocity_z.v = 0;
        copy_z_to_collision_motion(position);
        start_player_standing(player, position, sprite);
    } else {
        add_vertical_gravity(position);
    }
}
