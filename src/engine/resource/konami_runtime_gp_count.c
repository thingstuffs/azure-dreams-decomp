#include "engine/resource/konami_runtime_gp_count.h"

#include "engine/resource.h"
#include "engine/scene.h"
#include "dungeon/system/submit_control_and_reset_status.h"
#include "dungeon/actor/spell_effect_cache_data.h"

/* Binds data and its paired pointer from the resource directory, then loads the indexed record. */
void load_indexed_resource_record(void *data, s32 entry_index)
{
    RuntimeResourceEntry *entry;
    RuntimeResourceEntry *entries;
    void *paired_data;

    entries = runtime_resource_directory.entries;
    entry = &entries[entry_index];
    paired_data = entry->data;
    entry->key = data;
    runtime_resource_load_target = data;
    image_load_data_base = paired_data;
    file_load_com(data);

    if (runtime_dispatch_state.mode == 2) {
        spell_effect_selector_cache = -2;
    }
}
void *runtime_resource_load_target = 0;
