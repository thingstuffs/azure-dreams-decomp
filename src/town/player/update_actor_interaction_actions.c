#include "shared/position_query.h"
#include "common.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "shared/position_views.h"
#include "town/player/coordinates.h"
#include "town.h"
#include "town/player.h"
#include "town/player/motion.h"
#include "town/player/position.h"
#include "town/player/state.h"
#include "town/shop.h"
#include "town/player/begin_town_player_actions.h"
#include "shared/pad_state.h"
#include "town/map/surface_queries.h"

/* Check collisions and apply friction before counting down. On SCENE_PLACE maps 37 through 41, skip the ground
 * and input checks. Elsewhere the player can fall, walk with a direction held or jump on Triangle. */
void update_actor_interaction_actions(TownPlayerRecord *self_arg, ObjectPosition *position, SpriteFrameState *sprite) {
    TownPlayerRecord *self;
    SpriteFrameState *sprite_alias;
    s16 ground_height;
    s16 countdown;
    s16 busy_countdown;
    GameWork *game_work;

    sprite_alias = sprite;
    game_work = &g_game_work;

    resolve_collision_axis_order(position);
    self = self_arg;

    apply_velocity_friction(position);
    if (is_in_monster_hut_map() == 0) {
        ground_height = query_capped_surface_height(position, &position_query_scratch);
        if ((ground_height - position->z.w.i) >= 4) {
            if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
                init_action_object(self, position, sprite_alias);
                return;
            }
        } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            set_height_and_slope_velocity(position, ground_height, &position_query_scratch);
        }
        countdown = self->timer - 1;
        self->timer = countdown;
        if (countdown >= 0) {
            if (game_work->controller.held & PAD_DIRECTIONS) {
                init_motion_action(self, position, sprite_alias);
                return;
            }
            if (game_work->controller.pressed & PAD_TRIANGLE) {
                begin_town_player_jump(self, position, sprite_alias);
                return;
            }
            return;
        }
    } else {
        busy_countdown = self->timer - 1;
        self->timer = busy_countdown;
        if (busy_countdown >= 0) {
            return;
        }
    }
    start_player_standing(self, position, sprite_alias);
}
