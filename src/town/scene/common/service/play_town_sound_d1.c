#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

void play_town_sound_d1(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_scene_root->services->play_sound(0xD1);
}
