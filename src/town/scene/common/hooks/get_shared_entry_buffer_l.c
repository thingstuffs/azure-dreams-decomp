#include "common.h"
#include "town/scene/hooks.h"

/* Return a pointer to the start of scene_shared_buffer_l. */
u8 *get_shared_entry_buffer_l(void) { return scene_shared_buffer_l; }
