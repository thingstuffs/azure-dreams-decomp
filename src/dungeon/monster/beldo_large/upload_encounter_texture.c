#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "dungeon/monster/beldo_large.h"
#include "engine/graphics.h"


/* Uploads 16 colors from beldo_large_pixels to the CLUT at row 491, without keeping them in vram_row_upload_cache. */
void upload_encounter_palette(void) {
    upload_vram_row_and_cache(beldo_large_pixels, CLUT_ID(0, 491), 1, PALETTES_NOT_KEPT);
}
