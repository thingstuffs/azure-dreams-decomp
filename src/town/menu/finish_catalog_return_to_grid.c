#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog.h"


/* Advance the counter and switch to state one when the limit is reached. */
void finish_catalog_return_to_grid(CatalogDisplay *controller) {
    controller->transition_frame++;
    if (controller->transition_frame == controller->transition_duration) {
        controller->phase = CATALOG_GRID;
        controller->transition_duration = 0;
        controller->transition_frame = 0;
    }
}
