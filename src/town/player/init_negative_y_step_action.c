#include "town/player/turn_actions.h"
#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/object.h"
#include "town/player/action_initializers.h"

/*
 * Selects the player's direction frame set 6, clears the slot's motion ID and installs step_actor_minus_y_for_timer
 * with a timer of 32.
 */
void init_negative_y_step_action(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[6], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = step_actor_minus_y_for_timer;
    player->timer = 32;
}
