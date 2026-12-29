#include "town/data.h"
#include "common.h"
#include "town/scene/motion.h"
#include "town/scene/entry_requests.h"

/* Stores 1 in vivian_outing_rescan_requested. */
void request_vivian_outing_rescan(void) { vivian_outing_rescan_requested = 1; }
