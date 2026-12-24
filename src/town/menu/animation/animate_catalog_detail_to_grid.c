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

    switch (display->transition_frame) {
    case 8:
        for (object_index = 0x1C; object_index < 0x1E; object_index++) {
            object = catalog_display_node_slots[object_index];
            initial_data = catalog_grid_layout[object_index - 0x1C].data;
            object->handler = initial_data;
        }
    /* fallthrough */
    case 9:
    case 10:
    case 11:
        for (object_index = 0x1C; object_index < 0x62; object_index++) {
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
        for (object_index = 0x1C; object_index < 0x62; object_index++) {
            vector = catalog_display_node_slots[object_index]->vector;
            vector->position.rotation_y -= 0x100;
        }
    /* fallthrough */
    case 20:
    default:
        break;
    }
}

