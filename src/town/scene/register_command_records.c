#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
extern u8 scene_command_records;
extern s32 D_80019B88;
/* Register scene_command_records with the scene and keep the handle it returns. */
s32 register_command_records(void)
{
    init_sequential_command_records(&scene_command_records);
    return D_80019B88 = (*((s32 (**)(s32, s32, s32, s32 *)) (((s8 *) ((void *)(town_scene_root->services))) + 0x68)))(0, 0, 0, &scene_command_records);
}
