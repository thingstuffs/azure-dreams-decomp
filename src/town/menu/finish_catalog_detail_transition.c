#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog.h"




/* Advance the counter and invoke completion when it reaches the target, then reset the state. */
void finish_catalog_detail_transition(CatalogDisplay *display) {
    display->transition_frame++;
    if (display->transition_frame == display->transition_duration) {
        reset_catalog_scroll_indicators(display);
        display->phase = CATALOG_DETAIL;
        display->transition_duration = 0;
        display->transition_frame = 0;
    }
}
