#include "engine/menu/selection_menu.h"
#include "common.h"
#include "engine/graphics.h"
#include "engine/effect.h"

/* Set the initial selection, initialize the secondary commands and start the gauge ramp. */
void set_gauge_context(MenuSelectionBody *object, s32 selection)
{
    object->selected_entry = selection;
    init_panel_prims(object->secondary_draw_commands);
    object->callback = start_gauge_ramp;
}
