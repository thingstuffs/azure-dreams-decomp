#include "town/data.h"
#include "common.h"
#include "town.h"

/* Stores 1 in script_entry_rescan_requested. */
void request_script_rescan(void) { script_entry_rescan_requested = 1; }
