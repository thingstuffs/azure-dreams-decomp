#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"

/* Load the town sprite bundle, clear alternate textures and load the initial object resources. */
void init_town_runtime(void) {
    load_town_sprite_bundle_and_clear_alternates();
    load_initial_town_object_resources();
}
