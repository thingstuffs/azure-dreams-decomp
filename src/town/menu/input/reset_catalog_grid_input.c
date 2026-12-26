#include "common.h"
#include "town/menu/catalog.h"


/* Initialize state with its byte field set to one and both 16-bit fields cleared. */
void reset_catalog_grid_input(CatalogDisplay *display) {
    display->phase = CATALOG_GRID;
    display->transition_frame = 0;
    display->transition_duration = 0;
}
