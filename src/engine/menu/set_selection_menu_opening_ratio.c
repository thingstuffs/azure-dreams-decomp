#include "common.h"
#include "shared/direction.h"
#include "engine/graphics.h"
#include "engine/menu/selection_menu.h"

/* Sets equal RGB components and two scaled fields from the supplied ratio. */
void set_selection_menu_opening_ratio(MenuDisplayNode *gauge, s32 numerator, s32 denominator) {
    s32 intensity = (numerator * 80) / denominator;
    s32 depth;
    s32 rotation_y;
    s32 negative_ratio_128 = (-(numerator * 128)) / denominator;
    s32 ratio_1024 = (numerator * ANGLE_QUARTER_TURN) / denominator;

    MenuDisplayBlock *block;

    intensity += 0x30;
    block = gauge->block;
    block->fields.color.c.r = block->fields.color.c.g = block->fields.color.c.b = intensity;

    depth = 384 - negative_ratio_128;
    gauge->block->fields.depth = depth;

    rotation_y = ANGLE_QUARTER_TURN - ratio_1024;
    gauge->vector->position.rotation_y = rotation_y;
}
