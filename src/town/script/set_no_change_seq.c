#include "common.h"
#include "slus/gp_d92c_owned.h"
#include "town/scene.h"
#include "town/scene/service.h"

/* Set scene_music_hold to skip restarting the same sequence when the stream and command are unchanged. */
void set_no_change_seq(void) {
    scene_music_hold = SCENE_MUSIC_HOLD;
}
