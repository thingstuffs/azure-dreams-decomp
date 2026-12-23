#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_parts.h"

/* Resets the object or updates entry values and words according to its state. */
void animate_catalog_next_detail(CatalogDisplay *obj)
{
    s32 i;

    switch ((s16)(obj->transition_frame - 1)) {
    case 0:
        obj->parts->entries[28]->handler = 0;
        reset_linked_value_records();
        refresh_catalog_secondary_detail(obj);
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(obj);
        break;

    case 7:
    case 8:
    case 9:
        for (i = 14; i < 28; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        break;
    case 10:
        for (i = 16; i < 28; i++) {
            catalog_display_node_slots[i]->handler = 0;
        }
    /* fallthrough */
    case 11:
    case 12:
    case 13:
        for (i = 14; i < 28; i++) {
            catalog_display_node_slots[i]->vector->position.rotation_y += 0x100;
        }
        break;

    case 14:
    {
        s32 entry_index;
        ItemMenuPart **entries;
        ItemMenuPart *entry;
        ItemMenuDisplayPosition *inner;

        entry_index = 14;
        entries = catalog_display_node_slots;
        while (entry_index < 28) {
            entry = entries[entry_index];
            inner = entry->vector;
            inner->position.rotation_y += 0x100;
            entry_index++;
        }

        entry_index = 14;
        entries = catalog_display_node_slots;
        while (entry_index < 16) {
            entries[entry_index]->handler = 0;
            entry_index++;
        }
        break;
    }

    case 19:
    default:
        break;
    }
}
