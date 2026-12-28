#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog.h"




/* Advance the transition; at its last frame, reset the scroll indicators, switch the catalog to the detail view and
 * clear the timing. */
void finish_catalog_detail_transition(CatalogDisplay *display) {
    display->transition_frame++;
    if (display->transition_frame == display->transition_duration) {
        reset_catalog_scroll_indicators(display);
        display->phase = CATALOG_DETAIL;
        display->transition_duration = 0;
        display->transition_frame = 0;
    }
}
