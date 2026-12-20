#include "common.h"
#include "town/data.h"

/* Sets D_80019184 to one. */
void set_d_80019184_to_one(void) { scene_choice_rescan_requested[0] = 1; }
