#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "town/player.h"

#include "shared/sprite_frame_state.h"
#include "town/player/record.h"

/* Initialize the record from fixed data and apply its update parameters. */
void initialize_record_with_update_parameters(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(position_interaction_direction_frames, player, sprite);
    set_player_travel_timing(player, (position), sprite);
}
