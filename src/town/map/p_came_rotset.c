#include "common.h"
#include "town/map.h"
#include "town/player/initialize_scene_for_mode.h"

/* p_came_rotset: sets the camera turn lock; a nonzero value stops the player's camera turn handling. */
void p_came_rotset(s32 turn_lock) {
    *camera_turn_lock = turn_lock;
}
