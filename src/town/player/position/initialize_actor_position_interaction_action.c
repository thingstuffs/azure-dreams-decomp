#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/position.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"




/* Set the record field to six, reset and initialize it, and assign its handler. */
void initialize_actor_position_interaction_action(TownPlayerRecord *record, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    record->step_sound_timer = 6;
    store_input_angle(record);
    dispatch_selected_entry_if_nonzero(position_interaction_direction_frames, record, sprite);
    record->action_callback = update_actor_position_and_interaction;
}
