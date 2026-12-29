#include "slus/data.h"
#include "common.h"

/* Returns the script that answers when a scene has nothing else to say. */
u8 *get_scene_string_fallback(void) { return scene_string_fallback; }
