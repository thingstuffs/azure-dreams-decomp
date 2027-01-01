#include "shared/town_handler.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/object_index_slots.h"
#include "town/person/position.h"
#include "town/player/motion.h"
#include "town/player/object.h"
#include "town/player/record.h"

/* Turns the player toward the target: selects frames, clears the slot's motion ID and sets
 * forward_player_motion_state. */
void face_player_toward_target(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(movement_interaction_direction_frames, player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = &forward_player_motion_state;
    player->facing = get_heading_to_point(player->target_x_or_item_subtype, player->target_y_or_item_kind, position);
}
