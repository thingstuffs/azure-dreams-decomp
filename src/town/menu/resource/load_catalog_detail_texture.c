#include "common.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "town/data.h"
#include "town/menu/catalog.h"

#include "sdk/libgpu_types.h"
#include "engine/cd_commands.h"


/* Load a texture and its palette, then advance the loader after upload. */
void load_catalog_detail_texture(CatalogDisplay *display)
{
    RECT texture_rect;
    RECT palette_rect;
    RECT *upload_rect;
    u32 *texture_pixels;
    void *compressed;
    void *pixels;
    s32 y_and_height;
    s32 rows_or_frame;
    u8 load_state;

    load_state = display->texture_load_phase;
    if (load_state != 0) {
        if (load_state != 1) {
            return;
        }
    } else {
        pack_tagged_resource_descriptor(8, catalog_texture_buffer, &catalog_texture_request,
                      catalog_texture_resources[display->selected_entry][1]);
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
    palette_rect.w = 0x100;
    rows_or_frame = 1;
    palette_rect.h = rows_or_frame;
    LoadImage(&palette_rect, catalog_texture_buffer);

    compressed = catalog_texture_buffer + 0x80;
    pixels = catalog_texture_pixels;
    decompress_lz(compressed, pixels);

    upload_rect = &texture_rect;
    texture_pixels = catalog_texture_pixels;
    y_and_height = 0x80;
    texture_rect.x = (display->active_detail_slot << 6) + 0x240;
    texture_rect.y = y_and_height;
    texture_rect.w = 0x40;
    texture_rect.h = y_and_height;
    LoadImage(upload_rect, texture_pixels);

    display->loaded_detail_entries[display->active_detail_slot] =
        display->selected_entry;
    display->phase = CATALOG_OPEN_DETAIL;
    display->texture_load_phase = 0;
    display->transition_frame = rows_or_frame;
    display->transition_duration = 0x19;
}

