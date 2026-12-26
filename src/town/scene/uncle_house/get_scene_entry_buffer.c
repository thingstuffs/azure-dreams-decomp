#include "common.h"
#include "town/data.h"

/* Returns the address of D_800178A4. */
void *get_scene_entry_buffer(void) { return &scene_entry_buffer_word; }
