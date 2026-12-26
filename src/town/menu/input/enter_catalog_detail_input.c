#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog.h"




/* Initialize the state fields before calling reset_catalog_scroll_indicators. */
void enter_catalog_detail_input(CatalogDisplay *display) {
    display->phase = CATALOG_DETAIL;
    display->transition_frame = 0;
    display->transition_duration = 0;
    reset_catalog_scroll_indicators(display);
}
