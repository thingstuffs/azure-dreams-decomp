#include "common.h"
#include "m2c_compat.h"
#include "town.h"
#include "town/data.h"

/* Returns the address of D_800170B0. */
s32 *get_scene_entry_buffer_e(void) {
    return &scene_entry_e_buffer;
}
