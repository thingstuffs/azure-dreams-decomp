#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

/* Sets scene_music_hold, so that the music does not change. */
void run_service_callback_zero_x_84_zero(void) {
    town_scene_root->services->set_no_change_seq(0);
}
