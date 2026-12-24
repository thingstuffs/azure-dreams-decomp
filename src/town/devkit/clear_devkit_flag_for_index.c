#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

/* Clear the flag at index of the flag list. */
void clear_devkit_flag_for_index(s32 index) {
    clear_indexed_flag(devkit_flag_ids[index]);
}

