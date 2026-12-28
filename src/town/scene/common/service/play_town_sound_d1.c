#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

void start_slow_town_sequence_fade(void) {
    town_scene_root->services->play_sound(0xD1);
}
