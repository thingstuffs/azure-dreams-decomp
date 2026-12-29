#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/data.h"

/* Turns the camera to the place where Vivian stands, on the ground. */
void aim_camera_at_vivian(void) {
    town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_VIVIAN);
    town_service_fixed_position.x.v = (u16)town_scene_root->position->variables[TOWN_VAR_X] << 16;
    town_service_fixed_position.y.v = (u16)town_scene_root->position->variables[TOWN_VAR_Y] << 16;
    town_service_fixed_position.z.v = 0;
    town_scene_root->services->tcame_chase_fix(&town_service_fixed_position);
    town_scene_root->services->tcame_chase_set(0);
}
