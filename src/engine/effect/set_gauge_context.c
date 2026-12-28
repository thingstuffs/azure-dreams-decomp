#include "engine/menu/selection_menu.h"
#include "common.h"
#include "engine/graphics.h"
#include "engine/effect.h"

/* Set the initial selection, initialize the secondary commands and start the gauge ramp. */
void set_selection_menu_context(MenuSelectionBody *menu, s32 selection)
{
    menu->selected_entry = selection;
    init_panel_prims(menu->secondary_draw_commands);
    menu->callback = start_selection_menu_opening;
}
