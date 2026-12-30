#include "common.h"
#include "engine/menu/animated_panel.h"
#include "shared/menu_display.h"
#include "engine/menu.h"

#define PANEL_LABEL 3

/* Offset the first block by subtracting (160, 128), then assign commands and positions to the other three. Place
 * the background at half the supplied width. */
void init_menu_panel_blocks(AnimatedMenuPanelBody *panel, s32 x, s32 y, s16 extent) {
    MenuDisplayBlock *block;
    s16 x_offset, y_offset;

    block = &panel->elements[0].block;
    x_offset = x - 160;
    y_offset = y - 128;
    panel->elements[0].link.draw_commands = NULL;
    block->fields.x = x_offset;
    block->fields.y = y_offset;
    block->fields.depth = 512;
    block->fields.order = MENU_DISPLAY_ORDER_DEFAULT;

    block = &panel->elements[1].block;
    panel->elements[1].link.draw_commands = panel->style_commands;
    block->fields.x = 12;
    block->fields.y = 14;

    block = &panel->elements[2].block;
    panel->elements[2].link.draw_commands = panel->background;
    block->fields.x = extent / 2;
    block->fields.y = 8;

    block = &panel->elements[PANEL_LABEL].block;
    panel->elements[PANEL_LABEL].link.draw_commands = panel->label;
    block->fields.x = 148;
    block->fields.y = 129;
}
