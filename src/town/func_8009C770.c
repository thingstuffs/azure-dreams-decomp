/* Recovered retail twin. */
#include "town/player/turn_actions.h"
#include "common.h"
#include "town/player/scene_action_setup.h"
#include "shared/object_index_slots.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/motion.h"
#include "town/player/state.h"



void init_three_quarter_turn_motion_action(TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(object->handler_entries[5], object, sprite);
    object_index_slots[object->slot].motion_id = 0;
    object->sub_callback = forward_player_motion_state;
    object->facing = 0xC00;
}
