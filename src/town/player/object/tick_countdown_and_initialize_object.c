#include "common.h"
#include "shared/position_views.h"
#include "town/player/object.h"

/* Decrement the countdown and call launch_player_with_fixed_velocity when it reaches zero. */
void tick_countdown_and_initialize_object(TownPlayerRecord *player, ObjectPosition *position,
                                          struct SpriteFrameState *sprite) {
    player->timer--;
    if (player->timer <= 0) {
        launch_player_with_fixed_velocity(player, position, sprite);
    }
}
