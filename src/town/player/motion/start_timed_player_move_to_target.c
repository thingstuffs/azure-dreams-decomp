#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"

#include "shared/entity.h"
#include "shared/runtime_dispatch.h"
#include "town/player/motion.h"
#include "town/player/state.h"

/* Starts a move toward the target over 32 updates with frame set 2, after clearing the slot's motion ID. */
void start_timed_player_move_to_target(TownPlayerRecord *player, struct ObjectPosition *position,
                                       struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[2], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = &move_player_toward_target_with_timer;
    player->timer = 32;
}
