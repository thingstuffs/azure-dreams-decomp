#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

void change_map_to_town_scene(void) { town_scene_root->services->change_map(&town_scene_map_change_input); }
