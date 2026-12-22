#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_grid_data.h"

#include "dungeon/menu/entries.h"

/* The previous-detail transition temporarily clears the catalog handlers.
 * The display argument is passed through both calls while the slots are saved globally. */

void animate_catalog_previous_detail(CatalogDisplay *context)
{
    s32 action_index;
    s32 object_index;
    ItemMenuPart *target_object;
    ItemMenuDisplayPosition *object_data;
    void *data_word;
    u16 object_word;
    s32 clear_index;
    ItemMenuPart **clear_base;
    ItemMenuPart **clear_cursor;
    ItemMenuPart *clear_entry;
    s32 clear_index_2;
    ItemMenuPart **clear_base_2;
    ItemMenuPart **clear_cursor_2;
    ItemMenuPart *clear_entry_2;

    action_index = (s16)(context->transition_frame - 1);
    switch (action_index) {
    case 0:
        context->parts->entries[28]->handler = 0;
        initialize_linked_value_records();
        refresh_catalog_secondary_detail(context);
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(context);
        swap_catalog_paired_entries(context);
        backup_and_clear_linked_values(context);

        clear_index = 14;
        clear_base = catalog_display_node_slots;
        clear_cursor = &clear_base[14];
        do {
            clear_entry = *clear_cursor++;
            clear_index += 1;
            clear_entry->handler = 0;
        } while (clear_index < 16);
        return;
    case 7:
        object_index = 14;
        do {
            target_object = catalog_display_node_slots[object_index];
            data_word = catalog_grid_layout[object_index - 14].data;
            object_index += 1;
            target_object->handler = data_word;
        } while (object_index < 16);
    /* fallthrough */
    case 8:
    case 9:
    case 10:
        object_index = 14;
        do {
            object_data = catalog_display_node_slots[object_index]->vector;
            object_word = object_data->position.rotation_y;
            object_index += 1;
            object_data->position.rotation_y = (u16)(object_word - 0x100);
        } while (object_index < 28);
        return;
    case 11:
        restore_linked_values_from_backup(context);
    /* fallthrough */
    case 12:
    case 13:
    case 14:
        object_index = 14;
        do {
            object_data = catalog_display_node_slots[object_index]->vector;
            object_word = object_data->position.rotation_y;
            object_index += 1;
            object_data->position.rotation_y = (u16)(object_word - 0x100);
        } while (object_index < 28);
        break;
    case 16:
        swap_catalog_paired_entries(context);

        clear_index_2 = 14;
        clear_base_2 = catalog_display_node_slots;
        clear_cursor_2 = &clear_base_2[14];
        do {
            clear_entry_2 = *clear_cursor_2++;
            clear_index_2 += 1;
            clear_entry_2->handler = 0;
        } while (clear_index_2 < 28);
    /* fallthrough */
    case 19:
    default:
        break;
    }
}

/* The two clearing loops each have their own variables, to match the original. */
