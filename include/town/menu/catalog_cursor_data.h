#ifndef TOWN_MENU_CATALOG_CURSOR_DATA_H
#define TOWN_MENU_CATALOG_CURSOR_DATA_H

#include "common.h"

/* Where the catalog cursor stands: its y for each row (eight) and its x for each column (two). */
extern s16 catalog_cursor_row_y[];
extern u16 catalog_cursor_column_x[];
extern u8 catalog_number_marker[];
extern void *catalog_normal_digits[];

extern s8 catalog_cursor_commands[];

extern u8 catalog_entry_flag_indices[];
extern void *catalog_slot_31_page_commands[];
extern u8 catalog_slot_28_commands[];
extern u8 catalog_slot_29_commands[];
extern u8 catalog_slot_32_commands[];

#endif
