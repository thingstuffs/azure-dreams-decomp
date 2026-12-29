#include "common.h"
#include "shared/menu_values.h"
#include "town/menu.h"
#include "town/menu/catalog.h"
#include "town/data.h"
#include "dungeon/menu.h"

void select_active_and_alternate_catalog_values(CatalogDisplay *display) {
    selected_menu_value = detail_slot_values[display->active_detail_slot];
    unselected_menu_value = detail_slot_values[display->active_detail_slot ^ 1];
}
