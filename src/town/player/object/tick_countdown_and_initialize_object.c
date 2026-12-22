#include "common.h"
#include "shared/position_views.h"
#include "town/player/object.h"



/* Decrement the countdown and call initialize_object_transform_and_handler when it reaches zero. */
void tick_countdown_and_initialize_object(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    player->timer--;
    if ((s16)player->timer <= 0) {
        initialize_object_transform_and_handler(player, position, sprite);
    }
}
