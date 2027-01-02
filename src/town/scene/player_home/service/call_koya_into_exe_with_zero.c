#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

void call_koya_into_exe_with_zero(void) {
    town_scene_root->services->koya_into_exe(0);
}
