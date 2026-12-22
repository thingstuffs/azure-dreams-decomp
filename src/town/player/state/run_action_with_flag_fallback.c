#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/player.h"
#include "town/player/state.h"



/* Run the fallback handler if the value stays unchanged and either 0x6000 flag is set. */
void run_action_with_flag_fallback(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    void *previous_action;

    previous_action = player->action_callback;
    dispatch_actor_interaction_actions(player, position, sprite);
    if ((previous_action == player->action_callback) && (sprite->flags & SPRITE_ANIM_DONE)) {
        initialize_scene_action_record(player, position, sprite);
    }
}
