#include "common.h"
#include "town/minigame/tako_player_controls.h"
#include "town/player/action_initializers.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player.h"
#include "town/player/object.h"

/* Puts the player in the standing state, with standing frames and a timer of 84. */
void start_player_standing(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                           struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(standing_direction_frames, player, sprite);
    player->action_callback = &update_standing_player_and_item_menu;
    player->timer = 84;
}
