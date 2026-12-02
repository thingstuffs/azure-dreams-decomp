#include "common.h"
#include "shared/object_index_slots.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h"
#include "town/person/position.h"
#include "town/player/motion.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"

/* Clears the object slot flag, sets its handler, and updates its position-dependent value. */
void set_player_handler_and_position_value(TownPlayerRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(object->handler_entries[5], object, sprite);
    *((s8 *)(object_index_slots) + (object->slot * 8)) = 0;
    object->sub_callback = &forward_player_motion_state;
    object->facing = clamp_transform_coordinate_deltas(
        object->target_x,
        object->target_y,
        position);
}
