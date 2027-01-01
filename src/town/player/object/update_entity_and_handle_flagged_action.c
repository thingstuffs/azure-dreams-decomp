#include "town/player/action_initializers.h"
#include "town/player.h"
#include "shared/object_node.h"
#include "common.h"
#include "town/player/suspend_player_action.h"
#include "shared/game_work.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "shared/entity.h"
#include "shared/pad_state.h"

/* Standing player: unless another action starts, Square tries to open the item menu, else the timer runs down to
 * start_player_idle_standing. */
void update_standing_player_and_item_menu(TownPlayerRecord *player, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    void (*previous_action)();
    GameWork *game_work;

    game_work = &g_game_work;
    previous_action = player->action_callback;
    dispatch_actor_interaction_actions(player, position, sprite);
    if (previous_action == player->action_callback) {
        if (game_work->controller.held & PAD_SQUARE) {
            clear_object_velocity(position);
            sync_collision_motion_xyz(position);
            if (create_item_menu_unless_minigame(&NODE_HEADER(player)->next) != NULL) {
                suspend_player_action(player, position, sprite);
                return;
            }
        } else {
            player->timer--;
            if (player->timer <= 0) {
                start_player_idle_standing(player, position, sprite);
            }
        }
    }
}
