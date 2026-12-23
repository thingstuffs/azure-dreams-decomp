#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"


#include "shared/entity.h"
#include "shared/runtime_dispatch.h"
#include "town/player/motion.h"
#include "town/player/state.h"

/* Updates the object using its linked data, clears its slot flag, and resets its state. */
void reset_player_slot_state(TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[2], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = &move_player_toward_target_with_timer;
    player->timer = 0x20;
}
