#ifndef TOWN_MENU_CATALOG_GRID_DATA_H
#define TOWN_MENU_CATALOG_GRID_DATA_H

#include "common.h"

/* Twelve-byte descriptors shared by the catalog grid and detail cells. */
typedef struct CatalogGridPacket {
    u8 flags;
    s8 code;
    s8 offset_x;
    s8 offset_y;
    s16 tpage;
    s16 clut;
    s8 u0;
    s8 v0;
    s8 width;
    s8 height;
} CatalogGridPacket;

#define CATALOG_PAGE_ENTRIES 16 /* the entries that the grid shows at a time */
extern CatalogGridPacket catalog_grid_packets[CATALOG_PAGE_ENTRIES];

typedef struct TownInitialPosition {
    void *draw_commands;
    u16 x;
    u16 y;
} TownInitialPosition;

extern TownInitialPosition catalog_grid_layout[5];

#endif
