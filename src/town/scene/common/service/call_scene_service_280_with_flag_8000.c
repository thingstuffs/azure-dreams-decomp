#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"



/* Plays a sound, with bit 0x8000 set in its command. */
void call_scene_service_280_with_flag_8000(s32 value) {
    town_scene_root->services->play_sound(value | 0x8000);
}
