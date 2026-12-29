#include "town/player/position_handlers.h"
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"
#include "town/map/surface_queries.h"

/* Moves the player over the ground until the timer runs out, then begins the attack; a fall starts where the ground drops away. */
void update_timed_ground_action(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 ground_height;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    ground_height = query_capped_surface_height(position, &position_query_scratch);
    if (ground_height - position->z.w.i >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            initialize_action_object(player, position, sprite);
            return;
        }
    } else {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            set_height_and_slope_velocity(position, ground_height, &position_query_scratch);
        }
    }

    player->timer--;
    if (player->timer < 0) {
        begin_town_attack(player, position, sprite);
    }
}
