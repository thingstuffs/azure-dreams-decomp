#include "shared/item_ids.h"
#include "common.h"
#include "town/scene/object.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"


/* Passes the grid entry index at row 0xD and column two to select_handler_by_state_code_0x798. */
void select_grid_entry_handler(void) {
    select_handler_by_state_code_0x798(find_carried_item_index(ITEM_KIND_TOWN_ITEM, ITEM_WATER_MEDAL));
}
