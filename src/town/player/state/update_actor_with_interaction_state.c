#include "shared/town_handler.h"
#include "town/player/state.h"
#include "shared/position_query.h"
struct TownPlayerRecord;
#include "common.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "town/player/coordinates.h"
#include "town/player.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"
#include "town/player/begin_town_player_actions.h"
#include "shared/pad_state.h"
#include "town/map/surface_queries.h"

/* Timed player action: start a fall if the ground drops, let Triangle start a jump, and at the end stand or, by
 * the mode of the selected collider, start carrying. */
void update_actor_with_interaction_state(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 ground_height;
    s16 countdown;
    GameWork *game_work = &g_game_work;
    struct SVECTOR **slope_vector;

    resolve_collision_axis_order(position);
    apply_velocity_friction(position);
    slope_vector = &position_query_scratch;
    ground_height = query_capped_surface_height(position, slope_vector);
    if ((ground_height - position->z.w.i) >= 4) {
        if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
            initialize_action_object(player, position, sprite);
            return;
        }
    } else if (town_actor_control.collider.contact_counts[CONTACT_MAX_Z] == 0) {
        set_height_and_slope_velocity(position, ground_height, slope_vector);
    }
    countdown = player->timer - 1;
    player->timer = countdown;
    if (countdown < 0) {
        if (town_actor_control.collider.head.selected != NULL) {
            if (town_actor_control.collider.head.selected->mode == COLLIDER_FACE_AND_STAND) {
                start_player_standing(player, position, sprite);
                return;
            }
        }
        begin_town_player_carry(player, position, sprite);
        return;
    }
    if (game_work->controller.pressed & PAD_TRIANGLE) {
        begin_town_player_jump(player, position, sprite);
    }
}
