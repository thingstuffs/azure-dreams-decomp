#include "town/player/position_handlers.h"
#include "common.h"
#include "shared/entity.h"
#include "town/player.h"
#include "town/data.h"



/* Puts the player at the given X, stops the X motion, sets player_x_sync_flag and copies the X to the collision
 * motion. */
void set_player_x_and_sync_collision(ObjectPosition *motion, s32 initial_value) {
    player_x_sync_flag = 1;
    motion->x.v = initial_value;
    motion->velocity_x.v = 0;
    copy_x_to_collision_motion(motion);
}
