#include "common.h"
#include "shared/item_menu.h"
#include "town/shop/position.h"

/* Set the positions of the two side indicators (parts 38 and 39). */
void position_item_menu_side_indicators(ItemMenuPart **parts) {
    parts[ITEM_PART_PREVIOUS_PAGE]->position->x = -64;
    parts[ITEM_PART_PREVIOUS_PAGE]->position->y = 48;
    parts[ITEM_PART_NEXT_PAGE]->position->x = 196;
    parts[ITEM_PART_NEXT_PAGE]->position->y = 48;
}
