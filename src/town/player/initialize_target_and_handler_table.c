#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player.h"
#include "town/player/handler_reset_data.h"
#include "town/player/object.h"


/* Initialize the target, assign the state table, and clear the global flag. */
void stop_player_and_schedule_mode_dispatch(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    clear_object_velocity(position);
    player->sub_callback = dispatch_state_callback_by_mode;
    player_handler_reset_byte = 0;
}
