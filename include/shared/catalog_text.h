#ifndef SHARED_CATALOG_TEXT_H
#define SHARED_CATALOG_TEXT_H

#include "common.h"

/* Catalog text drawing and selection storage that the town and the dungeon each link a copy of. */
void draw_cached_catalog_text(u8 *text, s16 start_x, s16 y);
void draw_vram_glyph_text(u8 *text, s16 start_x, s16 y);
void store_cached_value_at_pointer(void);

#endif
