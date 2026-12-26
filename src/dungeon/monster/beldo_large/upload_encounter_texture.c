#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "engine/graphics.h"


/* Initializes the global resource with size 0x7AC0 and options 1 and 2. */
void upload_encounter_texture(void) {
    upload_vram_row_and_cache(beldo_large_pixels, CLUT_ID(0, 491), 1, PALETTES_NOT_KEPT);
}
