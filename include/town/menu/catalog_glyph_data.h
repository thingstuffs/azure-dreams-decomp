#ifndef TOWN_MENU_CATALOG_GLYPH_DATA_H
#define TOWN_MENU_CATALOG_GLYPH_DATA_H

#include "common.h"

/* Twelve-byte catalog entry: the two halfwords serve different display paths. */
typedef struct CatalogGlyphEntry {
    u8 *label_text;
    u8 **habitat_text_ref;
    s16 detail_x_steps; /* s16 because both readers (refresh_catalog_primary_detail,
                       * refresh_catalog_secondary_detail) read it signed; as u16 each would need an (s16)
                       * cast */
    u16 habitat_text_length;
} CatalogGlyphEntry;

extern CatalogGlyphEntry catalog_glyphs[];

/* The glyph cache links entries by recency. The initializer writes their glyph offsets and clears their states. */
typedef struct CatalogGlyphNode {
    struct CatalogGlyphNode *next;
    u16 pixel_offset;
    u16 char_code;
} CatalogGlyphNode;

#define CATALOG_GLYPH_NODE_COUNT 32
extern CatalogGlyphNode catalog_cache_nodes[CATALOG_GLYPH_NODE_COUNT];

#endif
