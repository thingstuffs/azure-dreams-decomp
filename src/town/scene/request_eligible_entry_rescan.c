#include "town/scene/entry_requests.h"
#include "common.h"
#include "m2c_compat.h"

#include "town/scene.h"
/* Stores 1 in D_800178A8. */
void request_eligible_entry_rescan(void) { D_800178A8 = 1; }
