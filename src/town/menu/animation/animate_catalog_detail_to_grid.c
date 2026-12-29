#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_grid_data.h"

/* Run one frame of the change from the detail view back to the grid: turn the grid parts about Y and lay the grid out
 * again at frame 12. */
void animate_catalog_detail_to_grid(CatalogDisplay *display)
{
    s32 object_index;
    ItemMenuPart *object;
    ItemMenuDisplayPosition *vector;
    void *initial_data;

    switch (display->transition_frame) {
    case 8:
        for (object_index = CATALOG_GRID_BASE; object_index < CATALOG_GRID_PAGE_PART; object_index++) {
            object = catalog_display_node_slots[object_index];
            initial_data = catalog_grid_layout[object_index - CATALOG_GRID_BASE].draw_commands;
            object->handler = initial_data;
        }
    /* fallthrough */
    case 9:
    case 10:
    case 11:
        for (object_index = CATALOG_GRID_BASE; object_index < CATALOG_PART_COUNT; object_index++) {
            vector = catalog_display_node_slots[object_index]->vector;
            vector->position.rotation_y -= 0x100;
        }
        break;
    case 12:
        layout_catalog_entry_grid();
        refresh_catalog_entry_grid(display);
    /* fallthrough */
    case 13:
    case 14:
    case 15:
        for (object_index = CATALOG_GRID_BASE; object_index < CATALOG_PART_COUNT; object_index++) {
            vector = catalog_display_node_slots[object_index]->vector;
            vector->position.rotation_y -= 0x100;
        }
    /* fallthrough */
    case 20:
    default:
        break;
    }
}

