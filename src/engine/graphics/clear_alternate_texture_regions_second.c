#include "common.h"

#include "engine/graphics.h"
#include "slus.h"
#include "slus/data.h"

/* Load the town sprite bundle, save the address of its table slot and clear both alternate texture areas. */
void load_town_sprite_bundle_and_clear_alternates(void) {
    loaded_sprite_bundle_attributes = load_town_sprite_bundle();
    clear_alternate_texture_regions(TEXTURE_CLEAR_WEAPON);
    clear_alternate_texture_regions(TEXTURE_CLEAR_SHIELD);
}
