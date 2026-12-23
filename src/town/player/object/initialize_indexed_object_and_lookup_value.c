#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/object_index_slots.h"
#include "town/person/position.h"
#include "town/player/motion.h"
#include "town/player/object.h"
#include "town/player/record.h"


/* Clears the object's slot flag and initializes its state pointer and lookup result. */
void initialize_indexed_object_and_lookup_value(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(movement_interaction_direction_frames, player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = &forward_player_motion_state;
    player->facing = clamp_transform_coordinate_deltas(player->target_x, player->target_y, position);
}
