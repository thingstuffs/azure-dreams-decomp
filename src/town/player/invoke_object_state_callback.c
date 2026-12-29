#include "common.h"
#include "town/player.h"
#include "town/player/record.h"



/* Invoke the object's callback. */
void invoke_object_state_callback(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    player->sub_callback(player, position, sprite);
}
