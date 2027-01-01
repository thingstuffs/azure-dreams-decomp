#include "common.h"
#include "shared/entity.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"

/* Runs the fallback if the action is unchanged and the player does not move along x or y. */
void run_action_with_idle_fallback(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    void (*old_action)();

    old_action = player->action_callback;
    dispatch_actor_interaction_actions(player, position, sprite);
    if ((old_action == player->action_callback) && (position->velocity_x.v == 0) && (position->velocity_y.v == 0)) {
        start_player_standing(player, position, sprite);
    }
}
