#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"

/* Refresh the entry grid and enter grid input mode. */
void enter_catalog_grid(CatalogDisplay *controller) {
    refresh_catalog_entry_grid(controller);
    controller->phase = CATALOG_GRID;
}
