#include "common.h"
#include "town/map.h"
#include "town/player/initialize_scene_for_mode.h"

/* p_came_set: sets the camera height mode: 0 gives the position reference height zero, 2 half the player's height,
 * else all of it. */
void p_came_set(s32 height_mode) {
    *camera_height_mode = height_mode;
}
