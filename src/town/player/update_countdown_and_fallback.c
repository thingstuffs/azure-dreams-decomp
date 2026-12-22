#include "common.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"




/* Updates the object and decrements its countdown if its state is unchanged. */
void update_countdown_and_fallback(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    void *previous_state;

    previous_state = player->action_callback;
    dispatch_actor_interaction_actions(player, position, sprite);
    if (previous_state == player->action_callback) {
        player->timer--;
        if ((s16)player->timer <= 0) {
            initialize_scene_action_record(player, position, sprite);
        }
    }
}
