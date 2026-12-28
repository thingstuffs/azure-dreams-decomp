#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog_grid_data.h"

/* Initializes 16 entries with fixed attributes and coordinates in a three-column grid. */
void initialize_catalog_entry_packets(void)
{
    s32 grid_row;
    s32 grid_col;
    s32 entry_index;
    CatalogGridPacket *entry;

    entry = &catalog_grid_packets[0];
    entry_index = 0;
    while (entry_index < CATALOG_PAGE_ENTRIES) {
        entry->flags = 0xC0;
        entry->code = 0x2C;
        entry->offset_x = 0;
        entry->offset_y = 0;
        entry->tpage = 6;
        entry->clut = 0x7C81;
        grid_row = entry_index / 3;
        grid_col = entry_index % 3;
        entry_index += 1;
        entry->u0 = grid_col * 0x48;
        entry->v0 = (grid_row * 0x10) - 0x80;
        entry->width = 0x48;
        entry->height = 0x10;
        entry += 1;
    }
}
