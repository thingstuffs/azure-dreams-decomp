#include "shared/position_query.h"
#include "common.h"
#include "shared/entity.h"
#include "town/player/coordinates.h"
#include "town/player.h"
#include "town/player/position.h"

#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/initialize_record_with_handler_table_api.h"
#include "shared/sprite_frame_state.h"
#include "town/map/surface_queries.h"


/* Let the player fall under gravity until passing below the surface, then land on it and return to standing. */
void fall_player_until_ground(TownPlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 limit;

    motion->z.v += motion->velocity_z.v;
    limit = query_capped_surface_height(motion, &position_query_scratch);
    if (limit < motion->z.w.i) {
        set_height_and_slope_velocity((motion), limit, &position_query_scratch);
        stand_player_and_schedule_mode_dispatch(player, (motion), sprite);
        return;
    }
    add_vertical_gravity(motion);
}
