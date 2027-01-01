#include "common.h"
struct TownPlayerRecord;
#include "town/player.h"
#include "town/player/state.h"

/* Pass the player, position and sprite to stop_player_and_schedule_mode_dispatch. */
void forward_state_value_to_handler_b(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    stop_player_and_schedule_mode_dispatch(player, position, sprite);
}
