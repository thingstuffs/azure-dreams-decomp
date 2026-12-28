#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"
#include "town/player/initialize_scene_for_mode.h"

/* Runs the three runtime routines in sequence. */
void init_town_runtime_sleep(void) {
    load_town_sprite_bundle_and_clear_alternates();
    load_initial_town_object_resources();
    plt_init_sleep_set();
}
