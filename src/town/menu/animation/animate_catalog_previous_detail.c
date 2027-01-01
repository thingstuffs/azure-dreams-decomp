#include "common.h"
#include "shared/item_menu.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_grid_data.h"

#include "dungeon/item_view/name_entry_menu.h"

/* The previous-detail transition temporarily clears the catalog handlers.
 * Frame 1 saves the handlers of parts 16 through 27 in catalog_handler_backup. Frame 12 restores them. */

void animate_catalog_previous_detail(CatalogDisplay *display) {
    s32 object_index;
    ItemMenuPart *target_object;
    ItemMenuDisplayPosition *vector;
    s32 clear_index;
    ItemMenuPart **clear_base;
    ItemMenuPart **clear_cursor;
    ItemMenuPart *clear_entry;
    ItemMenuPart **clear_base_2;
    ItemMenuPart *clear_entry_2;

    switch (display->transition_frame) {
    case 1:
        display->parts[CATALOG_GRID_BASE]->handler = NULL;
        bind_catalog_detail_parts_turned_away();
        refresh_catalog_secondary_detail(display);
        store_cached_value_at_pointer();
        refresh_catalog_primary_detail(display);
        swap_catalog_paired_entries(display);
        save_and_hide_catalog_detail_handlers(display);

        clear_index = CATALOG_SECONDARY_BASE;
        clear_base = catalog_display_node_slots;
        clear_cursor = &clear_base[CATALOG_SECONDARY_BASE];
        while (clear_index < CATALOG_SECONDARY_CONTENT) {
            clear_entry = *clear_cursor++;
            clear_index += 1;
            clear_entry->handler = NULL;
        }
        return;
    case 8:
        for (object_index = CATALOG_SECONDARY_BASE; object_index < CATALOG_SECONDARY_CONTENT; object_index++) {
            target_object = catalog_display_node_slots[object_index];
            target_object->handler = catalog_grid_layout[object_index - CATALOG_SECONDARY_BASE].draw_commands;
        }
    /* fallthrough */
    case 9:
    case 10:
    case 11:
        for (object_index = CATALOG_SECONDARY_BASE; object_index < CATALOG_GRID_BASE; object_index++) {
            vector = catalog_display_node_slots[object_index]->vector;
            vector->position.rotation_y -= 0x100;
        }
        return;
    case 12:
        restore_catalog_detail_handlers(display);
    /* fallthrough */
    case 13:
    case 14:
    case 15:
        for (object_index = CATALOG_SECONDARY_BASE; object_index < CATALOG_GRID_BASE; object_index++) {
            vector = catalog_display_node_slots[object_index]->vector;
            vector->position.rotation_y -= 0x100;
        }
        break;
    case 17:
        swap_catalog_paired_entries(display);

        clear_index = CATALOG_SECONDARY_BASE;
        clear_base_2 = catalog_display_node_slots;
        clear_cursor = &clear_base_2[CATALOG_SECONDARY_BASE];
        while (clear_index < CATALOG_GRID_BASE) {
            clear_entry_2 = *clear_cursor++;
            clear_index += 1;
            clear_entry_2->handler = NULL;
        }
    /* fallthrough */
    case 20:
    default:
        break;
    }
}

/* The two clearing loops share the index and cursor but have their own base and entry variables, to match the
 * original. */
