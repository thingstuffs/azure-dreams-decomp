#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/entity.h"
#include "shared/town_handler_entries.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "town/player/state.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h"  /* extern */


/* Initializes an object and its associated state. */
void initialize_actor_action_state(TownPlayerRecord *object, ObjectPosition *state, struct SpriteFrameState *sprite) {
    play_sound_by_height_range();
    state->velocity_z.v = 0xFFEF0000;
    dispatch_selected_entry_if_nonzero(action_state_direction_frames, object, sprite);
    object->action_callback = &update_actor_and_dispatch_state;
    object->timer = 0;
}
