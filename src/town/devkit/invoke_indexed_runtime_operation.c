#include "town/devkit/runtime_callback_owner_data.h"
#include "town/devkit/runtime_entries.h"
#include "common.h"
#include "sdk/libcd_commands.h"
#include "town/devkit.h"
#include "town/data.h"

/* Queues a read of the scene entry mapped from the index. */
void invoke_indexed_runtime_operation(s32 scene_index) {
    devkit_runtime_methods->Control_CD(
        CdlReadN, &devkit_runtime_scene_entries[devkit_runtime_scene_entry_indices[scene_index]], NULL);
}
