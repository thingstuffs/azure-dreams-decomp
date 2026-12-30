#include "town/player/stand_player_and_schedule_mode_dispatch.h"
#include "shared/position_query.h"
#include "common.h"
#include "town/player/coordinates.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/collision.h"
#include "town/map/surface_queries.h"

/* Conditionally refreshes object data before passing it to stand_player_and_schedule_mode_dispatch. */
void refresh_object_position_and_initialize(TownPlayerRecord *player, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    ObjectPosition *collider_position;

    if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] != 0) {
        collider_position = town_actor_control.collider.slots[CONTACT_MAX_Z]->position;
        if ((collider_position->velocity_x.v != 0) ||
            (collider_position->velocity_y.v != 0) ||
            (collider_position->velocity_z.v != 0)) {
            set_height_and_slope_velocity(position, query_capped_surface_height(position, &position_query_scratch),
                                          &position_query_scratch);
        }
    } else {
        set_height_and_slope_velocity(position, query_capped_surface_height(position, &position_query_scratch),
                                      &position_query_scratch);
    }
    stand_player_and_schedule_mode_dispatch(player, (position), sprite);
}
