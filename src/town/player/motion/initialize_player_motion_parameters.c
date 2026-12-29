#include "town/player.h"
#include "common.h"
#include "shared/town_object.h"
#include "town/player/motion.h"
#include "shared/sprite_frame_state.h"




#include "town/player/call_the_handler_selects_nonzero_entry_g01123.h"



/* Select direction frame set 9 and set travel timing from the target distance and slot motion parameter. */
void initialize_player_motion_parameters(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[9], player, sprite);
    set_player_travel_timing(player, position, sprite);
}
