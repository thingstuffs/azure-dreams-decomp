#include "common.h"
#include "shared/town_handler_entries.h"
#include "town/player.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h"              /* extern */
#include "shared/sprite_frame_state.h"
#include "town/player/record.h"

/* Initialize the record from fixed data and apply its update parameters. */
void initialize_record_with_update_parameters(TownPlayerRecord *record, ObjectPosition *update_value, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(position_interaction_direction_frames, record, sprite);
    set_player_travel_timing(record, (update_value), sprite);
}
