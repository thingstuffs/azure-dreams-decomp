#include "shared/town_handler.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/town_handler_entries.h"
#include "town/player/input.h"
#include "town/player/state.h"

#include "town/player/position_handlers.h"
#include "dungeon/actor/object/initialize_action_object_type_three.h"



/* Initialize state and set the output pointer to the shared data. */
void initialize_input_driven_scene_object(TownPlayerRecord *record, ObjectPosition *position, SpriteFrameState *sprite) {
    play_sound_by_height_range();
    position->velocity_z.v = 0xFFEF0000;
    dispatch_selected_entry_if_nonzero(input_object_direction_frames, record, sprite);
    record->action_callback = update_town_object_from_input;
}
