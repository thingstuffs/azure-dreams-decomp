#include "town/player/position.h"
#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player.h"
#include "town/player/state.h"

/* Starts the town player's fall after a jump: direction frame set 8 and fall_player_until_ground. */
void start_player_fall(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                       struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[8], player, sprite);
    player->sub_callback = &fall_player_until_ground;
}
