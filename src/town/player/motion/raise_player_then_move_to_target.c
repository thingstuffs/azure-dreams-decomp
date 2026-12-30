#include "common.h"
#include "town/player/object.h"
#include "town/player/state.h"
#include "town/player/record.h"
#include "town/player/position_handlers.h"

/* Raises the player to Z -128, halving the distance each tick; when the timer ends, gives ten ticks to reach the
 * target's X and Y. */
void raise_player_then_move_to_target(TownPlayerRecord *player, ObjectPosition *position) {
    s32 z;

    player->timer--;
    if (player->timer > 0) {
        z = position->z.v;
        z += ((s32)0xFF800000 - z) / 2;
        position->z.v = z;
        return;
    }

    position->z.v = WORLD_UNITS(-128);
    clear_object_velocity(position);
    player->timer = 10;
    player->sub_callback = update_raised_player_move_to_target;
}
