#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog_grid_data.h"

/* Initializes 16 entries with fixed attributes and coordinates in a three-column grid. */
void initialize_catalog_entry_packets(void)
{
    s32 grid_row;
    s32 grid_col;
    s32 entry_index;
    SpritePartCommand *entry;

    entry = &catalog_grid_packets[0];
    entry_index = 0;
    while (entry_index < CATALOG_PAGE_ENTRIES) {
        entry->flags = SPRITE_PART_LAST | SPRITE_PART_OTHER_PAGE;
        entry->code = GPU_POLY_FT4;
        entry->offset_x = 0;
        entry->offset_y = 0;
        entry->tpage = 6;
        entry->clut = 0x7C81;
        grid_row = entry_index / CATALOG_TEXTURE_COLUMNS;
        grid_col = entry_index % CATALOG_TEXTURE_COLUMNS;
        entry_index += 1;
        entry->data.texture.u0 = grid_col * 0x48;
        entry->data.texture.v0 = (grid_row * 0x10) - 0x80;
        entry->data.texture.width = 0x48;
        entry->data.texture.height = 0x10;
        entry += 1;
    }
}
