#include "town/player/position_handlers.h"
/* Recovered retail twin. */
#include "common.h"
#include "shared/object_index_slots.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player/object.h"
#include "town.h"
#include "town/player/motion.h"


/*
 * Selects player_halfway_move_direction_frames, clears the indexed object slot and entity motion fields, and installs
 * move_player_halfway_to_target with count 0x14.
 */
void init_player_halfway_move_action(TownPlayerRecord *object, ObjectPosition *context, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(&player_halfway_move_direction_frames, object, sprite);
    object_index_slots[object->slot].motion_id = 0;
    object->timer = 0x14;
    clear_object_velocity((context));
    object->sub_callback = move_player_halfway_to_target;
}
