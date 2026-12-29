#include "common.h"
#include "town/menu.h"
#include "town/data.h"
#include "town/menu/catalog.h"

/* Decrease the shared byte by four and enter state eight when its low nibble clears. */
void scroll_catalog_text_up(CatalogDisplay *controller) {
    u8 *scroll_state = catalog_detail_scroll_state;

    scroll_state[9] -= 4;
    if (scroll_state[9] % 16 == 0) {
        controller->phase = CATALOG_DETAIL;
    }
}
