#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog.h"




/* Advance the counter and initialize state eight when the limit is reached. */
void finish_catalog_detail_opening(CatalogDisplay *controller) {
    controller->transition_frame++;
    if ((s16) controller->transition_frame == controller->transition_duration) {
        controller->texture_load_phase = 0;
        controller->phase = 8;
        controller->transition_duration = 0;
        controller->transition_frame = 0;
        reset_catalog_scroll_indicators(controller);
    }
}
