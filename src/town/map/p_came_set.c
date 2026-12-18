#include "common.h"
#include "town/map.h"
#include "town/player/initialize_scene_for_mode.h"

/* p_came_set: Set the first camera position component. */
void p_came_set(s32 position) {
    *camera_height_mode = position;
}
