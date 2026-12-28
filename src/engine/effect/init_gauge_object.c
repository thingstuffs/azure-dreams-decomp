#include "engine/menu.h"
#include "common.h"
#include "engine/effect.h"
#include "engine/menu/selection_menu.h"

/* Reinitializes the object, sets up its sub-objects, and initializes its linked object. */
void init_selection_menu_display(MenuSelectionBody *menu, s32 selection)
{
    set_selection_menu_context(menu, selection);
    init_selection_menu_root_blocks(menu, &menu->gauge, &menu->gauge_block, &menu->gauge_vector);
    initialize_selection_menu_display_rows(menu->widgets, menu, selection);
}
