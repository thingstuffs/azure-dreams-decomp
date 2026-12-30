#include "common.h"
#include "engine/graphics.h"
#include "slus/display_commands.h"
#include "slus/data.h"

/*
 * Fills the panel outline and its gradient from shared templates.
 */
void init_panel_prims(OutlinedGradientCommands *commands) {
    fill_primitive_pair(commands->outline, panel_primary_primitive_template);
    build_tinted_gradient_rect(commands->fill.slots, panel_primary_primitive_template,
                               panel_gradient_primitive_template);
}
