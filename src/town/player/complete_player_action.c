#include "town/player/initialize_record_with_handler_table_api.h"
#include "town/player/record.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "engine/node.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"


/* Take the player off the draw list, clear the motion ID and return to standing. */
void complete_player_action(TownPlayerRecord *actor, ObjectPosition *motionState, SpriteFrameState *sprite) {
    unlink_node_if_registered(actor);
    object_index_slots[actor->slot].motion_id = 0;
    stand_player_and_schedule_mode_dispatch(actor, motionState, sprite);
}
