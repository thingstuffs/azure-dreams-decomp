#include "common.h"
#include "engine/effect.h"
#include "engine/menu.h"
#include "engine/graphics.h"

/* Starts the ratio ramp using the current counter, advances it, and updates the object. */
void start_gauge_ramp(MenuSelectionBody *obj)
{
    set_gauge_color_ratio(&obj->gauge, obj->fade_ticks++, 3);

    obj->callback = advance_gauge_ramp_and_decay;
    handle_selection_menu_input(obj);
}
