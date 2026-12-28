#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/animation.h"

/* Run one frame of the change from the catalog grid to the detail view: draw the detail, turn the grid parts about Y
 * and then clear their handlers. */
void animate_catalog_grid_to_detail(CatalogDisplay *request)
{
    s32 i;

    switch (request->transition_frame) {
    case 1:
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(request);
        return;
    case 8:
    case 9:
    case 10:
        for (i = 0x1C; i < CATALOG_PART_COUNT; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        return;
    case 11:
        for (i = 0x1E; i < CATALOG_PART_COUNT; i++) {
            catalog_display_node_slots[i]->handler = 0;
        }
    /* fallthrough */
    case 12:
    case 13:
    case 14:
        for (i = 0x1C; i < CATALOG_PART_COUNT; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        break;
    case 15:
        for (i = 0x1C; i < CATALOG_PART_COUNT; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        for (i = 0x1C; i < 0x1E; i++) {
            catalog_display_node_slots[i]->handler = 0;
        }
    /* fallthrough */
    case 20:
    default:
        break;
    }
}
