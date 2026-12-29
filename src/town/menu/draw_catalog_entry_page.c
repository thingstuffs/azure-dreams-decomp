#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu/catalog_glyph_data.h"
#include "town/menu.h"
#include "town/data.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "town/menu/catalog_grid_data.h"


/* Draws the catalog page: a footer and the labels of its available entries, 16 to a page in three columns; page 3 has
 * only two. */
void draw_catalog_entry_page(CatalogDisplay *display) {
    RECT draw_rect;
    CatalogGlyphEntry *entry;
    CatalogGlyphEntry *entry_table;
    CatalogGlyphEntry *entry_table_2;
    CatalogGlyphEntry *entry_table_3;
    s32 entry_id;
    s32 slot;
    s32 group;

    draw_rect.x = 0x180;
    draw_rect.y = 0x80;
    draw_rect.w = 0x36;
    draw_rect.h = 0x60;
    ClearImage(&draw_rect, 0, 0, 0);
    draw_cached_catalog_text(catalog_page_footer_text, 0x192, 0xD0);
    DrawSync(GPU_SYNC_WAIT);
    slot = 0;
    if (display->page_index == CATALOG_FINAL_PAGE) {
        entry_id = display->page_index * CATALOG_PAGE_ENTRIES;
        if (is_catalog_entry_available(entry_id & 0xF0) & 0xFF) {
            entry_table = catalog_glyphs;
            draw_vram_glyph_text(entry_table[entry_id].label_text, 0x180, 0x80);
        }
        entry_id += 1;
        if (is_catalog_entry_available(entry_id & 0xFF) & 0xFF) {
            entry_table_2 = catalog_glyphs;
            draw_vram_glyph_text(entry_table_2[entry_id].label_text, 0x1A4, 0xA0);
        }
        DrawSync(GPU_SYNC_WAIT);
        return;
    }
    group = display->page_index;
    entry_id = group * CATALOG_PAGE_ENTRIES;
    entry_table_3 = catalog_glyphs;
    entry = &entry_table_3[entry_id];
    do {
        if (is_catalog_entry_available(entry_id & 0xFF) & 0xFF) {
            draw_vram_glyph_text(entry->label_text, ((slot % CATALOG_TEXTURE_COLUMNS) * 0x12) + 0x180,
                                 ((slot / CATALOG_TEXTURE_COLUMNS) * 0x10) + 0x80);
        }
        slot += 1;
        entry += 1;
        entry_id += 1;
    } while (slot < CATALOG_PAGE_ENTRIES);
    DrawSync(GPU_SYNC_WAIT);
}
