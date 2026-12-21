#ifndef TOWN_MENU_CATALOG_PARTS_H
#define TOWN_MENU_CATALOG_PARTS_H

#include "shared/item_menu.h"
#include "town/menu/catalog_frame_data.h"

/* The catalog cursor position reads the two halfwords that the shared part
 * position view leaves unnamed, and reads x/y as unsigned screen coordinates. */
typedef struct CatalogCursorPosition {
    u32 color;
    u16 scale_x;
    u16 scale_y;
    u16 x;
    u16 y;
} CatalogCursorPosition;

typedef struct CatalogCursorPart {
    void *handler;
    CatalogCursorPosition *position;
    ItemMenuDisplayPosition *vector; /* the display vector every part carries */
    struct ItemMenuPart *next;
} CatalogCursorPart;

/* Slots 0..96 are display parts; slot 97 carries the selection cursor. */
typedef struct CatalogNodeSlots {
    ItemMenuPart *entries[97];
    CatalogCursorPart *cursor;
} CatalogNodeSlots;

extern ItemMenuPart *catalog_display_node_slots[98];

#endif
