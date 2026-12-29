#include "town/data.h"
#include "common.h"

/* Stores 1 in home_bath_rescan_requested. */
#include "town/scene/milestone_rewards.h"
#include "town/scene/entry_requests.h"

void request_home_bath_rescan(void) { home_bath_rescan_requested = 1; }
