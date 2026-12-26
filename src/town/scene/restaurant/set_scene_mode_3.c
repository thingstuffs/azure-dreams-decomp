#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"

s32 set_scene_dispatch_mode_three(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    scene_dispatch_mode_index = 3;
    return scene_dispatch_mode_index;
}
