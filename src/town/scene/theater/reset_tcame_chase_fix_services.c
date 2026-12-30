#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/service.h"
#include "shared/town_root.h"
/* Calls the town services tcame_chase2_set and tcame_chase_fix_reset with 0. */
void reset_tcame_chase_fix_services(void) {
    town_scene_root->services->tcame_chase2_set(0);
    town_scene_root->services->tcame_chase_fix_reset(NULL);
}
