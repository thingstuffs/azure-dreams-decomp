#include "common.h"
#include "engine/effect.h"
#include "engine/menu.h"
#include "engine/graphics.h"

/* Starts the ratio ramp using the current counter, advances it, and updates the object. */
void start_selection_menu_opening(MenuSelectionBody *obj)
{
    set_selection_menu_opening_ratio(&obj->gauge, obj->fade_ticks++, 3);

    obj->callback = advance_selection_menu_opening;
    handle_selection_menu_input(obj);
}
