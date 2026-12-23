#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/state.h"
#include "town/player/motion.h"






/* Initialize the record from linked data, clear its slot flag, and reset its handler and value. */
void initialize_player_slot_state(TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[5], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = forward_player_motion_state;
    player->facing = 0;
}
