#include "common.h"
#include "town/scene_entry_sources.h"
#include "town.h"

/* Returns the address of scene_entry_f_buffer. */
void *get_scene_entry_buffer_f(void) {
    return scene_entry_f_buffer;
}
