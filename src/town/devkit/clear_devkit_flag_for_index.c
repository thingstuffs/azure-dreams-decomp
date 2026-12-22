#include "common.h"
#include "town/devkit.h"
#include "town/scene/flags.h"
#include "town/data.h"

/* Pass the indexed table value to clear_indexed_flag_bit. */
void clear_devkit_flag_for_index(s32 index) {
    clear_indexed_flag_bit(devkit_flag_ids[index]);
}

