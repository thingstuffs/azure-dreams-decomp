#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/player/motion.h"

/* Selects direction frame set 6, clears the motion of the player's object slot and sets step_actor_minus_x_for_timer
 * for 32 updates.
 */
#include "town/player/action_initializers.h"

void init_negative_x_step_action(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[6], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = step_actor_minus_x_for_timer;
    player->timer = 32;
}
