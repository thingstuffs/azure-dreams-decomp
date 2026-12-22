#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "town/menu/catalog.h"
#include "town/data.h"
#include "dungeon/menu.h"

/* Load the selected table value and its paired value into global state. */
void select_paired_value_tables(CatalogDisplay *display) {
    selected_menu_value = menu_paired_values[display->active_detail_slot];
    menu_alternate_value_table = menu_paired_values[display->active_detail_slot ^ 1];
}
