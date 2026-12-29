#include "common.h"
#include "frontend/card/command_panel.h"
#include "frontend/card.h"

/* The next lower value; 0 stays 0. */
static __inline__ s32 step_down(s32 value)
{
    if (value != 0) {
        value--;
    }
    return value;
}

/* Animate the menu selection marker and each row's horizontal offset and color. */
void card_animate_selection_marker_rows(CardDevCommandPanel *panel)
{
    s32 i;
    s32 step;
    s32 start;
    s32 delta;
    s32 old_offset;
    s32 offset;

    start = panel->start_row;
    delta = panel->target_row - start;
    step = (delta * (panel->frame << 4)) / panel->frames;
    step += 10;
    panel->entries[CARD_OPTION_MARKER]->block->fields.y = start * 16 + step;

    for (i = 0; i < CARD_OPTION_COUNT; i++) {
        old_offset = panel->row_offsets[i];
        panel->row_offsets[i] = i == panel->target_row
            ? (step = (8 - old_offset) / (panel->frames - panel->frame + 1), old_offset + step)
            : step_down(old_offset);
        offset = panel->row_offsets[i];
        panel->entries[CARD_OPTION_HIGHLIGHT + i]->block->fields.x = offset + 0x24;
        panel->entries[CARD_OPTION_LABELS + i]->block->fields.x = offset + 0x8F;
        panel->entries[CARD_OPTION_LEFT + i]->block->fields.x = offset + 9;
        panel->entries[CARD_OPTION_RIGHT + i]->block->fields.x = offset + 0x42;
        panel->entries[CARD_OPTION_HIGHLIGHT + i]->block->fields.color.c.r =
            panel->row_offsets[i] * 3 + MENU_ROW_IDLE_RED_GREEN;
        panel->entries[CARD_OPTION_HIGHLIGHT + i]->block->fields.color.c.g =
            panel->row_offsets[i] * 3 + MENU_ROW_IDLE_RED_GREEN;
        panel->entries[CARD_OPTION_HIGHLIGHT + i]->block->fields.color.c.b =
            panel->row_offsets[i] * 4 + MENU_ROW_IDLE_BLUE;
    }

    if (panel->frame < panel->frames)
        panel->frame++;
}
