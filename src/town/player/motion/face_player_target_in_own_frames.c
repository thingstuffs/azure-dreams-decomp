#include "shared/town_handler.h"
#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/position.h"
#include "town/player/motion.h"
#include "town/player/position.h"
#include "shared/sprite_frame_state.h"

/* Turns the player toward the target with frame set 5, clears the slot's motion ID and sets
 * forward_player_motion_state. */
void face_player_target_in_own_frames(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[5], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = &forward_player_motion_state;
    player->facing = get_heading_to_point(
        player->target_x_or_item_subtype,
        player->target_y_or_item_kind,
        position);
}
