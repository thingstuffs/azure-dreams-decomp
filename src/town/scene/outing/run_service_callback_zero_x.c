#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Set scene_music_hold to avoid restarting the same sequence on the same stream. */
void hold_scene_music(void) {
    town_scene_root->services->set_no_change_seq(0);
}
