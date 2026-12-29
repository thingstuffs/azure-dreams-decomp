#include "common.h"

#include "engine/graphics.h"
#include "engine/movie.h"
#include "engine/scene.h"
#include "engine/town.h"
#include "slus.h"
#include "slus/data.h"


/* Append a callback to town_callbacks_before_sound, save and replace 16 words on VRAM row 498, load both movie
 * resources, queue a read and load the overlay if needed. */
void load_town_start_resources(void) {
    append_list_tail(&town_callbacks_before_sound, &move_town_vram_strip_callback);
    move_vram_rect(0, GLYPH_CLUT_ROW, PALETTE_COLORS, 1, 0x90, GLYPH_CLUT_ROW);
    move_vram_rect(GLYPH_ALTERNATE_CLUT_X, GLYPH_CLUT_ROW, PALETTE_COLORS, 1, 0, GLYPH_CLUT_ROW);
    file_load_com(&town_movie_primary_resource);
    file_load_com(&town_movie_secondary_resource);
    load_bin_nametwin();
    load_movie_overlay_once();
}
