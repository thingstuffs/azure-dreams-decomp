#include "common.h"
#include "town/menu/catalog.h"
#include "town/menu.h"
#include "town/menu/animation.h"

#include "town/menu/catalog_grid_data.h"

/* Updates town object data according to the current state. */
/* The display vector halfword at +2, read as master did through a local view. */
typedef struct S_80125FB8_3 {
    u8 pad_00[0x2];
    u16 unk_02;
} S_80125FB8_3;

void animate_catalog_detail_to_grid(CatalogDisplay *state)
{
    s32 state_index;
    s32 object_index;
    s32 initial_offset;
    s8 *initial_base;
    TownInitialPosition *initial_entry;
    ItemMenuPart *object;
    S_80125FB8_3 *object_data;
    void *initial_data;
    u16 data_value;

    state_index = (s16)(state->transition_frame - 8);
    switch (state_index) {
    case 0:
        object_index = 0x1C;
        initial_base = (s8 *)catalog_grid_layout;
        initial_offset = 0;
        do {
            initial_entry = (TownInitialPosition *)((u32)initial_offset + (unsigned long)initial_base);
            initial_offset += 8;
            object = catalog_display_node_slots[object_index];
            initial_data = initial_entry->data;
            object_index += 1;
            object->handler = initial_data;
        } while (object_index < 0x1E);
    case 1:
    case 2:
    case 3:
        object_index = 0x1C;
        do {
            object_data = (S_80125FB8_3 *)catalog_display_node_slots[object_index]->vector;
            data_value = object_data->unk_02;
            object_index += 1;
            object_data->unk_02 = (u16)(data_value - 0x100);
        } while (object_index < 0x62);
        break;
    case 4:
        layout_catalog_entry_grid();
        refresh_catalog_entry_grid(state);
    case 5:
    case 6:
    case 7:
        object_index = 0x1C;
        do {
            object_data = (S_80125FB8_3 *)catalog_display_node_slots[object_index]->vector;
            data_value = object_data->unk_02;
            object_index += 1;
            object_data->unk_02 = (u16)(data_value - 0x100);
        } while (object_index < 0x62);
    case 12:
    default:
        break;
    }
}

/* MECHANISM: The true-space 0x801260D4 target is a local epilogue edge; a 13-way external-table
   dispatch preserves the 0x18 frame and sole s0 hold. */
