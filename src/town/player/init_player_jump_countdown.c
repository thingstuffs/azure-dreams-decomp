#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "shared/runtime_dispatch.h"
#include "town.h"
#include "town/player.h"

/* Selects direction frame set 7, clears the motion of the player's object slot and sets launch_player_after_countdown
 * with the timer at 32.
 */
#include "town/player/action_initializers.h"

void init_player_jump_countdown(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(player->direction_frame_sets[7], player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = launch_player_after_countdown;
    player->timer = 32;
}
