#include "common.h"
#include "engine/menu.h"

/* Animate the selection cursor and the positions and brightness of six entries. */
void animate_six_entry_selection_cursor(MenuSelectionWidgets *widgets, MenuSelectionBody *anim) {
    s32 entry_index;
    u8 *highlight_ptr;
    s32 start_index;
    s32 target_index;
    s32 frame;
    u8 old_highlight;
    u8 highlight;
    u8 next_highlight;
    MenuDisplayNode *entry_widget;
    MenuDisplayNode *cursor_widget;
    u8 *highlight_base;
    s32 cursor_offset;

    start_index = anim->previous_selection;
    cursor_offset = (s32) ((anim->selected_entry - start_index) * (anim->animation_tick << 4)) / anim->animation_frames;
    cursor_offset = cursor_offset - 0x28;
    widgets->rows[SELECTION_CURSOR]->block->fields.y =
        (s16) ((start_index << 4) + cursor_offset);
    widgets->rows[SELECTION_SECONDARY_CURSOR]->block->unsigned_position.y =
        (u16) widgets->rows[SELECTION_CURSOR]->block->unsigned_position.y;
    cursor_widget = widgets->rows[SELECTION_CURSOR];
    cursor_widget->vector->position.offset_y = (s16) ((cursor_widget->block)->unsigned_position.y - 2);
    target_index = anim->selected_entry;
    /* Keep the body base here. Addressing highlight directly changes the loop registers. */
    highlight_base = (u8 *)anim;
    widgets->rows[SELECTION_CURSOR]->vector->position.rotation_z =
        (s16) (-(target_index << 9) - ((s32) ((target_index - anim->previous_selection) * -(anim->animation_tick
        << 9)) / anim->animation_frames));
    for (entry_index = 0; entry_index < 6; entry_index++) {
        highlight_ptr = highlight_base + entry_index + 0xA4;
        old_highlight = *highlight_ptr;
        if (entry_index == anim->selected_entry) {
            next_highlight = old_highlight + ((s32) (8 - old_highlight) / (s32) ((anim->animation_frames - anim->animation_tick) + 1));
        } else {
            next_highlight = old_highlight;
            if (next_highlight != 0) {
                next_highlight -= 1;
            }
        }
        *highlight_ptr = next_highlight;
        highlight = highlight_base[entry_index + 0xA4];
        widgets->rows[SELECTION_FIRST_ENTRY + entry_index]->block->fields.x =
            (s16) highlight;
        widgets->rows[SELECTION_SECONDARY_ENTRY + entry_index]->block->fields.x =
            (s16) (highlight + 0x1E);
        widgets->rows[SELECTION_SECONDARY_ENTRY + entry_index]->block->color.r =
            (highlight_base[entry_index + 0xA4] * 5) + 0x58;
        widgets->rows[SELECTION_SECONDARY_ENTRY + entry_index]->block->color.g =
            (s8) ((highlight_base[entry_index + 0xA4] * 5) + 0x58);
        widgets->rows[SELECTION_SECONDARY_ENTRY + entry_index]->block->color.b =
            (s8) ((highlight_base[entry_index + 0xA4] * 5) + 0x58);
        widgets->rows[SELECTION_FIRST_ENTRY + entry_index]->block->color.r =
            (highlight_base[entry_index + 0xA4] * 5) + 0x58;
        widgets->rows[SELECTION_FIRST_ENTRY + entry_index]->block->color.g =
            (s8) ((highlight_base[entry_index + 0xA4] * 5) + 0x58);
        entry_widget = widgets->rows[SELECTION_FIRST_ENTRY + entry_index];
        entry_widget->block->color.b = (s8) ((highlight_base[entry_index + 0xA4] * 5)
            + 0x58);
    }
    frame = anim->animation_tick;
    if (frame < anim->animation_frames) {
        anim->animation_tick = (s32) (frame + 1);
    }
}
