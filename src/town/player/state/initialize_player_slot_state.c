#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/object_index_slots.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/state.h"
#include "town/player/motion.h"






/* Initialize the record from linked data, clear its slot flag, and reset its handler and value. */
void initialize_player_slot_state(TownPlayerRecord *record, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(record->handler_entries[5], record, sprite);
    object_index_slots[record->slot].motion_id = 0;
    record->sub_callback = forward_player_motion_state;
    record->facing = 0;
}
