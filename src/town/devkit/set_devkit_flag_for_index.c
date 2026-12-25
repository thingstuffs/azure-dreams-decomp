#include "common.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/devkit.h"

/* Set the flag at index of the flag list. */
void set_devkit_flag_for_index(s32 index) {
    set_indexed_flag(devkit_flag_ids[index]);
}

