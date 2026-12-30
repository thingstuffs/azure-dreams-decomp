#include "town/player/turn_actions.h"
#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/motion.h"
#include "town/player/state.h"
#include "shared/direction.h"

void init_three_quarter_turn_motion_action(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                           struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[5], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = forward_player_motion_state;
    player->facing = 3 * ANGLE_QUARTER_TURN;
}
