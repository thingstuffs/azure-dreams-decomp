/* This function exists twice. The other copy has its two callbacks at offsets +0x68 and +0x74, this one at +0x64 and +0x70. */
#include "town/scene/list_setup.h"
#include "common.h"
#include "town/devkit.h"
#include "town/scene.h"
#include "town/devkit/page_trace_methods_data.h"
#include "town/scene/list_setup_data.h"

/* Installs the spawn rows of the scene with this index and replaces their callback numbers through the lookup table,
 * up to the row with flags 0x80. The one caller also passes the page's setup argument, which is not read here. */
void load_record_list_by_index(s32 list_index, s32 argument) {
    TownSpawnEntry *row;

    if (devkit_indexed_list_entered_flag != 0) {
        devkit_page_trace_methods->print(devkit_indexed_list_assert_format, devkit_indexed_list_assert_filename, 0x59);
        devkit_page_trace_methods->set_mode(1);
    }
    devkit_indexed_list_entered_flag = 1;
    scale_index_and_add_offset();
    devkit_indexed_list_owner_pointer[0]->rows = devkit_indexed_scene_row_tables[list_index];
    for (row = devkit_indexed_list_owner_pointer[0]->rows; row->flags != TOWN_SPAWN_LIST_END; row++) {
        row->callback.word = devkit_indexed_row_index_lookup_pointer[0][row->callback.word];
    }
}
