#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/flags.h"



/* Returns the byte at offset 0x114 in the referenced record. */
s32 get_referenced_object_active_flag(void) {
    return town_scene_root->event_data[TOWN_PROGRESS_TOTAL_ENTRY].progress.state;
}
