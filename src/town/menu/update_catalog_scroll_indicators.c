#include "common.h"
#include "town/menu/catalog_parts.h"
#include "town/menu/catalog.h"
#include "town/menu.h"


extern void **D_80129758[];
extern void **D_8012975C[];
extern u8 catalog_scroll_up_indicator_commands[];
extern u8 catalog_scroll_down_indicator_commands[];

/* Set town slots from an active object's flags, or clear them when inactive. */
void update_catalog_scroll_indicators(CatalogDisplay *object)
{
    if (object->scroll_indicator_visible != 0) {
        if (object->scroll_direction_mask & 1) {
            *D_80129758[0] = catalog_scroll_up_indicator_commands;
        }
        if (object->scroll_direction_mask & 2) {
            *D_8012975C[0] = catalog_scroll_down_indicator_commands;
            return;
        }
    } else {
        ItemMenuPart **state = catalog_display_node_slots;

        state[12]->handler = 0;
        state[13]->handler = 0;
        state[26]->handler = 0;
        state[27]->handler = 0;
    }
}
