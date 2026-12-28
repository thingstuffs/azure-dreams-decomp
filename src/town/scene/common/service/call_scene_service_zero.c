#include "town/scene/service.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town.h"

void call_scene_service_zero(void) {
    town_scene_root->services->tcame_chase_set(0);
}
