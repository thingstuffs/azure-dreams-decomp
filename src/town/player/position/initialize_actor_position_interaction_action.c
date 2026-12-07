#include "common.h"
#include "shared/town_handler_entries.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/position.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h"  /* extern */



/* Set the record field to six, reset and initialize it, and assign its handler. */
void initialize_actor_position_interaction_action(TownPlayerRecord *record, ObjectPosition *unused_position, struct SpriteFrameState *setup_value) {
    record->step_sound_timer = 6;
    store_input_angle(record);
    dispatch_selected_entry_if_nonzero(position_interaction_direction_frames, record, setup_value);
    record->action_callback = update_actor_position_and_interaction;
}
