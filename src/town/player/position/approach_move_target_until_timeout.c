#include "common.h"
#include "town/player.h"
#include "town/player/action_initializers.h"
#include "town/player/position.h"

/* Move the fixed-point position halfway toward the target and advance when the countdown expires. */
void approach_move_target_until_timeout(TownPlayerRecord *player, ObjectPosition *position,
                                        struct SpriteFrameState *sprite) {
    position->x.v = ((player->move_target_x << 16) + position->x.v) / 2;
    position->y.v = ((player->move_target_y << 16) + position->y.v) / 2;
    player->timer--;
    if (player->timer < 0) {
        start_player_standing(player, position, sprite);
    }
}
