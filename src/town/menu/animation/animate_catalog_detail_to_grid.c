#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_grid_data.h"

/* Updates town object data according to the current state. */
void animate_catalog_detail_to_grid(CatalogDisplay *display)
{
    s32 object_index;
    ItemMenuPart *object;
    ItemMenuDisplayPosition *vector;
    void *initial_data;

    switch ((s16)(display->transition_frame - 8)) {
    case 0:
        for (object_index = 0x1C; object_index < 0x1E; object_index++) {
            object = catalog_display_node_slots[object_index];
            initial_data = catalog_grid_layout[object_index - 0x1C].data;
            object->handler = initial_data;
        }
    /* fallthrough */
    case 1:
    case 2:
    case 3:
        for (object_index = 0x1C; object_index < 0x62; object_index++) {
            vector = catalog_display_node_slots[object_index]->vector;
             vector->position.rotation_y -= 0x100;
        }
        break;
    case 4:
        layout_catalog_entry_grid();
        refresh_catalog_entry_grid(display);
    /* fallthrough */
    case 5:
    case 6:
    case 7:
        for (object_index = 0x1C; object_index < 0x62; object_index++) {
            vector = catalog_display_node_slots[object_index]->vector;
             vector->position.rotation_y -= 0x100;
        }
    /* fallthrough */
    case 12:
    default:
        break;
    }
}

