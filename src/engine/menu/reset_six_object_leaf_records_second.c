#include "dungeon/player/held_item_kind_data.h"
#include "common.h"

#include "engine/menu.h"
#include "slus.h"
#include "slus/data.h"

/* Initialize entry data, enable context flags, and set subobject offsets. */
void initialize_gauge_menu_display_rows(MenuSelectionWidgets *widgets, MenuSelectionBody *body, s32 unused_selection)
{
    s16 fixed_offset;
    s16 layout_offset;
    s16 shared_offset;
    s32 shared_index;
    s32 fixed_index;
    MenuDisplayNode **shared_entry;
    MenuDisplayNode **fixed_entry;
    MenuDisplayNode *entry;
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

    /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence). */
    do {
        shared_index = 0xA;
    } while (0);
    shared_offset = 0;
    shared_entry = &widgets->rows[SELECTION_SECONDARY_ENTRY];
    layout_offset = -0x28;
    widgets->rows[SELECTION_COUNT_ROW]->block->fields.y = 0;
    do {
        (*shared_entry)->draw_commands = body->secondary_draw_commands;
        shared_index++;
        (*shared_entry)->block->fields.y = layout_offset;
        entry = *shared_entry;
        shared_entry++;
        layout_offset += 0x10;
        *(s16 *) ((u8 *) entry->vector + 0x2) = shared_offset;
        shared_offset += 0xC4;
    } while (shared_index < 0x10);

    fixed_index = 1;
    fixed_offset = 0;
    fixed_entry = &widgets->rows[SELECTION_FIRST_ENTRY];
    do {
        entry = *fixed_entry;
        fixed_entry++;
        fixed_index++;
        *(s16 *) ((u8 *) entry->vector + 0x2) = fixed_offset;
        fixed_offset += 0xC4;
    } while (fixed_index < 6);

    *(s16 *) ((u8 *) widgets->rows[SELECTION_CURSOR]->vector + 0x6) = -4;
}
