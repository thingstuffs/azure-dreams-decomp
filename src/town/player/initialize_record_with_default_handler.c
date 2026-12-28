#include "common.h"
#include "town/player/action_reset_data.h"
#include "town/player/object_initialization_g00546.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player.h"



/* Shows the movement frames, clears town_action_reset_byte, and starts the target action in eight ticks. */
void start_eight_tick_player_wait(TownPlayerRecord *player, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(expiring_movement_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &resume_player_dispatch_on_timeout;
    player->timer = 8;
}
