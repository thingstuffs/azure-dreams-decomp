#include "town/player.h"
#include "shared/object_node.h"
#include "common.h"
#include "town/player/suspend_player_action.h"
#include "shared/game_work.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "shared/entity.h"
#include "shared/pad_state.h"

/* Handle interaction input; if the action did not change and square is held, stop the player and try to open the item
 * menu. */
void update_player_interactions_and_item_menu(TownPlayerRecord *player, ObjectPosition *position,
                                              SpriteFrameState *sprite) {
    void (*saved_action)();
    GameWork *game_work;

    game_work = &g_game_work;
    saved_action = player->action_callback;
    dispatch_actor_interaction_actions(player, position, sprite);
    if ((saved_action == player->action_callback) &&
        (game_work->controller.held & PAD_SQUARE)) {
        clear_object_velocity(position);
        sync_collision_motion_xyz(position);
        if (create_item_menu_unless_minigame(&NODE_HEADER(player)->next) != NULL) {
            suspend_player_action(player, position, sprite);
        }
    }
}
