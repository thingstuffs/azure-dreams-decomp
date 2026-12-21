#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"
#include "town/player/initialize_scene_for_mode.h"

/* Runs the three runtime routines in sequence. */
void init_town_runtime_sleep(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    load_town_sprite_bundle_and_clear_alternates();
    init_town_runtime_objects();
    plt_init_sleep_set();
}
