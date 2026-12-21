#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

void run_scene_service_218_g(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) { town_scene_root->services->change_map(&town_scene_map_change_input); }
