#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/flags.h"


/* Sets the referenced object's flag at offset 0x114 to 1. */
void set_referenced_object_active_flag(void) {
    town_scene_root->event_data[TOWN_PROGRESS_TOTAL_ENTRY].progress.state = 1;
}
