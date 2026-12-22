#include "common.h"
#include "shared/position_views.h"
#include "town/player/state.h"
#include "town/player.h"




/* Installs update_actor_interaction_actions and sets the action counter to 0x13. */
void install_actor_interaction_handler(TownPlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    player->action_callback = update_actor_interaction_actions;
    player->timer = 0x13;
}
