#include "common.h"
#include "engine/menu.h"

/* The next lower value; 0 stays 0. */
static __inline__ s32 step_down(s32 value) {
    if (value != 0) {
        value--;
    }
    return value;
}

/* Animate the selection cursor and the positions and brightness of six entries. */
void animate_six_entry_selection_cursor(MenuSelectionWidgets *widgets, MenuSelectionBody *anim) {
    s32 i;
    s32 step;
    s32 start;
    s32 target;
    s32 old_highlight;
    s32 highlight;

    start = anim->previous_selection;
    step = ((anim->selected_entry - start) * (anim->animation_tick << 4)) / anim->animation_frames;
    step -= 40;
    widgets->rows[SELECTION_CURSOR]->block->fields.y = start * 16 + step;
    widgets->rows[SELECTION_SECONDARY_CURSOR]->block->fields.y =
        widgets->rows[SELECTION_CURSOR]->block->fields.y;
    widgets->rows[SELECTION_CURSOR]->vector->position.offset_y =
        widgets->rows[SELECTION_CURSOR]->block->fields.y - 2;
    target = anim->selected_entry;
    widgets->rows[SELECTION_CURSOR]->vector->position.rotation_z =
        -(target << 9) - (target - anim->previous_selection) * -(anim->animation_tick << 9) / anim->animation_frames;

    for (i = 0; i < 6; i++) {
        old_highlight = anim->highlight[i];
        anim->highlight[i] =
            i == anim->selected_entry
                ? old_highlight + (8 - old_highlight) / (anim->animation_frames - anim->animation_tick + 1)
                : step_down(old_highlight);
        highlight = anim->highlight[i];
        widgets->rows[SELECTION_FIRST_ENTRY + i]->block->fields.x = highlight;
        widgets->rows[SELECTION_SECONDARY_ENTRY + i]->block->fields.x = highlight + 30;
        widgets->rows[SELECTION_SECONDARY_ENTRY + i]->block->fields.color.c.r =
            anim->highlight[i] * 5 + SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_SECONDARY_ENTRY + i]->block->fields.color.c.g =
            anim->highlight[i] * 5 + SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_SECONDARY_ENTRY + i]->block->fields.color.c.b =
            anim->highlight[i] * 5 + SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_FIRST_ENTRY + i]->block->fields.color.c.r =
            anim->highlight[i] * 5 + SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_FIRST_ENTRY + i]->block->fields.color.c.g =
            anim->highlight[i] * 5 + SELECTION_BASE_SHADE;
        widgets->rows[SELECTION_FIRST_ENTRY + i]->block->fields.color.c.b =
            anim->highlight[i] * 5 + SELECTION_BASE_SHADE;
    }

    if (anim->animation_tick < anim->animation_frames) {
        anim->animation_tick++;
    }
}
