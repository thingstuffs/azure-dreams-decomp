#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog.h"




/* On the last opening frame, enter detail mode and reset texture loading, transition timing and scroll indicators. */
void finish_catalog_detail_opening(CatalogDisplay *controller) {
    controller->transition_frame++;
    if (controller->transition_frame == controller->transition_duration) {
        controller->texture_load_phase = CATALOG_TEXTURE_REQUEST;
        controller->phase = CATALOG_DETAIL;
        controller->transition_duration = 0;
        controller->transition_frame = 0;
        reset_catalog_scroll_indicators(controller);
    }
}
