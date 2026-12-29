#ifndef TOWN_MENU_CATALOG_FRAME_DATA_H
#define TOWN_MENU_CATALOG_FRAME_DATA_H

#include "common.h"

/* What a fixed part of the catalog draws and where it stands: one row for each part of the frame and of the grid. */
typedef struct CatalogPartLayout {
    void *draw_commands;
    u16 x;
    u16 y;
} CatalogPartLayout;

extern CatalogPartLayout catalog_frame_layout[14];

#endif
