#include "common.h"
#include "town/map.h"
#include "town/player/initialize_scene_for_mode.h"

/* p_came_rotset: Set the first camera rotation component. */
void p_came_rotset(s32 rotation) {
    *camera_turn_lock = rotation;
}
