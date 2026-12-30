#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/item.h"
#include "town/player/position.h"

/* Start the approach to the selected object: save the player's present X and Y as the move target and run
 * approach_linked_position_until_timeout with the timer at 20. */
void start_player_approach_to_selected_object(TownPlayerRecord *player, ObjectPosition *position,
                                              struct SpriteFrameState *sprite) {
    u16 move_target_y;

    dispatch_selected_entry_if_nonzero(expiring_movement_direction_frames, player, sprite);
    player->move_target_x = position->x.w.i;
    move_target_y = position->y.w.i;
    player->action_callback = approach_linked_position_until_timeout;
    player->timer = 20;
    player->move_target_y = move_target_y;
}
