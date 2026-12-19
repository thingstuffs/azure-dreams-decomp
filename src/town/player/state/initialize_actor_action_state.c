#include "shared/town_handler.h"
#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/entity.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player/state.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"



/* Initializes an object and its associated state. */
void initialize_actor_action_state(TownPlayerRecord *record, ObjectPosition *position, SpriteFrameState *sprite) {
    play_sound_by_height_range();
    position->velocity_z.v = 0xFFEF0000;
    dispatch_selected_entry_if_nonzero(action_state_direction_frames, record, sprite);
    record->action_callback = update_actor_and_dispatch_state;
    record->timer = 0;
}
