#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/data.h"



/* Set D_800CFCED, initialize the record, and call sync_collision_motion_y. */
void set_player_y_and_sync_collision(ObjectPosition *motion, s32 initial_value) {
    player_y_sync_flag = 1;
    motion->y.v = initial_value;
    motion->velocity_y.v = 0;
    sync_collision_motion_y(motion);
}
