#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_grid_data.h"

#include "dungeon/menu/entries.h"

/* The previous-detail transition temporarily clears the catalog handlers.
 * The display argument is passed through both calls while the slots are saved globally. */

void animate_catalog_previous_detail(CatalogDisplay *display)
{
    s32 action_index;
    s32 object_index;
    ItemMenuPart *target_object;
    ItemMenuDisplayPosition *object_data;
    s32 clear_index;
    ItemMenuPart **clear_base;
    ItemMenuPart **clear_cursor;
    ItemMenuPart *clear_entry;
    ItemMenuPart **clear_base_2;
    ItemMenuPart *clear_entry_2;

    action_index = (s16)(display->transition_frame - 1);
    switch (action_index) {
    case 0:
        display->parts->entries[28]->handler = 0;
        initialize_linked_value_records();
        refresh_catalog_secondary_detail(display);
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(display);
        swap_catalog_paired_entries(display);
        backup_and_clear_linked_values(display);

        clear_index = 14;
        clear_base = catalog_display_node_slots;
        clear_cursor = &clear_base[14];
        while (clear_index < 16) {
            clear_entry = *clear_cursor++;
            clear_index += 1;
            clear_entry->handler = 0;
        }
        return;
    case 7:
        for (object_index = 14; object_index < 16; object_index++) {
            target_object = catalog_display_node_slots[object_index];
            target_object->handler = catalog_grid_layout[object_index - 14].data;
        }
    /* fallthrough */
    case 8:
    case 9:
    case 10:
        for (object_index = 14; object_index < 28; object_index++) {
            object_data = catalog_display_node_slots[object_index]->vector;
             object_data->position.rotation_y -= 0x100;
        }
        return;
    case 11:
        restore_linked_values_from_backup(display);
    /* fallthrough */
    case 12:
    case 13:
    case 14:
        for (object_index = 14; object_index < 28; object_index++) {
            object_data = catalog_display_node_slots[object_index]->vector;
             object_data->position.rotation_y -= 0x100;
        }
        break;
    case 16:
        swap_catalog_paired_entries(display);

        clear_index = 14;
        clear_base_2 = catalog_display_node_slots;
        clear_cursor = &clear_base_2[14];
        while (clear_index < 28) {
            clear_entry_2 = *clear_cursor++;
            clear_index += 1;
            clear_entry_2->handler = 0;
        }
    /* fallthrough */
    case 19:
    default:
        break;
    }
}

/* The two clearing loops each have their own variables, to match the original. */
