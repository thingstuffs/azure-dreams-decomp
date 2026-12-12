#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/history.h"

extern Lookup grandpa_house_event_cell_group_slots[];

/* Processes active entries for the selected variant and updates 2x2 cells for the first group. */
void update_enabled_event_cells(void) {
    s32 cell_x;
    s32 cell_y;
    s32 cell_value;
    s32 y_offset;
    s32 x_offset;
    s32 entry_index;
    s32 group_index;
    s32 count_offset;
    s16 variant;
    s32 second_variant_active;
    s32 initial_x;
    u32 initial_y;
    s32 initial_value;
    Rec_D_80016000 *context;
    void *dispatch_ptr;
    TownResidentPage *page;
    TownServiceTable *services;
    int (*set_cell)();
    TownStateRecord *entry_flags;
    register Entry *position;
    void *group_flags;

    entry_flags = town_scene_root->town_state;
    if (record_value_table_contains(1) == 0) {
        second_variant_active = record_value_table_contains(2);
        variant = 2;
        if (second_variant_active != 0) {
            variant = 1;
        }
        initial_x = 4;
        initial_y = initial_x;
        initial_value = 0;
        dispatch_ptr = (void *)0x80010000;
        page = dispatch_ptr;
        context = page->scene_root;
        page->scene_root = context;
        group_index = initial_value;
        dispatch_ptr = context->services;
    } else {
        variant = 0;
        initial_x = 4;
        initial_y = initial_x;
        initial_value = 0;
        dispatch_ptr = (void *)0x80010000;
        page = dispatch_ptr;
        context = page->scene_root;
        page->scene_root = context;
        group_index = initial_value;
        dispatch_ptr = context->services;
    }
    count_offset = variant * 8;
    services = dispatch_ptr;
    set_cell = services->callback_2D0;
    group_flags = entry_flags;
    set_cell(initial_x, initial_y, initial_value);
    do {
        entry_index = 0;
        if (((Lookup *)((u8 *)grandpa_house_event_cell_group_slots + count_offset))->flag > 0) {
            u8 *entry_counts;

            entry_counts = D_80018FD0 + 0x10;
            do {
                if (((TownStateRecord *)(group_flags + entry_index))->history[0][0] != 0) {
                    position = get_indexed_vertex_and_trace(group_index, entry_index, variant);
                    if (group_index == 0) {
                        x_offset = 0;
                        do {
                            y_offset = 0;
y_cell:
                            cell_value = x_offset + y_offset;
                            cell_x = position->vx + x_offset;
                            cell_y = position->vy + y_offset;
                            town_scene_root->services->callback_2D0(cell_x,
                                cell_y, cell_value);
                            y_offset += 1;
                            if (y_offset < 2) goto y_cell;
                            x_offset += 1;
                        } while (x_offset < 2);
                    }
                    entry_index += 1;
                } else {
                    break;
                }
            } while (entry_index < ((Lookup *)((s8 *)(u32)count_offset + (s32)entry_counts))->flag);
        }
        count_offset += 0x18;
        group_index += 1;
        group_flags += 0xC;
    } while (group_index < 0x10);
}
