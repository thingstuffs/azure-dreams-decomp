#include "common.h"
#include "m2c_compat.h"

/* Stores 1 in D_80017510. */
#include "town/scene/milestone_rewards.h"

void get_local_global_table(void) { D_80017510 = 1; }
