#include "dungeon/player/held_item_kind_data.h"
#include "common.h"

#include "engine/menu.h"
#include "slus.h"
#include "slus/data.h"
#include "shared/item_ids.h"

/* Return the display template for a menu row count from the global table. */
void *get_menu_count_template(int count)
{
    return menu_count_template_table[count];
}

/* Sets the draw commands of the selection menu's rows and cursors and places the rows at their starting positions and
 * turns. */
void initialize_selection_menu_display_rows(MenuSelectionWidgets *widgets, MenuSelectionBody *body, s32 unused_selection)
{
    s32 i;
    MenuDisplayNode *variant_entry;
    u8 *variant_data;

    widgets->rows[SELECTION_COUNT_ROW]->draw_commands = get_menu_count_template(6);
    widgets->rows[SELECTION_FIRST_ENTRY]->draw_commands = menu_leaf_template_0;
    widgets->rows[2]->draw_commands = menu_leaf_template_1;
    widgets->rows[3]->draw_commands = menu_leaf_template_2;
    widgets->rows[4]->draw_commands = menu_leaf_template_3;
    widgets->rows[5]->draw_commands = menu_leaf_template_4;
    variant_entry = widgets->rows[6];
    if (held_item_record.kind == ITEM_KIND_NONE) {
        variant_data = menu_leaf_variant_template_0;
    } else {
        variant_data = menu_leaf_variant_template_1;
    }
    variant_entry->draw_commands = variant_data;
    widgets->rows[SELECTION_CURSOR]->draw_commands = selection_cursor_commands;
    widgets->rows[SELECTION_SECONDARY_CURSOR]->draw_commands = menu_cursor_template;

    body->animation_frames = 1;
    body->animation_tick = 1;
    reset_menu_row_positions_and_colors(widgets);

    widgets->rows[SELECTION_COUNT_ROW]->block->fields.y = 0;
    for (i = SELECTION_SECONDARY_ENTRY; i < SELECTION_SECONDARY_ENTRY + 6; i++) {
        widgets->rows[i]->draw_commands = body->secondary_draw_commands;
        widgets->rows[i]->block->fields.y = (i - SELECTION_SECONDARY_ENTRY) * 0x10 - 0x28;
        widgets->rows[i]->vector->position.rotation_y = (i - SELECTION_SECONDARY_ENTRY) * 0xC4;
    }
    for (i = SELECTION_FIRST_ENTRY; i < SELECTION_FIRST_ENTRY + 5; i++) {
        widgets->rows[i]->vector->position.rotation_y = (i - SELECTION_FIRST_ENTRY) * 0xC4;
    }
    widgets->rows[SELECTION_CURSOR]->vector->position.offset_x = -4;
}
