#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_parts.h"

/* Run one frame of the change to the next detail: redraw both panels on frame 1, later turn parts 14 to 27 about Y
 * and clear their handlers. */
void animate_catalog_next_detail(CatalogDisplay *obj) {
    s32 i;

    switch ((s16)obj->transition_frame) {
    case 1:
        obj->parts[CATALOG_GRID_BASE]->handler = NULL;
        bind_catalog_detail_parts_facing_front();
        refresh_catalog_secondary_detail(obj);
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(obj);
        break;

    case 8:
    case 9:
    case 10:
        for (i = CATALOG_SECONDARY_BASE; i < CATALOG_GRID_BASE; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        break;
    case 11:
        for (i = CATALOG_SECONDARY_CONTENT; i < CATALOG_GRID_BASE; i++) {
            catalog_display_node_slots[i]->handler = NULL;
        }
    /* fallthrough */
    case 12:
    case 13:
    case 14:
        for (i = CATALOG_SECONDARY_BASE; i < CATALOG_GRID_BASE; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        break;

    case 15:
    {
        s32 entry_index;
        ItemMenuPart **entries;
        ItemMenuPart *entry;
        ItemMenuDisplayPosition *vector;

        entry_index = CATALOG_SECONDARY_BASE;
        entries = catalog_display_node_slots;
        while (entry_index < CATALOG_GRID_BASE) {
            entry = entries[entry_index];
            vector = entry->vector;
            vector->position.rotation_y += 0x100;
            entry_index++;
        }

        entry_index = CATALOG_SECONDARY_BASE;
        entries = catalog_display_node_slots;
        while (entry_index < CATALOG_SECONDARY_CONTENT) {
            entries[entry_index]->handler = NULL;
            entry_index++;
        }
        break;
    }

    case 20:
    default:
        break;
    }
}
