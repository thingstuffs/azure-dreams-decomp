#include "common.h"
#include "shared/entity.h"
#include "shared/town_handler_entries.h"
#include "town/player/input.h"
#include "town/player/state.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h" /* extern */
#include "town/player/position_handlers.h"



/* Initialize state and set the output pointer to the shared data. */
void initialize_input_driven_scene_object(TownPlayerRecord *outputData, ObjectPosition *state, struct SpriteFrameState *setupValue) {
    play_sound_by_height_range();
    state->velocity_z.v = 0xFFEF0000;
    dispatch_selected_entry_if_nonzero(input_object_direction_frames, outputData, setupValue);
    outputData->action_callback = update_town_object_from_input;
}
