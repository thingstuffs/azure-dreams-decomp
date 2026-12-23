#include "shared/town_handler.h"
#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/position.h"
#include "town/player/motion.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"

/* Clears the object slot flag, sets its handler, and updates its position-dependent value. */
void set_player_handler_and_position_value(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[5], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = &forward_player_motion_state;
    player->facing = clamp_transform_coordinate_deltas(
        player->target_x,
        player->target_y,
        position);
}
