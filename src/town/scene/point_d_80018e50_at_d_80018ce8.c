#include "common.h"
#include "town/scene/hooks/entry_buffer_data.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"
#include "town/scene/library_scene_data.h"

/* Set D_80018E50 to library_entry_pointer_target and return its address. */
void *point_d_80018e50_at_d_80018ce8(s32 unused) {
    library_active_object_sets = &library_entry_pointer_target;
    return &library_entry_pointer_target;
}
