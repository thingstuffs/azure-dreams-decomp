#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/object.h"


/* Set the inner object's unk4 and unk8 fields to 1248 and 1184. */
s32 set_mia_library_door_target(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_scene_root->position->x = 1248;
    return (town_scene_root->position->y = 1184);
}
