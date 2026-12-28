/* Group history */
#include "town/scene/history.h"
#include "engine/item.h"
#include "town/data.h"

/* Advance the group counter and prepend the entry to its twelve-entry history. */
void prepend_entry_to_group_history(s32 entry_index) {
    GameState *state = town_scene_root->town_state;
    s32 entry_id = entry_index;
    s32 variant = get_goods_history_variant();
    s32 group = (s16)town_scene_root->links->item_categories[0x18].records.full[entry_id].flags;
    s32 slot;

    state->goods_history_heads[group]++;
    if (state->goods_history_heads[group] >= group_history_slots[group][variant].entry_count) {
        state->goods_history_heads[group] = 0;
    }
    for (slot = 0; slot < 12; slot++) {
        s32 old_entry = state->goods_history[group][slot];

        state->goods_history[group][slot] = entry_id;
        entry_id = old_entry;
    }
}

/* Select a vertex relative to the list head, print its coordinates, and return its address. */
HistoryVertex *get_indexed_vertex_and_trace(s32 group, s32 n, s32 lookup_variant) {
    s32 lookup_flag;
    s32 head;
    HistoryVertex *ptr;
    s32 delta;

    if (group >= 10) {
        return 0;
    }
    lookup_flag = group_history_slots[group][lookup_variant].entry_count;
    head = town_scene_root->town_state->goods_history_heads[group];
    ptr = group_history_slots[group][lookup_variant].entries;
    town_scene_root->services->assert_printf(history_trace_format, history_vertex_index_label, n);
    town_scene_root->services->assert_printf(history_trace_format, history_head_label, head);
    delta = n - head;
    if (lookup_flag != 0) {
        if (delta >= 0) {
            delta++;
            n = lookup_flag - delta;
        } else {
            n = head - n - 1;
        }
    }
    town_scene_root->services->assert_printf(history_trace_format, history_vertex_index_label, n);
    town_scene_root->services->assert_printf(history_trace_format, history_vertex_x_label, ptr[n].vx);
    town_scene_root->services->assert_printf(history_trace_format, history_vertex_y_label, ptr[n].vy);
    return &ptr[n];
}
