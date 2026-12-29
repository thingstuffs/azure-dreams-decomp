#ifndef TOWN_MENU_CATALOG_GRID_DATA_H
#define TOWN_MENU_CATALOG_GRID_DATA_H

#include "common.h"
#include "shared/sprite_part_command.h"
#include "town/menu/catalog_frame_data.h"

#define CATALOG_PAGE_ENTRIES 16 /* the entries that the grid shows at a time */
/* The name of each entry on the page: a part of one texture page, three in a row. */
extern SpritePartCommand catalog_grid_packets[CATALOG_PAGE_ENTRIES];

extern CatalogPartLayout catalog_grid_layout[5];

/* The catalog grid stores entry labels in rows on a texture page. */
enum CatalogGridTexture {
    CATALOG_TEXTURE_COLUMNS = 3, /* Pack three labels across each texture row */
};

#endif
