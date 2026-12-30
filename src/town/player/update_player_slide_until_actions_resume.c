#include "town/player/position_handlers.h"
struct TownPlayerRecord;
#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/player/position.h"
#include "town/shop.h"
#include "town/map/surface_queries.h"

/* Keep the player on the ground or start a fall, outside special maps, and call install_actor_interaction_handler
 * when the timer runs out. */
void update_player_slide_until_actions_resume(TownPlayerRecord *player, ObjectPosition *position,
                                              SpriteFrameState *sprite) {
    s16 ground_height;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    if (is_in_monster_hut_map() == 0) {
        ground_height = query_capped_surface_height(position, &position_query_scratch);
        if (ground_height - position->z.w.i >= 4) {
            if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
                init_action_object(player, position, sprite);
                return;
            }
        } else {
            if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
                set_height_and_slope_velocity(position, ground_height, &position_query_scratch);
            }
        }
    }

    player->timer--;
    if (player->timer < 0) {
        install_actor_interaction_handler(player, position, sprite);
    }
}
