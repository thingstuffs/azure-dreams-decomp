#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/animation.h"

/* Updates or clears table entries according to the request code. */
void animate_catalog_grid_to_detail(CatalogDisplay *request)
{
    s32 i;

    switch ((s16)(request->transition_frame - 1)) {
    case 0:
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(request);
        return;
    case 7:
    case 8:
    case 9:
        for (i = 0x1C; i < 0x62; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        return;
    case 10:
        for (i = 0x1E; i < 0x62; i++) {
            catalog_display_node_slots[i]->handler = 0;
        }
    /* fallthrough */
    case 11:
    case 12:
    case 13:
        for (i = 0x1C; i < 0x62; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        break;
    case 14:
        for (i = 0x1C; i < 0x62; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        for (i = 0x1C; i < 0x1E; i++) {
            catalog_display_node_slots[i]->handler = 0;
        }
    /* fallthrough */
    case 19:
    default:
        break;
    }
}
