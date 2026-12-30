#include "common.h"
struct TownPlayerRecord;
#include "town/player/state/four_tick_waits_with_fixed_facing.h"
#include "shared/position_views.h"
#include "town/player.h"

/* Decrement the countdown and call stop_player_and_schedule_mode_dispatch when it reaches zero. */
void resume_player_dispatch_on_timeout(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    player->timer--;
    if (player->timer <= 0) {
        stop_player_and_schedule_mode_dispatch(player, position, sprite);
    }
}
