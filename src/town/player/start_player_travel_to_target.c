#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "town/player.h"

#include "shared/sprite_frame_state.h"
#include "town/player/record.h"

/* Starts the town player's way to the target: its frames and the time it takes (set_player_travel_timing). */
void start_player_travel_to_target(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(position_interaction_direction_frames, player, sprite);
    set_player_travel_timing(player, (position), sprite);
}
