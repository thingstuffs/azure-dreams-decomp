#include "town/data.h"
#include "town/scene/entry_requests.h"
#include "common.h"
#include "town/scene.h"

/* Request another pass through the eligible entries in town bank 671800. */
void request_sbs48_rescan(void) { sbs48_rescan_requested = 1; }
