#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "shared/vector.h"

/* Fetches the position of a town person into the script variables and copies its X and Y to xy. */
void fetch_scene_position_xy(s16 *xy, s32 handler_arg) {
    town_scene_root->services->anyone_now_pos_get(handler_arg);
    xy[0] = town_scene_root->position->x;
    xy[1] = town_scene_root->position->y;
}
