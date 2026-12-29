#include "common.h"
#include "town/menu/catalog.h"


/* Resume grid input and clear the transition frame and duration. */
void reset_catalog_grid_input(CatalogDisplay *display) {
    display->phase = CATALOG_GRID;
    display->transition_frame = 0;
    display->transition_duration = 0;
}
