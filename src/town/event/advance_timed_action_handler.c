#include "common.h"
#include "town/player/record.h"
#include "town/event.h"
#include "town/minigame/tako_player_controls.h"


/* Decrement the countdown, then reset it and switch handlers when it expires. */
void advance_timed_action_handler(TownPlayerRecord *player) {
    player->timer--;
    if (player->timer <= 0) {
        player->timer = 3;
        player->sub_callback = &return_player_to_standing_on_timeout;
    }
}
