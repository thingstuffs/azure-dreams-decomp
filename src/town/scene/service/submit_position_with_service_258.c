#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/data.h"

/* Configures the active object with two 16.16 coordinates and a zero third component. */
void submit_position_with_service_258(void) {
    IntVector3 *fixed_coords;

    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_VIVIAN);
    town_service_fixed_position.x = (u16)town_scene_root->position->x << 0x10;
    fixed_coords = &town_service_fixed_position;
    fixed_coords->y = (u16)town_scene_root->position->y << 0x10;
    fixed_coords->z = 0;
    town_scene_root->services->tcame_chase_fix(fixed_coords);
    town_scene_root->services->tcame_chase_set(0);
}

/* y and z are written through fixed_coords to match the original. */
