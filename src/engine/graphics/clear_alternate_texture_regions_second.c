#include "common.h"

#include "engine/graphics.h"
#include "slus.h"
#include "slus/data.h"

/* Loads the town sprite bundle, keeps its attributes, and clears both alternate texture areas. */
void load_town_sprite_bundle_and_clear_alternates(void) {
    loaded_sprite_bundle_attributes = load_town_sprite_bundle();
    clear_alternate_texture_regions(1);
    clear_alternate_texture_regions(0);
}
