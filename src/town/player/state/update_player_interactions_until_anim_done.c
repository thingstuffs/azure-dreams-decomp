#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/player.h"
#include "town/player/state.h"

/* Handle interaction input; if the action did not change and the animation is done, call
 * start_player_standing. */
void update_player_interactions_until_anim_done(TownPlayerRecord *player, ObjectPosition *position,
                                                SpriteFrameState *sprite) {
    void (*previous_action)();

    previous_action = player->action_callback;
    dispatch_actor_interaction_actions(player, position, sprite);
    if ((previous_action == player->action_callback) && (sprite->flags & SPRITE_ANIM_DONE)) {
        start_player_standing(player, position, sprite);
    }
}
