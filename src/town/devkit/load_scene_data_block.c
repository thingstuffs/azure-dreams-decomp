#include "common.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"
#include "town/data.h"

typedef struct {
    u8 pad00[0x10];
    u8 *data;
} TownObject;

extern TownObject *D_807030AC;

/* Reset the town display, pick the scene's data block and relocate its pointer table. */
void load_scene_data_block(s32 scene, s32 mode)
{
    s32 sentinel;
    u8 *ptr;
    s32 first;

    if (devkit_block_list_busy_flag != 0) {
        devkit_runtime_methods->print(devkit_block_assert_format, devkit_block_assert_filename, 0xE2);
        devkit_runtime_methods->set_mode(1);
    }

    devkit_block_list_busy_flag = 1;
    scale_stored_value_and_base();

    if (mode == (2)) {
        D_807030AC->data = devkit_block_override_scene_rows;
    } else {
        D_807030AC->data = devkit_block_scene_row_tables[scene];
    }
    ptr = D_807030AC->data;
    first = ptr[1];
    sentinel = 0x80;
    if (first != sentinel) {
        s32 terminator;
        terminator = 0x80;
        ptr++;
loop_0:
        {
            u32 index = *(u32 *)(ptr + 11);
            u8 **table = devkit_block_row_index_lookup;
            *(u32 *)(ptr + 11) = (u32)table[index];
            ptr += 20;
        }
        if (*ptr != terminator)
            goto loop_0;
    }
}
