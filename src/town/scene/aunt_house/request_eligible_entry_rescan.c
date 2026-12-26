#include "town/data.h"
#include "town/scene/entry_requests.h"
#include "common.h"

#include "town/scene.h"
/* Stores 1 in scene_entry_h_rescan_requested. */
void request_eligible_entry_rescan(void) { scene_entry_h_rescan_requested = 1; }
