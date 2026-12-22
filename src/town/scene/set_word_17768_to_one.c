#include "town/data.h"
#include "common.h"
#include "town/scene.h"

/* Stores 1 in scene_toggle_rescan_requested. */
void set_word_17768_to_one(void) { scene_toggle_rescan_requested = 1; }
