#include "common.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"

/* Process player interactions and count down only if the action stays unchanged. Return to standing on timeout. */
void handle_interactions_until_idle_timeout(TownPlayerRecord *player, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    void (*previous_action)();

    previous_action = player->action_callback;
    dispatch_actor_interaction_actions(player, position, sprite);
    if (previous_action == player->action_callback) {
        player->timer--;
        if (player->timer <= 0) {
            start_player_standing(player, position, sprite);
        }
    }
}
