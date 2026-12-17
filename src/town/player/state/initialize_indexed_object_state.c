#include "town/player/indexed_action_entries.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player/object_initialization_g00546.h"
#include "shared/object_index_slots.h"
#include "shared/town_handler.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "town/player.h"



/* Initializes object state and resets global state before processing the supplied context. */
void initialize_indexed_object_state(TownPlayerRecord *object, ObjectPosition *context, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(indexed_object_state_direction_frames, object, sprite);
    object_index_slots[1].motion_id = 0;
    object_index_slots[1].active = 0;
    object->sub_callback = tick_countdown_and_initialize_target;
    object->timer = 4;
    clear_object_velocity(context);
}
