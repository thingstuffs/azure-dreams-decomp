#include "common.h"
#include "town/menu/catalog.h"
#include "sdk/libgpu.h"
#include "town/data.h"
#include "sdk/libapi.h"
#include "town/menu.h"

#include "town/menu/catalog_glyph_data.h"

/* Returns cached glyph data, loading it on a miss and updating cache order. */
s16 *get_cached_catalog_glyph(u16 char_code) {
    CatalogGlyphNode *old_head;
    u16 glyph_id;
    CatalogGlyphNode *entry;
    CatalogGlyphNode *last_entry;
    CatalogGlyphNode *last_prev;
    CatalogGlyphNode *cache_head;
    CatalogGlyphNode *next_entry;
    s16 *glyph_data;

    glyph_id = char_code;
    if (Krom2RawAdd(glyph_id) == KROM_GLYPH_MISSING) {
        return NULL;
    }

    if (catalog_lookup_count >= 30) {
        DrawSync(GPU_SYNC_WAIT);
        catalog_lookup_count = 0;
    }

    last_entry = catalog_cache_head;
    last_prev = last_entry;
    entry = last_entry;
    if (entry != NULL) {
        do {
            if (entry->char_code == glyph_id) {
                glyph_data = &catalog_glyph_pixels[entry->pixel_offset];
                cache_head = catalog_cache_head;
                if (entry == cache_head) {
                    catalog_lookup_count++;
                    return glyph_data;
                }
                next_entry = entry->next;
                catalog_cache_head = entry;
                last_entry->next = next_entry;
                entry->next = cache_head;
                catalog_lookup_count++;
                return glyph_data;
            }
            last_prev = last_entry;
            last_entry = entry;
            entry = last_entry->next;
        } while (entry != NULL);
    }

    glyph_data = build_filtered_catalog_glyph(char_code,
                                              &catalog_glyph_pixels[last_entry->pixel_offset]);
    if (glyph_data != &catalog_glyph_pixels[last_entry->pixel_offset]) {
        return NULL;
    }

    last_entry->char_code = char_code;
    last_prev->next = NULL;
    old_head = catalog_cache_head;
    catalog_cache_head = last_entry;
    last_entry->next = old_head;
    catalog_lookup_count++;
    return glyph_data;

    catalog_lookup_count++;
    return glyph_data;

    return NULL;
}
