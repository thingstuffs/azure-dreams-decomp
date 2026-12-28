#include "common.h"
#include "town/player.h"

/* Decrement the object countdown and call its handler when it becomes negative. */
void launch_player_after_countdown(TownPlayerRecord *player, struct ObjectPosition *position)
{
    player->timer--;
    if (player->timer < 0) {
        begin_player_upward_motion(player, position);
    }
}
