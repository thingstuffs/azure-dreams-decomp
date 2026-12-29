#include "common.h"
#include "engine/menu/animated_panel.h"
#include "engine/menu.h"

/*
 * Adds half the signed target-minus-current delta to each X/Y coordinate, using arithmetic shifts
 * for rounding.
 */
void ease_panel_toward_target(AnimatedMenuPanelBody *panel) {
    s32 delta_x, delta_y;
    delta_x = panel->target_x - panel->elements[0].block.fields.x;
    panel->elements[0].block.fields.x = panel->elements[0].block.fields.x + (delta_x >> 1);
    delta_y = panel->target_y - panel->elements[0].block.fields.y;
    panel->elements[0].block.fields.y = panel->elements[0].block.fields.y + (delta_y >> 1);
}
