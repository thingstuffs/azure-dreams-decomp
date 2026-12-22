#include "common.h"
#include "shared/widget_views.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Animate the selection marker and entry offsets, then advance the frame counter. */
s32 card_boot_animate_command_panel_selection(CardCommandPanelBody *panel)
{
    s32 start_index;
    s32 index_delta;
    s32 scaled_frame;
    s32 position_delta;
    s32 frame;
    s32 end_frame;
    s32 entry_index;
    s32 next_tick;
    s32 result_2;
    u8 *offset_slot;
    s32 old_offset;
    s32 next_offset;
    u8 offset;
    CardChoiceDisplayNode *color_node;
    CardChoiceDisplayNode *marker_node;
    MenuDisplayBlock *marker_data;

    start_index = panel->previous_selection;
    index_delta = panel->selected_entry - start_index;
    scaled_frame = panel->animation_tick * 0x10;
    position_delta = (index_delta * scaled_frame) / panel->animation_frames;
    entry_index = 0;
    marker_node = panel->entries[CARD_COMMAND_MARKER];
    marker_data = marker_node->block;
    position_delta += 10;
    marker_data->fields.y = start_index * 0x10 + position_delta;

    do {
        old_offset = panel->row_offsets[entry_index];
        /* Keep the byte-walk address used by the retail induction. */
        offset_slot = ((u8 *)panel + entry_index) + 0x7C;
        if (entry_index == panel->selected_entry) {
            s32 offset_left;
            s32 active_offset;
            s32 offset_step;

            active_offset = old_offset;
            offset_left = 8;
            result_2 = panel->animation_frames;
            frame = panel->animation_tick;
            offset_left -= active_offset;
            result_2 -= frame;
            result_2++;
            offset_step = offset_left / result_2;
            next_offset = active_offset + offset_step;
        } else {
            next_offset = old_offset;
            if (next_offset != 0) {
                next_offset--;
            }
        }
        *offset_slot = next_offset;
        offset = panel->row_offsets[entry_index];

        panel->entries[CARD_COMMAND_HIGHLIGHT + entry_index]->block->fields.x =
            offset + 0x24;
        panel->entries[CARD_COMMAND_LABELS + entry_index]->block->fields.x =
            offset + 0x8F;
        panel->entries[CARD_COMMAND_LEFT + entry_index]->block->fields.x =
            offset + 9;
        panel->entries[CARD_COMMAND_RIGHT + entry_index]->block->fields.x =
            offset + 0x42;

        panel->entries[CARD_COMMAND_HIGHLIGHT + entry_index]->block->color.r =
            panel->row_offsets[entry_index] * 3 + 0x68;
        panel->entries[CARD_COMMAND_HIGHLIGHT + entry_index]->block->color.g =
            panel->row_offsets[entry_index] * 3 + 0x68;
        color_node = panel->entries[CARD_COMMAND_HIGHLIGHT + entry_index];
        color_node->block->color.b =
            panel->row_offsets[entry_index] * 4 + 0x60;
        entry_index++;
    } while (entry_index < 3);

    end_frame = panel->animation_tick;
    if (end_frame < panel->animation_frames) {
        next_tick = end_frame + 1;
        panel->animation_tick = next_tick;
    } else {
        next_tick = end_frame + 1;
    }
    return next_tick;
}
