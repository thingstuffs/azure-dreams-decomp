#include "common.h"
struct TownPlayerRecord;
#include "town/player.h"
#include "town/player/state.h"

/* Forward the state and value to stop_player_and_schedule_mode_dispatch. */
void forward_state_value_to_handler_a(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    stop_player_and_schedule_mode_dispatch(player, position, sprite);
}
