/* The same code as func_80874D24, linked at another address. */
#include "common.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/data.h"

/* Pass the indexed table value to set_indexed_flag_bit. */
#include "town/devkit.h"

void set_devkit_flag_by_index(s32 index) {
    set_indexed_flag_bit(devkit_flag_ids[index]);
}

