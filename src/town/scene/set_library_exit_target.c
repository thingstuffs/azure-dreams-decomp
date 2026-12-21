#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene.h"

/* Initialize both linked record values to 0x4E0. */
void set_library_exit_target(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_scene_root->position->x = 0x4E0;
    town_scene_root->position->y = 0x4E0;
}
