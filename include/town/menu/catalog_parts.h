#ifndef TOWN_MENU_CATALOG_PARTS_H
#define TOWN_MENU_CATALOG_PARTS_H

#include "shared/item_menu.h"
#include "town/menu/catalog_frame_data.h"

#define CATALOG_SECONDARY_BASE 14 /* Start the secondary detail panel after the primary panel */
#define CATALOG_SECONDARY_CONTENT 16 /* Start the secondary content that can be hidden while its frame turns */
#define CATALOG_GRID_BASE 0x1C /* Start the grid immediately after the two detail panels */
#define CATALOG_GRID_PAGE_PART 0x1E /* Place the page graphic after the two grid parts that turn separately */
/* Slots 0 to 96 of the part table are display parts; the last one carries the selection cursor. */
#define CATALOG_CURSOR_PART 97
#define CATALOG_PART_COUNT 98

extern ItemMenuPart *catalog_display_node_slots[CATALOG_PART_COUNT];

/* Each catalog number occupies a fixed group of parts in the grid. */
enum CatalogNumberLayout {
    CATALOG_NUMBER_PARTS = 3, /* Reserve a marker and two decimal digits for each entry */
};

#endif
