#include "engine/menu.h"
#include "common.h"
#include "engine/effect.h"
#include "engine/menu/selection_menu.h"

/* Reinitializes the object, sets up its sub-objects, and initializes its linked object. */
void init_gauge_object(MenuSelectionBody *menu, s32 selection)
{
    set_gauge_context(menu, selection);
    init_gauge_blocks(menu, &menu->gauge, &menu->gauge_block, &menu->gauge_vector);
    initialize_gauge_menu_display_rows(menu->widgets, menu, selection);
}
