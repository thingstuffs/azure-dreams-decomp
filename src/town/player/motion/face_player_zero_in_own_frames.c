#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/state.h"
#include "town/player/motion.h"

/* Select frame set 5, clear the slot's motion ID, set forward_player_motion_state and set the player's facing to 0. */
void face_player_zero_in_own_frames(TownPlayerRecord *player, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[5], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = forward_player_motion_state;
    player->facing = 0;
}
