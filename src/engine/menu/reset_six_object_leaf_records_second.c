#include "dungeon/player/held_item_kind_data.h"
#include "common.h"

#include "engine/menu.h"
#include "slus.h"
#include "slus/data.h"

/* Initialize entry data, enable context flags, and set subobject offsets. */
void initialize_gauge_menu_display_rows(MenuSelectionWidgets *widgets, MenuSelectionBody *body, s32 unused_selection)
{
    s32 i;
    MenuDisplayNode *variant_entry;
    u8 *variant_data;

    widgets->rows[SELECTION_COUNT_ROW]->draw_commands = get_menu_count_template(6);
    widgets->rows[1]->draw_commands = menu_leaf_template_0;
    widgets->rows[2]->draw_commands = menu_leaf_template_1;
    widgets->rows[3]->draw_commands = menu_leaf_template_2;
    widgets->rows[4]->draw_commands = menu_leaf_template_3;
    widgets->rows[5]->draw_commands = menu_leaf_template_4;
    variant_entry = widgets->rows[6];
    if (held_item_kind_alias == 0) {
        variant_data = menu_leaf_variant_template_0;
    } else {
        variant_data = menu_leaf_variant_template_1;
    }
    variant_entry->draw_commands = variant_data;
    widgets->rows[SELECTION_CURSOR]->draw_commands = menu_leaf_template_5;
    widgets->rows[SELECTION_SECONDARY_CURSOR]->draw_commands = menu_leaf_template_6;

    body->animation_frames = 1;
    body->animation_tick = 1;
    reset_menu_slot_leaf_records(widgets);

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
