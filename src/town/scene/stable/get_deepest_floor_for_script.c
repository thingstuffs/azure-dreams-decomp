#include "common.h"
#include "town/player.h"

/* Returns the deepest floor reached; the scene script that calls it tests the number. */
s32 get_deepest_floor_for_script(void) { return get_deepest_floor(); }
