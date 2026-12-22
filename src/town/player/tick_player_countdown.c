#include "common.h"
#include "town/player.h"

/* Decrement the object countdown and call its handler when it becomes negative. */
void tick_player_countdown(TownPlayerRecord *player, struct ObjectPosition *position)
{
    player->timer--;
    if ((s16)player->timer < 0) {
        initialize_player_data_reference(player, position);
    }
}
