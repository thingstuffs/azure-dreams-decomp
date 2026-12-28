#ifndef SHARED_MENU_VALUES_H
#define SHARED_MENU_VALUES_H

#include "common.h"

extern s32 unselected_menu_value;
extern s32 detail_slot_values[ ];
/* Initial handlers for the fourteen entries starting at slot 14. */
typedef struct CatalogInitialHandler {
    void *handler;
    u8 pad_04[4];
} CatalogInitialHandler;

extern CatalogInitialHandler catalog_initial_handlers[14];

/* The two catalog placements save the handlers from slots 16 through 27. */
extern void *catalog_handler_backup[12];
extern s32 selected_menu_value;
extern s32 *selected_menu_value_target;

#endif
