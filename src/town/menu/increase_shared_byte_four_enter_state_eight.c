#include "common.h"
#include "town/scene/hooks.h"
#include "town/data.h"
#include "town/menu/catalog.h"

/* Increase the shared byte by four and enter state eight when its low nibble clears
 * (the scroll-down partner of scroll_catalog_text_up, src/town/menu/scroll_catalog_text_up.c). */
void scroll_catalog_text_down(CatalogDisplay *controller) {
    u8 *scroll_state = catalog_detail_scroll_state;

    scroll_state[9] += 4;
    if (scroll_state[9] % 16 == 0) {
        controller->phase = CATALOG_DETAIL;
    }
}
