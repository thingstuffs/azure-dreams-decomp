#include "slus/data.h"
#include "common.h"
#include "town/scene/hooks.h"

/* Returns the script that answers when a scene has nothing else to say. */
u8 *get_shared_entry_buffer_y(void) { return scene_string_fallback; }
