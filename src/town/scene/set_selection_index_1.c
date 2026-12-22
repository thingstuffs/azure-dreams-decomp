#include "town/data.h"
#include "town/scene/entry_requests.h"
#include "common.h"
#include "town/scene.h"

/* Request another pass through the eligible entries in town bank 671800. */
void set_selection_index_1(void) { sbs48_rescan_requested = 1; }
