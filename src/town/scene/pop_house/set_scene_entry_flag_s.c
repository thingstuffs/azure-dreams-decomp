#include "town/scene/pop_house/pop_house_entries.h"
#include "common.h"
#include "town.h"

/* A choice handler asks find_first_eligible_entry to go through the choices again. */
void set_scene_entry_flag_s(void) { pop_house_rescan_requested = 1; }
