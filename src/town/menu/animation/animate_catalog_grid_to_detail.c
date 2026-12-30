#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/animation.h"

/* Draw the detail on frame 1 and turn the grid about Y on frames 8 through 15. Clear handlers from part 30 onward
 * on frame 11 and those of parts 28 and 29 on frame 15. */
void animate_catalog_grid_to_detail(CatalogDisplay *display) {
    s32 i;

    switch (display->transition_frame) {
    case 1:
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(display);
        return;
    case 8:
    case 9:
    case 10:
        for (i = CATALOG_GRID_BASE; i < CATALOG_PART_COUNT; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        return;
    case 11:
        for (i = CATALOG_GRID_PAGE_PART; i < CATALOG_PART_COUNT; i++) {
            catalog_display_node_slots[i]->handler = NULL;
        }
    /* fallthrough */
    case 12:
    case 13:
    case 14:
        for (i = CATALOG_GRID_BASE; i < CATALOG_PART_COUNT; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        break;
    case 15:
        for (i = CATALOG_GRID_BASE; i < CATALOG_PART_COUNT; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        for (i = CATALOG_GRID_BASE; i < CATALOG_GRID_PAGE_PART; i++) {
            catalog_display_node_slots[i]->handler = NULL;
        }
    /* fallthrough */
    case 20:
    default:
        break;
    }
}
