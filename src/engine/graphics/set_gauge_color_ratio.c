#include "common.h"
#include "engine/graphics.h"
#include "engine/menu/selection_menu.h"

/* Sets equal RGB components and two scaled fields from the supplied ratio. */
void set_selection_menu_opening_ratio(MenuDisplayNode *outputs, s32 numerator, s32 denominator) {
    s32 output_value = (numerator * 80) / denominator;
    s32 negative_ratio_128 = (-(numerator * 128)) / denominator;
    s32 ratio_1024 = (numerator * 1024) / denominator;

    MenuDisplayBlock *primary_output;

    output_value += 0x30;
    primary_output = outputs->block;
    primary_output->color.c.r = primary_output->color.c.g = primary_output->color.c.b = output_value;

    output_value = 0x180 - negative_ratio_128;
    outputs->block->fields.depth = output_value;

    output_value = 0x400 - ratio_1024;
    outputs->vector->position.rotation_y = output_value;
}
