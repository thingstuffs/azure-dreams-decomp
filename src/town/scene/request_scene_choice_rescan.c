#include "common.h"
#include "town/data.h"

/* Sets D_80019184 to one. */
void request_scene_choice_rescan(void) { scene_choice_rescan_requested[0] = 1; }
