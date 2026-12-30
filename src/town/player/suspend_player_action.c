#include "common.h"
#include "town/player/suspend_player_action.h"
#include "town/player.h"
#include "shared/town_object.h"
#include "shared/sprite_frame_state.h"

/* Makes the player idle, as when the item menu opens, and stores start_player_standing in
 * town_player_action_callback. */
void suspend_player_action(TownPlayerRecord *player, ObjectPosition *unused_position,
                           struct SpriteFrameState *unused_sprite) {
    player->action_callback = &noop_player_scene_action;
    town_player_action_callback = &start_player_standing;
}
