#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "town/data.h"
#include "town/menu/catalog_detail_data.h"
#include "town/menu/catalog_glyph_data.h"

#include "sdk/libgpu_types.h"
#include "engine/text.h"
#include "engine/town.h"

/* Clear the second detail panel and draw there the previous entry's heading, habitat, detail texts and number. */
void draw_catalog_secondary_detail(CatalogDisplay *display)
{
    RECT clear_rect;
    char label[16];
    char number_text[5];
    CatalogDetailImageList *detail_texts;
    char *label_cursor;
    s32 pos;
    u8 entry_index;

    clear_rect.x = 0x1C0;
    clear_rect.y = 0x90;
    clear_rect.w = 0x38;
    clear_rect.h = 0x10;
    ClearImage(&clear_rect, 0, 0, 0);

    clear_rect.y = 0xC0;
    clear_rect.w = 0x1E;
    clear_rect.x = 0x1C0;
    clear_rect.h = 0x20;
    ClearImage(&clear_rect, 0, 0, 0);

    clear_rect.x = 0x2C0;
    clear_rect.w = 0x3E;
    clear_rect.y = 0;
    clear_rect.h = 0xF0;
    ClearImage(&clear_rect, 0, 0, 0);

    entry_index = display->previous_entry;
    draw_cached_catalog_text(catalog_glyphs[entry_index].label_text, 0x1C0, 0x90);
    draw_vram_glyph_text(catalog_habitat_label, 0x1C7, 0xC0);

    entry_index = display->previous_entry;
    draw_vram_glyph_text(*catalog_glyphs[entry_index].habitat_text_ref,
                  0x1CF - catalog_glyphs[entry_index].habitat_text_length, 0xD0);

    entry_index = display->previous_entry;
    pos = 0;
    if (catalog_detail_texts[entry_index].count != 0) {
        detail_texts = catalog_detail_texts;
        do {
            draw_vram_glyph_text(detail_texts[entry_index].text_lines[pos], 0x2C0, pos * 0x10);
            if ((pos & 1) || (pos < (detail_texts[display->previous_entry].count - 1))) {
                DrawSync(GPU_SYNC_WAIT);
            }
            pos++;
            entry_index = display->previous_entry;
        } while (pos < detail_texts[entry_index].count);
    }
    DrawSync(GPU_SYNC_WAIT);

    pos = 10;
    label_cursor = &label[10];
    while (pos >= 0) {
        *label_cursor = 0;
        pos--;
        label_cursor--;
    }

    strcat(label, catalog_number_prefix);
    number_text[0] = FULLWIDTH_ALNUM_LEAD;
    number_text[1] = ((display->previous_entry + 1) / 10) + SJIS_DIGIT_ZERO_TRAIL;
    number_text[2] = FULLWIDTH_ALNUM_LEAD;
    number_text[3] = ((display->previous_entry + 1) % 10) + SJIS_DIGIT_ZERO_TRAIL;
    number_text[4] = 0;
    strcat(label, number_text);
    draw_cached_catalog_text(label, 0x1DB, 0x90);
    DrawSync(GPU_SYNC_WAIT);
}
