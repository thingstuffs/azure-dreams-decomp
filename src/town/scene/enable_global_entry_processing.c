#include "town/data.h"
#include "town/scene/entry_requests.h"
#include "common.h"
#include "town/scene.h"


/* Ask the object-set selector to scan the choices again. */
void enable_global_entry_processing(void) {
    town_map_rescan_requested = 1;
}
