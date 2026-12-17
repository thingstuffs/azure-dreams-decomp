#include "common.h"
#include "town/scene_entry_sources.h"
#include "town.h"

/* Returns a pointer to scene_entry_d_buffer. */
s32 *get_scene_entry_buffer_d(void) {
    return &scene_entry_d_buffer;
}
