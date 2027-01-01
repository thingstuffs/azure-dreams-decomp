#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "shared/vector.h"

/* Fetches the position of a town person into the script variables and copies its X and Y to xy. */
void fetch_scene_position_xy(SignedPair16 *xy, s32 person_id) {
    s16 *x = &xy->x;
    s16 *y = &xy->y;

    town_scene_root->services->anyone_now_pos_get(person_id);
    *x = town_scene_root->position->variables[TOWN_VAR_X];
    *y = town_scene_root->position->variables[TOWN_VAR_Y];
}
