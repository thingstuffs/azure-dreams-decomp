/* Group history */
#include "shared/item_ids.h"
#include "town/scene/history.h"
#include "engine/item.h"
#include "town/data.h"

/* Advance the group counter and prepend the entry to its twelve-entry history. */
void prepend_entry_to_group_history(s32 entry_index) {
    GameState *game = town_scene_root->town_state;
    s32 entry_id = entry_index;
    s32 variant = get_goods_history_variant();
    s32 group = (s16)town_scene_root->links->item_categories[ITEM_KIND_FURNITURE].records.full[entry_id].flags;
    s32 slot;

    game->goods_history_heads[group]++;
    if (game->goods_history_heads[group] >= group_history_slots[group][variant].entry_count) {
        game->goods_history_heads[group] = 0;
    }
    for (slot = 0; slot < 12; slot++) {
        s32 old_entry = game->goods_history[group][slot];

        game->goods_history[group][slot] = entry_id;
        entry_id = old_entry;
    }
}

/* Select a vertex relative to the list head, print its coordinates, and return its address. */
HistoryVertex *get_indexed_vertex_and_trace(s32 group, s32 n, s32 lookup_variant) {
    s32 vertex_count;
    s32 head;
    HistoryVertex *vertices;
    s32 delta;

    if (group >= 10) {
        return NULL;
    }
    vertex_count = group_history_slots[group][lookup_variant].entry_count;
    head = town_scene_root->town_state->goods_history_heads[group];
    vertices = group_history_slots[group][lookup_variant].entries;
    town_scene_root->services->assert_printf(history_trace_format, history_vertex_index_label, n);
    town_scene_root->services->assert_printf(history_trace_format, history_head_label, head);
    delta = n - head;
    if (vertex_count != 0) {
        if (delta >= 0) {
            delta++;
            n = vertex_count - delta;
        } else {
            n = head - n - 1;
        }
    }
    town_scene_root->services->assert_printf(history_trace_format, history_vertex_index_label, n);
    town_scene_root->services->assert_printf(history_trace_format, history_vertex_x_label, vertices[n].vx);
    town_scene_root->services->assert_printf(history_trace_format, history_vertex_y_label, vertices[n].vy);
    return &vertices[n];
}
