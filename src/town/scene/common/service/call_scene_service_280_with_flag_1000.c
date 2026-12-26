#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Request a town sound with the code plus flag 0x1000. */
void call_scene_service_280_with_flag_1000(s32 code, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_scene_root->services->play_sound(code | 0x1000);
}
