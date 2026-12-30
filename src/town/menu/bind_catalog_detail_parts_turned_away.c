#include "common.h"
#include "town/menu.h"
#include "dungeon/item_view/name_entry_menu.h"
#include "town/menu/catalog_parts.h"

#include "shared/menu_values.h"

/* Give catalog display nodes 14 to 27 their initial handlers and turn each to a half turn about Y. */
void bind_catalog_detail_parts_turned_away(void) {
    s32 i = 0;
    s32 rotation_y = ANGLE_HALF_TURN;
    ItemMenuPart **slots = catalog_display_node_slots;

    slots += CATALOG_SECONDARY_BASE;
    for (; i < 14; i++) {
        slots[i]->handler = catalog_initial_handlers[i].handler;
        slots[i]->vector->position.rotation_y = rotation_y;
    }
}
