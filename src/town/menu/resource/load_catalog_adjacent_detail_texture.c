#include "common.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "town/data.h"
#include "town/menu/catalog.h"

#include "sdk/libgpu_types.h"
#include "engine/cd_commands.h"


/* Loads an image and palette into VRAM, then updates the loading state. */
void load_catalog_adjacent_detail_texture(CatalogDisplay *display) {
    u32 entry_or_backward;
    RECT image_rect;
    RECT palette_rect;
    void *compressed;
    void *pixels;
    u8 load_phase;

    load_phase = display->texture_load_phase;
    if (load_phase != CATALOG_TEXTURE_REQUEST) {
        if (load_phase != CATALOG_TEXTURE_WAIT) {
            return;
        }
    } else {
        pack_tagged_resource_descriptor(CATALOG_TEXTURE_SECTORS, catalog_texture_buffer, &catalog_texture_request,
                      catalog_texture_resources[display->selected_entry][CATALOG_TEXTURE_SECTOR_INDEX]);
        Control_CD(CdlReadN, &catalog_texture_request, 0);
        display->texture_load_done = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &display->texture_load_done);
        display->texture_load_phase++;
    }
    if (display->texture_load_done == 0) {
        return;
    }

    palette_rect.x = 0;
    palette_rect.y = display->active_detail_slot + 0x1CA;
    palette_rect.w = CATALOG_PALETTE_COLORS;
    palette_rect.h = 1;
    LoadImage(&palette_rect, catalog_texture_buffer);

    compressed = catalog_texture_buffer + CATALOG_PALETTE_WORDS;
    pixels = catalog_texture_pixels;
    decompress_lz(compressed, pixels);

    image_rect.x = (display->active_detail_slot << 6) + 0x240;
    image_rect.y = 0x80;
    image_rect.w = 0x40;
    image_rect.h = CATALOG_TEXTURE_HEIGHT;
    LoadImage(&image_rect, catalog_texture_pixels);

    display->loaded_detail_entries[display->active_detail_slot] =
        display->selected_entry;

    entry_or_backward = display->selected_entry;

    entry_or_backward = entry_or_backward < display->previous_entry;
    if (entry_or_backward == 0) {
        display->phase = CATALOG_NEXT_DETAIL;
    } else {
        display->phase = CATALOG_PREVIOUS_DETAIL;
    }
    display->transition_frame = 1;
    display->texture_load_phase = CATALOG_TEXTURE_REQUEST;
    display->transition_duration = 0x19;
}
