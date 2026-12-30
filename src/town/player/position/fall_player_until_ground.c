#include "shared/position_query.h"
#include "common.h"
#include "shared/entity.h"
#include "town/player/coordinates.h"
#include "town/player.h"
#include "town/player/position.h"

#include "town/player/compute_and_clamps_vector_based_adjustment_updates_town_api.h"
#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "shared/sprite_frame_state.h"
#include "town/map/surface_queries.h"

/* Let the player fall under gravity until passing below the surface, then land on it and return to standing. */
void fall_player_until_ground(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 limit;

    position->z.v += position->velocity_z.v;
    limit = query_capped_surface_height(position, &position_query_scratch);
    if (limit < position->z.w.i) {
        set_height_and_slope_velocity((position), limit, &position_query_scratch);
        stand_player_and_schedule_mode_dispatch(player, (position), sprite);
        return;
    }
    add_vertical_gravity(position);
}
