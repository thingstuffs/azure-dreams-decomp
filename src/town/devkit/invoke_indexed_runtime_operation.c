#include "town/devkit/runtime_callback_owner_data.h"
#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

struct SceneEntry {
    u8 data[8];
};

extern SceneEntry devkit_runtime_scene_entries[];

/* Invoke runtime operation 6 for the scene entry mapped from the index. */
void invoke_indexed_runtime_operation(s32 scene_index)
{
    devkit_runtime_methods->invoke(6, &devkit_runtime_scene_entries[devkit_runtime_scene_entry_indices[scene_index]], 0);
}
