#include "common.h"
#include "shared/menu_values.h"
#include "m2c_compat.h"
#include "dungeon/menu.h"
#include "town/menu/catalog.h"
#include "dungeon/data.h"

/* Select the indexed value and its paired value from the lookup table. */
void select_paired_value_tables(CatalogDisplay *record) {
    selected_menu_value = menu_paired_values[record->active_detail_slot];
    menu_alternate_value_table = menu_paired_values[record->active_detail_slot ^ 1];
}
