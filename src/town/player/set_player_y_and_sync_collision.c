#include "town/player/position_handlers.h"
#include "common.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/data.h"



/* Sets the player's Y, stops the Y motion, syncs the collision motion and raises player_y_sync_flag. */
void set_player_y_and_sync_collision(ObjectPosition *motion, s32 initial_value) {
    player_y_sync_flag = 1;
    motion->y.v = initial_value;
    motion->velocity_y.v = 0;
    sync_collision_motion_y(motion);
}
