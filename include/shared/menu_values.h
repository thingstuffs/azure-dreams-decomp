#ifndef SHARED_MENU_VALUES_H
#define SHARED_MENU_VALUES_H

#include "common.h"

extern s32 menu_alternate_value_table;
extern s32 menu_paired_values[ ];
/* Initial handlers for the fourteen entries starting at slot 14. */
typedef struct CatalogInitialHandler {
    void *handler;
    u8 pad_04[4];
} CatalogInitialHandler;

extern CatalogInitialHandler menu_initial_value_pairs[14];

/* The two catalog placements save the handlers from slots 16 through 27. */
extern void *menu_value_backup[12];
extern s32 selected_menu_value;
extern s32 *selected_menu_value_target;

#endif
