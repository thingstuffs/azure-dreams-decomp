#include "common.h"
#include "town/menu/catalog.h"

/* Advance the transition frame. At the end, clear the timing and restart grid setup. */
void finish_catalog_grid_transition(CatalogDisplay *controller) {
    controller->transition_frame++;
    if (controller->transition_frame == controller->transition_duration) {
        controller->phase = CATALOG_GRID_BEGIN;
        controller->transition_duration = 0;
        controller->transition_frame = 0;
    }
}
