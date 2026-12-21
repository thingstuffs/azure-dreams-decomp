#include "common.h"
#include "slus/gp_d92c_owned.h"
#include "town/scene.h"
#include "town/scene/service.h"

/* set_no_change_seq: sets the flag that prevents sequence changes. */
void set_no_change_seq(s32 unused_0) {
    scene_music_hold = 1;
}
