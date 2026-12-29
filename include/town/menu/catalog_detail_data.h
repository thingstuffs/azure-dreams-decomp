#ifndef TOWN_MENU_CATALOG_DETAIL_DATA_H
#define TOWN_MENU_CATALOG_DETAIL_DATA_H

#include "common.h"

typedef struct CatalogDetailImageList {
    u8 **text_lines;
    u8 count;
    u8 pad[3];
} CatalogDetailImageList;

extern CatalogDetailImageList catalog_detail_texts[];

/* The detail text window limits how many catalog lines are visible at once. */
enum CatalogTextWindow {
    CATALOG_VISIBLE_LINES = 3, /* Scroll only until the last three lines fit in the window */
};

#endif
