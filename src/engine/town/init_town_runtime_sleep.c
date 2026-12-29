#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"
#include "town/player/initialize_scene_for_mode.h"

/* Load the town sprites and object resources, then schedule the player's reset frames. */
void init_town_runtime_sleep(void) {
    load_town_sprite_bundle_and_clear_alternates();
    load_initial_town_object_resources();
    plt_init_sleep_set();
}
