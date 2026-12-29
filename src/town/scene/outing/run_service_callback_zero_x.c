#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Sets scene_music_hold, so that the music does not change. */
void hold_scene_music(void) {
    town_scene_root->services->set_no_change_seq(0);
}
