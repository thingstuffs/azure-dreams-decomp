#include "town/player/position_handlers.h"
#include "shared/position_query.h"
#include "common.h"
#include "shared/entity.h"
#include "town/player/coordinates.h"
#include "town/player.h"
#include "town/player/object.h"

#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/position/handle_resolves_movement_collisions_along_one_axis_using_boundary_probes_tile_api.h"
#include "shared/sprite_frame_state.h"
#include "town/player/position.h"
#include "town/map/surface_queries.h"

/* Apply gravity until the player reaches the surface, then set ground height and start an upward bounce at four
 * units per update. */
void update_actor_and_select_ground_handler(TownPlayerRecord *player, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    s16 threshold;

    resolve_collision_axis_order(position);
    threshold = query_capped_surface_height(position, &position_query_scratch);
    if (position->z.w.i >= threshold) {
        set_height_and_slope_velocity((position), threshold, &position_query_scratch);
        start_ground_motion_adjust(player, position, sprite);
        return;
    }
    add_vertical_gravity(position);
}
