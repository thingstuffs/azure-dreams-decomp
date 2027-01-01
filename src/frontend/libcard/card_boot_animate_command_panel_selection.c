#include "common.h"
#include "shared/widget_views.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* The next lower value; 0 stays 0. */
static __inline__ s32 step_down(s32 value) {
    if (value != 0) {
        value--;
    }
    return value;
}

/* Animate the selection marker and entry offsets, then advance the frame counter. */
void card_boot_animate_command_panel_selection(CardCommandPanelBody *panel) {
    s32 i;
    s32 step;
    s32 start;
    s32 delta;
    s32 old_offset;
    s32 offset;

    start = panel->previous_selection;
    delta = panel->selected_entry - start;
    step = (delta * (panel->transition_tick << 4)) / panel->transition_frames;
    step += 10;
    panel->entries[CARD_COMMAND_MARKER]->block->fields.y = start * 16 + step;

    for (i = 0; i < CARD_COMMAND_ROWS; i++) {
        old_offset = panel->row_offsets[i];
        panel->row_offsets[i] =
            i == panel->selected_entry
                ? old_offset + (8 - old_offset) / (panel->transition_frames - panel->transition_tick + 1)
                : step_down(old_offset);
        offset = panel->row_offsets[i];
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.x = offset + 36;
        panel->entries[CARD_COMMAND_LABELS + i]->block->fields.x = offset + 143;
        panel->entries[CARD_COMMAND_LEFT + i]->block->fields.x = offset + 9;
        panel->entries[CARD_COMMAND_RIGHT + i]->block->fields.x = offset + 66;
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.color.c.r =
            panel->row_offsets[i] * 3 + MENU_ROW_IDLE_RED_GREEN;
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.color.c.g =
            panel->row_offsets[i] * 3 + MENU_ROW_IDLE_RED_GREEN;
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.color.c.b =
            panel->row_offsets[i] * 4 + MENU_ROW_IDLE_BLUE;
    }

    if (panel->transition_tick < panel->transition_frames) {
        panel->transition_tick++;
    }
}
