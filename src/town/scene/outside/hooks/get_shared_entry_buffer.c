#include "common.h"
#include "town/scene/hooks/entry_buffer_data.h"
#include "town/scene/hooks.h"

/* Returns a pointer to scene_shared_entry_buffer. */
s32 *get_shared_entry_buffer(void) {
    return &scene_shared_entry_buffer;
}
