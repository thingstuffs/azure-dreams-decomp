#include "common.h"
struct TownPlayerRecord;
#include "town/player/object_initialization_g00546.h"
#include "shared/position_views.h"
#include "town/player.h"




void initialize_target_and_handler_table(struct TownPlayerRecord *, ObjectPosition *);
/* Decrement the countdown and call initialize_target_and_handler_table when it reaches zero. */
void tick_countdown_and_initialize_target(TownPlayerRecord *player, ObjectPosition *position) {
    player->timer--;
    if ((s16)player->timer <= 0) {
        initialize_target_and_handler_table(player, position);
    }
}
