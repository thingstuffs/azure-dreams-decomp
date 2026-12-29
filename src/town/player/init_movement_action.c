#include "shared/town_handler.h"
#include "town/player/init_movement_action.h"
#include "common.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "town/player.h"
#include "town/player/position_handlers.h"

#include "shared/sprite_frame_state.h"

/* Start a movement action: store the input angle, select the action's frames and set update_actor_movement_actions
 * with a timer of 6. */
void init_movement_action(TownPlayerRecord *player, struct ObjectPosition *unused_position, SpriteFrameState *sprite) {
    store_input_angle(player);
    dispatch_selected_entry_if_nonzero(movement_action_direction_frames, player, sprite);
    player->action_callback = &update_actor_movement_actions;
    player->timer = 6;
}
