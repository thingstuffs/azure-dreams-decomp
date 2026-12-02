#include "town/devkit/list_methods_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

typedef struct {
    u8 pad10[0x10];
    void *row_data;
} GlobalState;

extern GlobalState *devkit_grid_list_owner_ptr[];
extern void advance_table_index_by_eight_byte_stride(void);

/* Selects a record list and resolves its indices through the global lookup table. */
void grid_resolve_indexed_records(s32 list_index) {
    void *records;

    if (devkit_grid_list_busy_flag != 0) {
        devkit_trace_methods->print(devkit_grid_assert_format, devkit_grid_assert_filename, 0x59);
        devkit_trace_methods->set_mode(1);
    }
    devkit_grid_list_busy_flag = 1;
    advance_table_index_by_eight_byte_stride();
    devkit_grid_list_owner_ptr[0]->row_data = (void *)devkit_grid_scene_row_tables[list_index];
    records = devkit_grid_list_owner_ptr[0]->row_data;
    if (((u8 *)records)[1] != 0x80) {
        s32 end_tag = 0x80;
        s32 i = 0;
        u8 *tags = (u8 *)records + 1;
        do {
            *(s32 *)(tags + i * 0x14 + 0xB) = devkit_grid_row_index_lookup[0][*(s32 *)(tags + i * 0x14 + 0xB)];
            i++;
        } while (tags[i * 0x14] != end_tag);
    }
}
