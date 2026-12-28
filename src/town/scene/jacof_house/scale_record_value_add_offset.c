#include "town/data.h"
#include "common.h"

#include "town/scene.h"
/* Stores 1 in jacof_house_rescan_requested. */
void request_jacof_house_rescan(void) { jacof_house_rescan_requested = 1; }
