/* Relinked copy of town/func_80880298 (func_80880298.c); its callback table puts the two entries at +0x64/+0x70 (twin +0x68/+0x74), otherwise retail differs only at relocation sites. */
#include "town/scene/list_setup.h"
#include "common.h"
#include "town/devkit.h"
#include "town/scene.h"
#include "town/devkit/page_trace_methods_data.h"
extern TownSceneListOwner *devkit_indexed_list_owner_pointer[];

/* Selects a record list and resolves its indices through the global lookup table. */
void load_record_list_by_index(s32 list_index) {
    TownSceneListRow *records;

    if (devkit_indexed_list_entered_flag != 0) {
        devkit_page_trace_methods->print(devkit_indexed_list_assert_format, devkit_indexed_list_assert_filename, 0x59);
        devkit_page_trace_methods->callback70(1);
    }
    devkit_indexed_list_entered_flag = 1;
    shift_index_and_add_offset_c();
    devkit_indexed_list_owner_pointer[0]->rows = devkit_indexed_scene_row_tables[list_index];
    records = devkit_indexed_list_owner_pointer[0]->rows;
    if (records->tag != 0x80) {
        s32 end_tag = 0x80;
        s32 i = 0;
        u8 *tags = &records->tag;
        do {
            TownSceneListRow *row = (TownSceneListRow *)(tags + i * sizeof(*row) - 1);
            row->key = devkit_indexed_row_index_lookup_pointer[0][row->key];
            i++;
        } while (tags[i * sizeof(*records)] != end_tag);
    }
}
