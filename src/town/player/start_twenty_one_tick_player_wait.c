#include "common.h"
#include "town/player/record.h"
#include "town/player/action_reset_data.h"
#include "town/player/state/four_tick_waits_with_fixed_facing.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"

/*
 * Selects target_countdown_direction_frames, clears town_action_reset_byte, and installs resume_player_dispatch_on_timeout
 * with count 21.
 */
#include "town/player/action_initializers.h"
#include "town/player.h"

void start_twenty_one_tick_player_wait(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                       struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_countdown_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &resume_player_dispatch_on_timeout;
    player->timer = 21;
}
