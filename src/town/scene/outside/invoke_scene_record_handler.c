#include "common.h"
#include "town/scene/service/dispatch_values.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
/* Call the scene object's 0x268 method with the scene_handler_request_record record. */
s32 invoke_scene_record_handler(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    return town_scene_root->services->door_atari_on_off(&scene_handler_request_record, 1);
}
