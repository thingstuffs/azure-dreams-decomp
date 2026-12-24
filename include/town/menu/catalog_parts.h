#ifndef TOWN_MENU_CATALOG_PARTS_H
#define TOWN_MENU_CATALOG_PARTS_H

#include "shared/item_menu.h"
#include "town/menu/catalog_frame_data.h"

/* Slots 0 to 96 of the part table are display parts; the last one carries the selection cursor. */
#define CATALOG_CURSOR_PART 97

extern ItemMenuPart *catalog_display_node_slots[98];

#endif
