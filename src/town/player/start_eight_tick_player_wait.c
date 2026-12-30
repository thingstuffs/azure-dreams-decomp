#include "common.h"
#include "town/player/action_reset_data.h"
#include "town/player/state/four_tick_waits_with_fixed_facing.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player.h"

/* Show the movement frames, clear town_action_reset_byte and wait eight ticks before stopping and scheduling mode
 * dispatch. */
void start_eight_tick_player_wait(TownPlayerRecord *player, struct ObjectPosition *position,
                                  struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(expiring_movement_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &resume_player_dispatch_on_timeout;
    player->timer = 8;
}
